cmake_minimum_required(VERSION 3.20)
project(decoder)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(decoder decode.cc decode_formatter.cc)

# MSVC 编译选项
if(MSVC)
    target_compile_options(decoder PRIVATE /utf-8)
endif()

# 包含 logger 头文件目录
target_include_directories(decoder PRIVATE
    ${CMAKE_SOURCE_DIR}/logger           # logger 根目录
    ${CMAKE_BINARY_DIR}/logger           # logger build 生成的 pb.h 文件
    ${CMAKE_SOURCE_DIR}/logger/compress
    ${CMAKE_SOURCE_DIR}/logger/formatter
    ${CMAKE_SOURCE_DIR}/logger/context
    ${CMAKE_SOURCE_DIR}/logger/utils
    ${CMAKE_SOURCE_DIR}/logger/crypt
    ${CMAKE_SOURCE_DIR}/logger/mmap
    ${CMAKE_SOURCE_DIR}/logger/sinks
)

target_link_libraries(decoder PRIVATE logger)

add_dependencies(decoder logger)