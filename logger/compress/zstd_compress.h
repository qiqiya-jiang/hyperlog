#pragma once

#include "compress/compress.h"
#include <memory>

namespace logger {
    namespace compress {
        class ZstdCompress final : public Compression {
            public:
                ZstdCompress();

                ~ZstdCompress() override;

                // 禁用拷贝
                ZstdCompress(const ZstdCompress&) = delete;
                ZstdCompress& operator=(const ZstdCompress&) = delete;

                // 允许移动
                ZstdCompress(ZstdCompress&&) noexcept;
                ZstdCompress& operator=(ZstdCompress&&) noexcept;

                size_t Compress(const void* input, size_t input_size, void* output, size_t output_size) override;

                std::string Decompress(const void* data, size_t size) override;

                void ResetStream() override;

                size_t CompressedBound(size_t input_size) override;

            private:
                class Impl;
                std::unique_ptr<Impl> pImpl;
        };
    } // namespace compress
} // namespace logger