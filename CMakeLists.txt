cmake_minimum_required(VERSION 3.10)

# 项目名称和版本
project(ZeroTraceFileShredder VERSION 1.0)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 添加可执行文件
add_executable(zero-trace main.cpp FileShredder.cpp)

# 包含头文件目录
target_include_directories(zero-trace PUBLIC ${PROJECT_SOURCE_DIR})

# 链接必要的库
# 对于C++17的filesystem库，某些编译器可能需要链接额外的库
if(MSVC)
    # Visual Studio不需要额外链接
else()
    # GCC和Clang需要链接stdc++fs
    target_link_libraries(zero-trace stdc++fs)
endif()

# 安装目标
install(TARGETS zero-trace DESTINATION bin)
install(FILES FileShredder.h DESTINATION include)

# 启用测试（可选）
# enable_testing()
# add_test(NAME TestZeroTrace COMMAND zero-trace --help)
