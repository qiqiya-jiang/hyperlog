# F:\1\hyperlog\test\CMakeLists.txt
cmake_minimum_required(VERSION 3.10)
project(test_file_util)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 包含目录
include_directories(
    ../logger
    ../third_party/fmt/include
)

# 添加可执行文件
add_executable(test_file_util
    test_file_util_win.cc
    ../logger/utils/file_util_win.cc
)

# 设置输出名称
set_target_properties(test_file_util PROPERTIES
    OUTPUT_NAME "test_file_util"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)