cmake_minimum_required(VERSION 3.14)
project(zero_trace)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加可执行文件
add_executable(zero_trace
    main.cpp
    FileShredder.cpp
    FileShredder.h
)

# 平台特定设置
if(WIN32)
    # Windows平台特定设置
    target_compile_definitions(zero_trace PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    # 添加Windows API库
    target_link_libraries(zero_trace PRIVATE kernel32 user32)
else()
    # Linux/macOS平台特定设置
    target_link_libraries(zero_trace PRIVATE stdc++fs)
endif()

# 构建类型设置
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# 编译选项
if(MSVC)
    # Visual Studio编译选项
    target_compile_options(zero_trace PRIVATE /W4 /WX)
else()
    # GCC/Clang编译选项
    target_compile_options(zero_trace PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

# 安装设置
install(TARGETS zero_trace DESTINATION bin)

# 打包设置
set(CPACK_PACKAGE_NAME "ZeroTrace")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_DESCRIPTION "高安全性文件粉碎工具")
set(CPACK_PACKAGE_VENDOR "ZeroTrace Team")

include(CPack)