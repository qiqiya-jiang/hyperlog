
cmake_minimum_required(VERSION 3.16)
project(logger_example)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

include_directories(
    ${CMAKE_SOURCE_DIR}/../logger # logger头文件目录
    ${CMAKE_BINARY_DIR}/logger              # logger build 生成的 pb.h 文件
    ${CMAKE_SOURCE_DIR}/../logger/compress
    ${CMAKE_SOURCE_DIR}/../logger/formatter
    ${CMAKE_SOURCE_DIR}/../logger/context
    ${CMAKE_SOURCE_DIR}/../logger/utils
    ${CMAKE_SOURCE_DIR}/../logger/crypt
    ${CMAKE_SOURCE_DIR}/../logger/mmap
    ${CMAKE_SOURCE_DIR}/../logger/sinks
    ${CMAKE_SOURCE_DIR}/../third_party/fmt/include  # fmt头文件目录
)

add_executable(logger_example logger_example.cc)
#target_link_libraries(logger_example logger)

#add_executable(macro_logger_example macro_logger_example.cc)
#target_link_libraries(macro_logger_example logger)

#add_executable(crypt_example crypt_example.cc)
#target_link_libraries(crypt_example logger)

#add_executable(zstd_example zstd_example.cc)
#target_link_libraries(zstd_example logger)

# 链接 logger 库
target_link_libraries(logger_example PRIVATE logger)

add_dependencies(logger_example logger)