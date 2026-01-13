cmake_minimum_required(VERSION 3.10)
project(hyperlog)

set(VCPKG_ROOT "F:/1/vcpkg")
set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")

find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(zstd REQUIRED)

target_link_libraries(hyperlog PRIVATE OpenSSL::SSL OpenSSL::Crypto ZLIB::ZLIB zstd::libzstd_shared)