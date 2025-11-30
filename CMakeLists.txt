cmake_minimum_required(VERSION 3.12)
project(ZeroTrace VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 添加可执行文件
add_executable(zerotrace main.cpp FileShredder.cpp)

# 包含头文件目录
target_include_directories(zerotrace PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# 链接必要的库
if(WIN32)
    target_link_libraries(zerotrace PRIVATE kernel32)
endif()

# 安装配置
install(TARGETS zerotrace DESTINATION bin)

# 添加构建类型配置
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build" FORCE)
endif()

# 编译器优化设置
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O2")
endif()
