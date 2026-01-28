include_guard(GLOBAL)

# 设置项目名
project(hyperlog)

# 设置vcpkg工具链
set(VCPKG_ROOT "F:/1/vcpkg/scripts/buildsystems/vcpkg.cmake")
set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")

set(PROTOBUF_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/third_party/protobuf/install)
set(PROTOBUF_INCLUDE_DIR ${PROTOBUF_ROOT}/include)
set(PROTOBUF_LIBRARY ${PROTOBUF_ROOT}/lib/libprotobuf.lib)
set(PROTOBUF_PROTOC_EXECUTABLE ${PROTOBUF_ROOT}/bin/protoc.exe)

# 生成 protobuf 代码
set(PROTO_FILE "effective_msg.proto")
set(PROTO_PATH "${CMAKE_CURRENT_SOURCE_DIR}/logger/proto")

# 确保 protoc 存在
if (EXISTS ${PROTOBUF_PROTOC_EXECUTABLE})
    # 生成 .pb.cc 和 .pb.h 文件
    set(PROTO_SRCS "${CMAKE_CURRENT_BINARY_DIR}/effective_msg.pb.cc")
    set(PROTO_HDRS "${CMAKE_CURRENT_BINARY_DIR}/effective_msg.pb.h")
    
    add_custom_command(
        OUTPUT ${PROTO_SRCS} ${PROTO_HDRS}
        COMMAND ${PROTOBUF_PROTOC_EXECUTABLE}
        ARGS --cpp_out=${CMAKE_CURRENT_BINARY_DIR}
             --proto_path=${PROTO_PATH}
             ${PROTO_PATH}/${PROTO_FILE}
        DEPENDS ${PROTO_PATH}/${PROTO_FILE}
        COMMENT "Generating protobuf code"
        VERBATIM
    )
else()
    message(WARNING "protoc not found at ${PROTOBUF_PROTOC_EXECUTABLE}")
endif()

# 包含目录
include_directories(
    .
    third_party/protobuf
    third_party/fmt/include

    # 添加zlib和zstd头文件目录
    third_party/x64-windows/include

    third_party/protobuf/install/include

    # 添加googletest头文件目录
    third_party/googletest/googletest/include
    third_party/googletest/googlemock/include
)

# 添加子目录构建静态链接的第三方库
add_subdirectory(third_party/googletest)

# 查找vcpkg管理的库
find_package(cryptopp REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(zstd REQUIRED)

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

message(STATUS "libs ${LIBS}")

# 创建库
add_library(logger STATIC ${SRCS})

# 生成的 .pb.h 文件在 build 目录
target_include_directories(logger PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
)

# 链接库
target_link_libraries(logger PRIVATE
    ${LIBS}
    cryptopp
    ${PROTOBUF_LIBRARY}

    # 使用vcpkg找到库
    OpenSSL::SSL
    OpenSSL::Crypto
    ZLIB::ZLIB
    zstd::libzstd_static
)