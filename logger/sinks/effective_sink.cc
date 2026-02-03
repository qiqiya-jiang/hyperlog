#include "sinks/effective_sink.h"

#include <fstream>

#include "compress/zlib_compress.h"
#include "compress/zstd_compress.h"
#include "crypt/aes_crypt.h"
#include "defer.h"
#include "formatter/effective_formatter.h"
#include "internal_log.h"
#include "utils/file_util.h"
#include "utils/sys_util.h"
#include "utils/timer_count.h"

namespace logger {
    EffectiveSink::EffectiveSink(Conf conf) : conf_(std::move(conf)) {
        LOG_INFO("EffectiveSink: dir={}, prefix={}, pub_key={}, interval={}, single_size={}, total_size={}",
            conf_.dir.string(), conf_.prefix, conf_.pub_key, conf_.interval.count(), conf_.single_size.count(),
            conf_.total_size.count());
        if (!std::filesystem::exists(conf_.dir)) {
            std::filesystem::create_directories(conf_.dir);
        }
        task_runner_ = NEW_TASK_RUNNER(10086);  
        formatter_ = std::make_unique<EffectiveFormatter>();
        auto ecdh_key = crypt::GenECDHKey();
        auto client_pri = std::get<0>(ecdh_key);
        client_pub_key_ = std::get<1>(ecdh_key);
        LOG_INFO("EffectiveSink: client pub size {}", client_pub_key_.size());
        std::string svr_pub_key_bin = crypt::HexKeyToBinary(conf_.pub_key);
        std::string shared_secret = crypt::GenECDHSharedSecret(client_pri, svr_pub_key_bin);
        crypt_ = std::make_unique<crypt::AESCrypt>(shared_secret);
        compress_ = std::make_unique<compress::ZstdCompress>();
        master_cache_ = std::make_unique<MMapAux>(conf_.dir / "master_cache");
        slave_cache_ = std::make_unique<MMapAux>(conf_.dir / "slave_cache");
        if (!master_cache_ || !slave_cache_) {
            throw std::runtime_error("EffectiveSink::EffectiveSink: create mmap failed");
        }

        if (!slave_cache_->Empty()) {
            is_slave_free_.store(false);
            PrepareToFile_();
            WAIT_TASK_IDLE(task_runner_);
        }

        if (!master_cache_->Empty()) {
            if (is_slave_free_.load()) {
                is_slave_free_.store(false);
                SwapCache_();
            }
            PrepareToFile_();
        }

        POST_REPEATED_TASK(task_runner_, [this]() { ElimateFiles_(); }, conf_.interval, -1);
    }

    EffectiveSink::~EffectiveSink() {
        CloseCurrentFile_();
    }

    void EffectiveSink::Log(const LogMsg& msg) {
        static thread_local MemoryBuf buf;
        formatter_->Format(msg, &buf);

        if (master_cache_->Empty()) {
            compress_->ResetStream();
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            compressed_buf_.reserve(compress_->CompressedBound(buf.size()));
            size_t compressed_size =
            compress_->Compress(buf.data(), buf.size(), compressed_buf_.data(), compressed_buf_.capacity());
            if (compressed_size == 0) {
                LOG_ERROR("EffectiveSink::Log: compress failed");
                return;
            }
            encryped_buf_.clear();
            encryped_buf_.reserve(compressed_size + 16);
            crypt_->Encrypt(compressed_buf_.data(), compressed_size, encryped_buf_);
            if (encryped_buf_.empty()) {
                LOG_ERROR("EffectiveSink::Log: encrypt failed");
                return;
            }
            WriteToCache_(encryped_buf_.data(), encryped_buf_.size());
        }
        if (NeedCacheToFile_()) {
            if (is_slave_free_.load()) {  // 原子变量，如果slave_cache_是空的，才能交换
                is_slave_free_.store(false);
                SwapCache_();
            }
            PrepareToFile_();
        }
    }

    void EffectiveSink::SetFormatter(std::unique_ptr<Formatter> formatter) {}

    void EffectiveSink::Flush() {
        TIMER_COUNT("Flush");
        PrepareToFile_();
        WAIT_TASK_IDLE(task_runner_);

        if (is_slave_free_.load()) {
            is_slave_free_.store(false);
            SwapCache_();
        }
        PrepareToFile_();
        WAIT_TASK_IDLE(task_runner_);
    }

    void EffectiveSink::SwapCache_() {
        std::lock_guard<std::mutex> lock(mutex_);
        std::swap(master_cache_, slave_cache_);
    }

    bool EffectiveSink::NeedCacheToFile_() {
        return master_cache_->GetRatio() > 0.8;
    }

