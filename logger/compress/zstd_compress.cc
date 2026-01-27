#include "compress/zstd_compress.h"
#include "zstd.h"

#include <cstring>

namespace logger {
    namespace compress {
        class ZstdCompress::Impl {
        public:
            Impl() {
                // 创建压缩上下文
                cctx_ = ZSTD_createCCtx();
                ZSTD_CCtx_setParameter(cctx_, ZSTD_c_compressionLevel, 5);
                
                // 创建解压上下文
                dctx_ = ZSTD_createDCtx();
            }
            
            ~Impl() {
                // 清理资源
                if (cctx_) {
                    ZSTD_freeCCtx(cctx_);
                    cctx_ = nullptr;
                }
                if (dctx_) {
                    ZSTD_freeDCtx(dctx_);
                    dctx_ = nullptr;
                }
            }
            
            // 重置压缩流
            void ResetStream() {
                if (cctx_) {
                    ZSTD_CCtx_reset(cctx_, ZSTD_reset_session_only);
                }
            }
            
            // 重置解压流（私有辅助方法）
            void ResetUncompressStream() {
                if (dctx_) {
                    ZSTD_DCtx_reset(dctx_, ZSTD_reset_session_only);
                }
            }
            
            // 检查是否为ZSTD压缩数据
            static bool IsZSTDCompressed(const void* input, size_t input_size) {
                if (!input || input_size < 4) {
                    return false;
                }
                
                const uint8_t kMagicNumberBigEndian[] = {0x28, 0xb5, 0x2f, 0xfd};
                const uint8_t kMagicNumberLittleEndian[] = {0xfd, 0x2f, 0xb5, 0x28};
                
                if (memcmp(input, kMagicNumberBigEndian, sizeof(kMagicNumberBigEndian)) == 0) {
                    return true;
                }
                if (memcmp(input, kMagicNumberLittleEndian, sizeof(kMagicNumberLittleEndian)) == 0) {
                    return true;
                }
                return false;
            }
            
            // 压缩实现
            size_t Compress(const void* data, size_t size, void* output, size_t output_size) {
                if (!data || size == 0) {
                    return 0;
                }
                
                ZSTD_inBuffer input_buffer = {data, size, 0};
                ZSTD_outBuffer output_buffer = {output, output_size, 0};
                
                size_t ret = ZSTD_compressStream2(cctx_, &output_buffer, &input_buffer, ZSTD_e_flush);
                if (ZSTD_isError(ret) != 0) {
                    return 0;
                }
                
                return output_buffer.pos;
            }
            
            // 解压实现
            std::string Decompress(const void* data, size_t size) {
                if (!data || size == 0) {
                    return "";
                }
                
                // 如果是ZSTD压缩数据，重置解压流
                if (IsZSTDCompressed(data, size)) {
                    ResetUncompressStream();
                }
                
                // 预分配输出缓冲区
                std::string output;
                size_t estimated_size = size * 3;  // 估计解压后大小
                output.reserve(estimated_size);
                
                ZSTD_inBuffer input_buffer = {data, size, 0};
                ZSTD_outBuffer output_buffer = {output.data(), output.capacity(), 0};
                
                // 执行解压
                size_t ret = ZSTD_decompressStream(dctx_, &output_buffer, &input_buffer);
                if (ZSTD_isError(ret) != 0) {
                    return "";
                }
                
                // 设置实际解压后的大小
                output.resize(output_buffer.pos);
                return output;
            }
            
            // 获取压缩后的最大大小
            size_t CompressedBound(size_t input_size) {
                return ZSTD_compressBound(input_size);
            }
            
        private:
            ZSTD_CCtx* cctx_ = nullptr;
            ZSTD_DCtx* dctx_ = nullptr;
        };
        
        // 构造函数
        ZstdCompress::ZstdCompress() : pImpl(std::make_unique<Impl>()) {}
        
        // 析构函数
        ZstdCompress::~ZstdCompress() = default;
        
        // 移动构造函数
        ZstdCompress::ZstdCompress(ZstdCompress&& other) noexcept 
            : pImpl(std::move(other.pImpl)) {}
        
        // 移动赋值运算符
        ZstdCompress& ZstdCompress::operator=(ZstdCompress&& other) noexcept {
            if (this != &other) {
                pImpl = std::move(other.pImpl);
            }
            return *this;
        }
        
        // 压缩方法（转发到Impl）
        size_t ZstdCompress::Compress(const void* input, size_t input_size, 
                                     void* output, size_t output_size) {
            return pImpl->Compress(input, input_size, output, output_size);
        }
        
        // 解压方法（转发到Impl）
        std::string ZstdCompress::Decompress(const void* data, size_t size) {
            return pImpl->Decompress(data, size);
        }
        
        // 重置流（转发到Impl）
        void ZstdCompress::ResetStream() {
            pImpl->ResetStream();
        }
        
        // 获取压缩边界（转发到Impl）
        size_t ZstdCompress::CompressedBound(size_t input_size) {
            return pImpl->CompressedBound(input_size);
        }
    }  // namespace compress
}  // namespace logger