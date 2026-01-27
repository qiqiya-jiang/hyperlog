include_guard(GLOBAL)

# 设置项目名
project(hyperlog)

# 设置vcpkg工具链
set(VCPKG_ROOT "F:/1/vcpkg/scripts/buildsystems/vcpkg.cmake")
set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")

# 包含目录
include_directories(
    .
    third_party/protobuf
    third_party/fmt/include

    # 添加zlib和zstd头文件目录 - 新增这行
    third_party/x64-windows/include

    # 添加googletest头文件目录
    third_party/googletest/googletest/include
    third_party/googletest/googlemock/include
)

# 添加子目录构建静态链接的第三方库
add_subdirectory(third_party/protobuf)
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
    OpenSSL::Crypto
    ZLIB::ZLIB
    zstd::libzstd_static
)