    void EffectiveSink::WriteToCache_(const void* data, uint32_t size) {
        detail::ItemHeader item_header;
        item_header.size = size;
        master_cache_->Push(&item_header, sizeof(item_header));
        master_cache_->Push(data, size);
    }

    void EffectiveSink::PrepareToFile_() {
        POST_TASK(task_runner_, [this]() { CacheToFile_(); });
    }

    void EffectiveSink::CacheToFile_() {
        TIMER_COUNT("CacheToFile_");
        if (is_slave_free_.load()) {
            return;
        }

        if (slave_cache_->Empty()) {
            is_slave_free_.store(true);
            return;
        }

        {
            auto file_path = GetFilePath_();
            detail::ChunkHeader chunk_header;
            chunk_header.size = slave_cache_->Size();
            memcpy(chunk_header.pub_key, client_pub_key_.data(), client_pub_key_.size());
            if (current_ofs_ && current_ofs_->is_open()) {
                // 直接写入已打开的文件流
                current_ofs_->write(reinterpret_cast<char*>(&chunk_header), sizeof(chunk_header));
                current_ofs_->write(reinterpret_cast<char*>(slave_cache_->Data()), chunk_header.size);
                current_ofs_->flush();
                
                // 更新文件大小跟踪
                current_file_size_ += sizeof(chunk_header) + chunk_header.size;
            } else {
                // 回退到原来的方式（保持兼容性）
                std::ofstream ofs(file_path, std::ios::binary | std::ios::app);
                ofs.write(reinterpret_cast<char*>(&chunk_header), sizeof(chunk_header));
                ofs.write(reinterpret_cast<char*>(slave_cache_->Data()), chunk_header.size);
                ofs.close();
                current_file_size_ = fs::GetFileSize(file_path);
            }
        }

        slave_cache_->Clear();
        is_slave_free_.store(true);
    }

    std::filesystem::path EffectiveSink::GetFilePath_() {
        auto GetDateTimePath = [this]() -> std::filesystem::path {
            std::time_t now = std::time(nullptr);
            std::tm tm;
            LocalTime(&tm, &now);
            char time_buf[32] = {0};
            std::strftime(time_buf, sizeof(time_buf), "%Y%m%d%H%M%S", &tm);
            return (conf_.dir / (conf_.prefix + "_" + time_buf));
        };

        bool need_new_file = false;
        
        if (!current_ofs_ || !current_ofs_->is_open()) {
            need_new_file = true;
        } else {
            // 检查文件大小是否超过限制
            bytes single_bytes = space_cast<bytes>(conf_.single_size);
            if (current_file_size_ > single_bytes.count()) {
                need_new_file = true;
            }
        }
        
        if (need_new_file) {
            // 关闭当前文件
            if (current_ofs_) {
                current_ofs_->close();
            }
            
            // 生成新文件名（保持你原来的逻辑）
            auto date_time_path = GetDateTimePath();
            auto file_path = date_time_path.string() + ".log";
            if (std::filesystem::exists(file_path)) {
                int index = 0;
                for (auto& p : std::filesystem::directory_iterator(conf_.dir)) {
                    if (p.path().filename().string().find(date_time_path.string()) != std::string::npos) {
                        ++index;
                    }
                }
                log_file_path_ = date_time_path.string() + "_" + std::to_string(index) + ".log";
            } else {
                log_file_path_ = file_path;
            }
            
            // 打开新文件并保持打开状态
            current_ofs_ = std::make_unique<std::ofstream>(
                log_file_path_, 
                std::ios::binary | std::ios::app
            );
            
            // 更新文件大小跟踪
            current_file_size_ = fs::GetFileSize(log_file_path_);
        }
        
        return log_file_path_;
    }

    void EffectiveSink::ElimateFiles_() {
        LOG_INFO("EffectiveSink::ElimateFiles_: start");
        std::vector<std::filesystem::path> files;
        for (auto& p : std::filesystem::directory_iterator(conf_.dir)) {
            if (p.path().extension() == ".log") {
                files.push_back(p.path());
            }
        }

        std::sort(files.begin(), files.end(), [](const std::filesystem::path& lhs, const std::filesystem::path& rhs) {
            return std::filesystem::last_write_time(lhs) > std::filesystem::last_write_time(rhs);
        });

        size_t total_bytes = space_cast<bytes>(conf_.total_size).count();
        size_t used_bytes = 0;
        for (auto& file : files) {
            used_bytes += fs::GetFileSize(file);
            if (used_bytes > total_bytes) {
                LOG_INFO("EffectiveSink::ElimateFiles_: remove file={}", file.string());
                std::filesystem::remove(file);
            }
        }
    }

    void EffectiveSink::CloseCurrentFile_() {
        if (current_ofs_ && current_ofs_->is_open()) {
            current_ofs_->close();
        }
    }
} // namespace logger