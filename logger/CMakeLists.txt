cmake_minimum_required(VERSION 3.15)

include_guard(GLOBAL)

# 设置vcpkg工具链
set(VCPKG_TARGET_TRIPLET "x64-windows-static" CACHE STRING "")
set(CMAKE_TOOLCHAIN_FILE "F:/1/vcpkg/scripts/buildsystems/vcpkg.cmake"
    CACHE STRING "Vcpkg toolchain file")

# 设置项目名
project(hyperlog)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Protobuf CONFIG REQUIRED)

# 生成 protobuf 代码
set(PROTO_FILE "effective_msg.proto")
set(PROTO_PATH "${CMAKE_CURRENT_SOURCE_DIR}/proto")
set(PROTO_SRCS "${CMAKE_CURRENT_BINARY_DIR}/effective_msg.pb.cc")
set(PROTO_HDRS "${CMAKE_CURRENT_BINARY_DIR}/effective_msg.pb.h")

add_custom_command(
    OUTPUT ${PROTO_SRCS} ${PROTO_HDRS}
    COMMAND ${Protobuf_PROTOC_EXECUTABLE} --cpp_out=${CMAKE_CURRENT_BINARY_DIR}
            -I ${PROTO_PATH}
            ${PROTO_PATH}/${PROTO_FILE}
    DEPENDS ${PROTO_PATH}/${PROTO_FILE}
    COMMENT "Generating protobuf code"
)

set_source_files_properties(${PROTO_SRCS} ${PROTO_HDRS} PROPERTIES GENERATED TRUE)

add_custom_target(generate_proto ALL DEPENDS ${PROTO_SRCS} ${PROTO_HDRS})

# 添加子目录构建静态链接的第三方库
add_subdirectory(../third_party/googletest ${CMAKE_CURRENT_BINARY_DIR}/googletest-build)

# 查找vcpkg管理的库
find_package(cryptopp CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(absl CONFIG REQUIRED)
find_package(Zstd CONFIG REQUIRED)

# 平台相关文件选择
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(MMAP_SRCS mmap/mmap_aux.cc mmap/mmap_linux.cc)
    set(UTIL_SRCS utils/sys_util_linux.cc utils/sys_util.cc utils/file_util.cc)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(MMAP_SRCS mmap/mmap_aux.cc mmap/mmap_win.cc)
    set(UTIL_SRCS utils/sys_util_win.cc utils/sys_util.cc utils/file_util.cc)
else()
    message(FATAL_ERROR "unsupported")
endif()

set(FORMATTER_SRCS formatter/default_formatter.cc formatter/effective_formatter.cc)
set(SINK_SRCS sinks/console_sink.cc sinks/effective_sink.cc)
set(COMPRESS_SRCS compress/zlib_compress.cc compress/zstd_compress.cc)
set(CRYPT_SRCS crypt/aes_crypt.cc crypt/crypt.cc)
set(CONTEXT_SRCS context/context.cc context/executor.cc context/thread_pool.cc)

# 汇总源文件
set(SRCS
    log_factory.cc
    log_handle.cc
    log_msg.cc
    ${PROTO_SRCS}
    ${MMAP_SRCS}
    ${UTIL_SRCS}
    ${FORMATTER_SRCS}  
    ${SINK_SRCS}
    ${COMPRESS_SRCS}    
    ${CRYPT_SRCS}    
    ${CONTEXT_SRCS}
)

# 创建库
add_library(logger STATIC ${SRCS} ${PROTO_HDRS})
add_dependencies(logger generate_proto)

# 生成的 .pb.h 文件在 build 目录
target_include_directories(logger PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}
    ${PROTOBUF_INCLUDE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/fmt/include
    ${CMAKE_CURRENT_SOURCE_DIR}        # logger 根目录
    ${CMAKE_CURRENT_SOURCE_DIR}/mmap
    ${CMAKE_CURRENT_SOURCE_DIR}/utils
    ${CMAKE_CURRENT_SOURCE_DIR}/formatter
    ${CMAKE_CURRENT_SOURCE_DIR}/sinks
    ${CMAKE_CURRENT_SOURCE_DIR}/compress
    ${CMAKE_CURRENT_SOURCE_DIR}/crypt
    ${CMAKE_CURRENT_SOURCE_DIR}/context
)

# 链接库
target_link_libraries(logger PUBLIC
    cryptopp::cryptopp

    protobuf::libprotobuf
    protobuf::libprotoc
    protobuf::libprotobuf-lite

    absl::base
    absl::strings
    absl::log
    absl::status
    absl::str_format
    absl::time

    # 使用vcpkg找到库
    OpenSSL::SSL
    OpenSSL::Crypto
    ZLIB::ZLIB
    zstd::libzstd_static
)