#ifndef FILESHREDDER_H
#define FILESHREDDER_H

#include <string>
#include <vector>
#include <memory>
#include <fstream>
#include <ctime>
#include <filesystem>

// 启用C++17 filesystem支持
#if defined(_MSC_VER)
    #define _SILENCE_EXPERIMENTAL_FILESYSTEM_DEPRECATION_WARNING
#endif

// Windows系统API支持
#ifdef _WIN32
    #include <windows.h>
    #include <io.h>
#endif

namespace fs = std::filesystem;

// 销毁算法类型枚举
enum class ShredAlgorithm {
    ZERO_FILL,       // 单次全零填充
    RANDOM_FILL,     // 单次随机数填充
    DOD_STANDARD     // 美国国防部标准三轮覆盖
};

// 销毁算法接口类
class IShredAlgorithm {
public:
    virtual ~IShredAlgorithm() = default;
    virtual bool shredFile(const std::string& filePath) = 0;
    virtual std::string getName() const = 0;
};

// 单次全零填充算法
class ZeroFillAlgorithm : public IShredAlgorithm {
public:
    bool shredFile(const std::string& filePath) override;
    std::string getName() const override { return "Zero Fill"; }
};

// 单次随机数填充算法
class RandomFillAlgorithm : public IShredAlgorithm {
public:
    bool shredFile(const std::string& filePath) override;
    std::string getName() const override { return "Random Fill"; }
};

// 美国国防部标准三轮覆盖算法
class DODAlgorithm : public IShredAlgorithm {
public:
    bool shredFile(const std::string& filePath) override;
    std::string getName() const override { return "DoD 5220.22-M"; }
};

// 文件粉碎机主类
class FileShredder {
public:
    FileShredder();
    ~FileShredder() = default;

    // 设置销毁算法
    void setAlgorithm(ShredAlgorithm algorithmType);

    // 销毁单个文件
    bool shredSingleFile(const std::string& filePath);

    // 递归销毁目录
    bool shredDirectory(const std::string& directoryPath);

    // 设置是否启用元数据清除
    void setMetadataCleanupEnabled(bool enabled) { m_metadataCleanupEnabled = enabled; }

    // 设置是否启用日志记录
    void setLoggingEnabled(bool enabled) { m_loggingEnabled = enabled; }

    // 设置日志文件路径
    void setLogFilePath(const std::string& logPath) { m_logFilePath = logPath; }

    // 获取待处理文件列表
    const std::vector<std::string>& getFileList() const { return m_fileList; }

    // 清空待处理文件列表
    void clearFileList() { m_fileList.clear(); }

private:
    // 生成随机文件名
    std::string generateRandomFileName() const;

    // 清除文件元数据
    bool cleanupMetadata(const std::string& filePath);

    // 记录日志
    void log(const std::string& message);

    // 递归扫描目录
    void scanDirectory(const std::string& directoryPath);

    // 检查路径是否在黑名单中
    bool isPathBlacklisted(const std::string& path);

    // 检查文件是否可写
    bool isFileWritable(const std::string& filePath);

    // 强制刷新文件到磁盘
    bool flushFile(std::ofstream& file);

private:
    std::unique_ptr<IShredAlgorithm> m_algorithm;
    std::vector<std::string> m_fileList;
    bool m_metadataCleanupEnabled;
    bool m_loggingEnabled;
    std::string m_logFilePath;
    const std::vector<std::string> m_blacklistedPaths;
};

#endif // FILESHREDDER_H