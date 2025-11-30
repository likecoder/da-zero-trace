#ifndef FILE_SHREDDER_H
#define FILE_SHREDDER_H

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
#include <chrono>
#include <iomanip>
#include <fstream>
#include <random>
#include <algorithm>
#include <regex>
#include <thread>
#include <stdexcept>
#include <mutex>
#include <sstream>
#include <cctype>

#ifdef _WIN32
#include <windows.h>
#endif

// 前向声明
class FileDestroyer;
class LogManager;
class DirectoryScanner;
class SystemProtector;

// 销毁算法策略基类
class DestroyAlgorithm {
public:
    virtual ~DestroyAlgorithm() = default;
    virtual void destroy(FileDestroyer& destroyer, const std::filesystem::path& filePath) = 0;
    virtual std::string getName() const = 0;
};

// 单次全零填充算法
class ZeroFillAlgorithm : public DestroyAlgorithm {
public:
    void destroy(FileDestroyer& destroyer, const std::filesystem::path& filePath) override;
    std::string getName() const override { return "单次全零填充"; }
};

// 单次随机数填充算法
class RandomFillAlgorithm : public DestroyAlgorithm {
public:
    void destroy(FileDestroyer& destroyer, const std::filesystem::path& filePath) override;
    std::string getName() const override { return "单次随机数填充"; }
};

// 美国国防部标准三轮覆盖算法
class DoDStandardAlgorithm : public DestroyAlgorithm {
public:
    void destroy(FileDestroyer& destroyer, const std::filesystem::path& filePath) override;
    std::string getName() const override { return "DoD 5220.22-M 三轮覆盖"; }
};

// 文件销毁器类
class FileDestroyer {
public:
    FileDestroyer(std::shared_ptr<DestroyAlgorithm> algorithm, std::shared_ptr<LogManager> logManager);
    
    bool destroyFile(const std::filesystem::path& filePath);
    bool destroyDirectory(const std::filesystem::path& dirPath);
    
    // 底层文件覆写方法
    bool overwriteFile(const std::filesystem::path& filePath, const std::vector<uint8_t>& buffer);
    
    // 元数据处理
    std::filesystem::path scrambleMetadata(const std::filesystem::path& filePath);
    
    // 设置算法
    void setAlgorithm(std::shared_ptr<DestroyAlgorithm> algorithm);
    
    // 获取日志管理器
    std::shared_ptr<LogManager> getLogManager() const;
    
    // 生成密码学安全的随机数
    std::vector<uint8_t> generateSecureRandom(size_t size);
    
public:
    // 缓冲区大小 (1MB)
    static constexpr size_t BUFFER_SIZE = 1024 * 1024;
    
private:
    std::shared_ptr<DestroyAlgorithm> m_algorithm;
    std::shared_ptr<LogManager> m_logManager;
    std::random_device m_randomDevice;
    std::mt19937_64 m_randomEngine;
};

// 日志管理器
class LogManager {
public:
    LogManager(const std::string& logFilePath = "zero_trace.log");
    ~LogManager();
    
    void log(const std::string& message);
    void logFileDestroyed(const std::filesystem::path& filePath, const std::string& algorithm, bool success);
    
private:
    std::ofstream m_logFile;
    std::mutex m_mutex;
    
    std::string getCurrentTimestamp();
};

// 目录扫描器
class DirectoryScanner {
public:
    DirectoryScanner(std::shared_ptr<SystemProtector> systemProtector);
    
    std::vector<std::filesystem::path> scanDirectory(const std::filesystem::path& dirPath, bool recursive = true);
    
private:
    std::shared_ptr<SystemProtector> m_systemProtector;
    
    void scanDirectoryRecursive(const std::filesystem::path& dirPath, std::vector<std::filesystem::path>& fileList);
};

// 系统保护类
class SystemProtector {
public:
    SystemProtector();
    
    bool isPathProtected(const std::filesystem::path& path);
    bool confirmOperation(const std::vector<std::filesystem::path>& filesToDestroy);
    
private:
    std::vector<std::regex> m_protectedPathPatterns;
    
    void initializeProtectedPaths();
};

// 主程序类
class ZeroTraceApp {
public:
    ZeroTraceApp();
    
    int run(int argc, char* argv[]);
    
private:
    std::shared_ptr<FileDestroyer> m_destroyer;
    std::shared_ptr<LogManager> m_logManager;
    std::shared_ptr<DirectoryScanner> m_scanner;
    std::shared_ptr<SystemProtector> m_protector;
    
    void displayHelp();
    void displayVersion();
    
    std::shared_ptr<DestroyAlgorithm> selectAlgorithm(int algorithmType);
};

#endif // FILE_SHREDDER_H