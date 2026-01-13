include_guard(GLOBAL)

# 设置项目名
project(hyperlog)

# 设置vcpkg工具链
set(VCPKG_ROOT "F:/1/hyperlog/third_party/vcpkg")
set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmke" CACHE STRING "Vcpkg toolchain file")

# 包含目录
include_directories(
    .
    third_party/cryptopp_cmake
    third_party/protobuf
    third_party/fmt/include
)

# 添加子目录构建静态链接的第三方库
add_subdirectory(third_party/cryptopp_cmake)
add_subdirectory(third_party/protobuf)

# 查找vcpkg管理的库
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

# 汇总源文件
set(SRCS
    log_factory.cc
    log_handle.cc
    log_msg.cc
    ${CMAKE_BINARY_DIR}/effective_msg.pb.cc
    ${MMAP_SRCS}
    ${UTIL_SRCS}
)

message(STATUS "libs ${LIBS}")

# 创建库
add_library(logger STATIC ${SRCS})

# 链接库
target_link_libraries(logger PRIVATE
    ${LIBS}
    cryptopp
    protobuf

    # 使用vcpkg找到库
    OpenSSL::SSL
    OpenSSl::Crypto
    ZLIB::ZLIB
    zstd::libzstd_static
)