# Zero-Trace File Shredder Makefile for MinGW

# 编译器设置
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

# 链接器设置
LDFLAGS = -lstdc++fs

# 目标文件
TARGET = zero-trace.exe

# 源文件
SRCS = main.cpp FileShredder.cpp

# 头文件
HDRS = FileShredder.h

# 目标文件列表
OBJS = $(SRCS:.cpp=.o)

# 默认目标
all: $(TARGET)

# 链接目标文件
$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS)

# 编译源文件为目标文件
%.o: %.cpp $(HDRS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 清理目标文件和可执行文件
clean:
	rm -f $(OBJS) $(TARGET)

# 安装可执行文件（可选）
install:
	cp $(TARGET) /usr/local/bin/

.PHONY: all clean install
