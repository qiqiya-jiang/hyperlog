cmake_minimum_required(VERSION 3.20)

project(hyperlog LANGUAGES C CXX)

# 可选：统一 C++ 标准（推荐）
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC 编译选项，启用 UTF-8
if(MSVC)
    add_compile_options(/utf-8)
endif()

add_subdirectory(logger)
add_subdirectory(example)
add_subdirectory(decode)