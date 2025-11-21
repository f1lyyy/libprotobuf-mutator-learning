#include "test.pb.h"
#include <iostream>

int main() {
    TEST test;
    std::cout << test.a() << std::endl;  // 输出: 0
    std::cout << test.b() << std::endl;  // 输出: (空字符串)
    
    // 设置值
    test.set_a(42);
    test.set_b("hello");
    std::cout << test.a() << std::endl;  // 输出: 42
    std::cout << test.b() << std::endl;  // 输出: hello

    return 0;
}