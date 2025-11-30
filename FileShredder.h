#ifndef FILESHREDDER_H
#define FILESHREDDER_H

#include <string>
#include <vector>
#include <fstream>
#include <ctime>
#include <random>
#include <memory>

// 销毁算法类型枚举
enum class ShredAlgorithm {
    ZERO_OVERWRITE,      // 单次全零填充
    RANDOM_OVERWRITE,    // 单次随机数填充
    DOD_STANDARD          // 美国国防部标准三轮覆盖
};

// 销毁算法基类
class DestructionAlgorithm {
public:
    virtual ~DestructionAlgorithm() = default;
    virtual void destroyFile(const std::string& filePath, std::size_t bufferSize = 4096) = 0;
};

// 单次全零填充算法
class ZeroOverwriteAlgorithm : public DestructionAlgorithm {
public:
    void destroyFile(const std::string& filePath, std::size_t bufferSize = 4096) override;
};

// 单次随机数填充算法
class RandomOverwriteAlgorithm : public DestructionAlgorithm {
public:
    RandomOverwriteAlgorithm();
    void destroyFile(const std::string& filePath, std::size_t bufferSize = 4096) override;

private:
    std::random_device rd;
    std::mt19937_64 gen;
    std::uniform_int_distribution<uint8_t> dis;
};

// 美国国防部标准三轮覆盖算法
class DODAlgorithm : public DestructionAlgorithm {
public:
    DODAlgorithm();
    void destroyFile(const std::string& filePath, std::size_t bufferSize = 4096) override;

private:
    std::random_device rd;
    std::mt19937_64 gen;
    std::uniform_int_distribution<uint8_t> dis;
};

// 元数据处理类
class MetadataHandler {
public:
    // 重命名文件为随机字符串
    static bool renameToRandom(const std::string& filePath);
    
    // 重置文件时间戳
    static bool resetFileTimestamps(const std::string& filePath);
    
    // 截断文件为零字节
    static bool truncateFile(const std::string& filePath);

private:
    // 生成随机字符串
    static std::string generateRandomString(std::size_t length = 16);
};

// 目录扫描类
class DirectoryScanner {
public:
    // 递归扫描目录并获取所有文件路径
    static std::vector<std::string> scanDirectory(const std::string& directoryPath);
    
    // 删除空目录
    static bool removeEmptyDirectory(const std::string& directoryPath);

private:
    // 递归扫描目录的辅助函数
    static void scanDirectoryHelper(const std::string& currentPath, std::vector<std::string>& files);
};

// 系统保护类
class SystemProtection {
public:
    // 检查路径是否在敏感路径黑名单中
    static bool isSensitivePath(const std::string& filePath);
    
    // 显示确认提示并获取用户输入
    static bool getConfirmation(const std::vector<std::string>& filesToShred);

private:
    // 敏感路径黑名单
    static const std::vector<std::string> sensitivePaths;
};

// 日志记录类
class Logger {
public:
    // 初始化日志文件
    static bool initialize(const std::string& logFilePath = "shred_log.txt");
    
    // 记录销毁操作
    static void logShredOperation(const std::string& originalPath, 
                                   ShredAlgorithm algorithm, 
                                   bool success, 
                                   const std::string& errorMessage = "");
    
    // 关闭日志文件
    static void close();

private:
    static std::ofstream logFile;
    static std::string getAlgorithmName(ShredAlgorithm algorithm);
    static std::string getCurrentTimestamp();
};

// 文件粉碎机主类
class FileShredder {
public:
    FileShredder();
    ~FileShredder();
    
    // 设置销毁算法
    void setAlgorithm(ShredAlgorithm algorithm);
    
    // 销毁单个文件
    bool shredFile(const std::string& filePath);
    
    // 销毁目录中的所有文件
    bool shredDirectory(const std::string& directoryPath);
    
    // 设置缓冲区大小
    void setBufferSize(std::size_t bufferSize);

private:
    std::unique_ptr<DestructionAlgorithm> algorithm;
    std::size_t bufferSize;
    
    // 执行文件销毁的核心流程
    bool executeFileShred(const std::string& filePath);
};

#endif // FILESHREDDER_H
