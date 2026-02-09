#include "fmt/core.h"
#include "logger/utils/sys_util.h"
#include <iostream>

int main() {
    fmt::print("测试开始\n");
    
    size_t page_size = logger::GetPageSize();
    fmt::print("页面大小: {} 字节\n", page_size);
    
    size_t pid = logger::GetProcessId();
    fmt::print("进程ID: {}\n", pid);
    
    size_t tid = logger::GetThreadId();
    fmt::print("线程ID: {}\n", tid);
    
    return 0;
}