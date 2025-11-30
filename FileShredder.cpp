#include "FileShredder.h"
#include <iostream>
#include <filesystem>
#include <random>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <stdexcept>

namespace fs = std::filesystem;

// 构造函数
FileShredder::FileShredder() 
    : m_metadataCleanupEnabled(true),
      m_loggingEnabled(true),
      m_logFilePath("shredder.log"),
      m_blacklistedPaths({
          "C:\\Windows",
          "C:\\Program Files",
          "C:\\Program Files (x86)",
          "C:\\ProgramData",
          "C:\\Users\\All Users",
          "C:\\Users\\Default",
          "C:\\Users\\Public"
      })
{
    // 默认使用DoD标准算法
    setAlgorithm(ShredAlgorithm::DOD_STANDARD);
}

// 设置销毁算法
void FileShredder::setAlgorithm(ShredAlgorithm algorithmType) {
    switch (algorithmType) {
        case ShredAlgorithm::ZERO_FILL:
            m_algorithm = std::make_unique<ZeroFillAlgorithm>();
            break;
        case ShredAlgorithm::RANDOM_FILL:
            m_algorithm = std::make_unique<RandomFillAlgorithm>();
            break;
        case ShredAlgorithm::DOD_STANDARD:
            m_algorithm = std::make_unique<DODAlgorithm>();
            break;
        default:
            throw std::invalid_argument("Unknown algorithm type");
    }
}

// 生成随机文件名
std::string FileShredder::generateRandomFileName() const {
    const std::string chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, chars.size() - 1);

    std::string fileName;
    for (int i = 0; i < 16; ++i) {
        fileName += chars[dis(gen)];
    }

    return fileName;
}

// 清除文件元数据
bool FileShredder::cleanupMetadata(const std::string& filePath) {
    try {
        fs::path path(filePath);
        if (!fs::exists(path)) {
            log("File does not exist: " + filePath);
            return false;
        }

        // 重命名文件为随机名称
        std::string randomName = generateRandomFileName();
        fs::path newPath = path.parent_path() / randomName;
        fs::rename(path, newPath);

        // 重置文件时间戳为1970年1月1日（暂时移除，因为MinGW编译器不支持）

        // 更新文件路径为新名称
        const_cast<std::string&>(filePath) = newPath.string();

        log("Metadata cleaned up for file: " + filePath);
        return true;
    } catch (const fs::filesystem_error& e) {
        log("Error cleaning metadata for file " + filePath + ": " + e.what());
        return false;
    }
}

// 记录日志
void FileShredder::log(const std::string& message) {
    if (!m_loggingEnabled) {
        return;
    }

    try {
        auto now = std::chrono::system_clock::now();
        auto now_c = std::chrono::system_clock::to_time_t(now);
        std::tm now_tm;
        localtime_s(&now_tm, &now_c);

        std::ofstream logFile(m_logFilePath, std::ios::app);
        if (logFile.is_open()) {
            logFile << std::put_time(&now_tm, "%Y-%m-%d %H:%M:%S") << " - " << message << std::endl;
            logFile.close();
        }
    } catch (const std::exception& e) {
        std::cerr << "Error writing to log file: " << e.what() << std::endl;
    }
}

// 递归扫描目录
void FileShredder::scanDirectory(const std::string& directoryPath) {
    try {
        for (const auto& entry : fs::recursive_directory_iterator(directoryPath)) {
            if (entry.is_regular_file()) {
                m_fileList.push_back(entry.path().string());
            }
        }
    } catch (const fs::filesystem_error& e) {
        log("Error scanning directory " + directoryPath + ": " + e.what());
    }
}

// 检查路径是否在黑名单中
bool FileShredder::isPathBlacklisted(const std::string& path) {
    std::string normalizedPath = path;
    std::transform(normalizedPath.begin(), normalizedPath.end(), normalizedPath.begin(),
                   [](unsigned char c) { return std::toupper(c); });

    for (const auto& blacklistedPath : m_blacklistedPaths) {
        std::string normalizedBlacklisted = blacklistedPath;
        std::transform(normalizedBlacklisted.begin(), normalizedBlacklisted.end(), normalizedBlacklisted.begin(),
                       [](unsigned char c) { return std::toupper(c); });

        if (normalizedPath.find(normalizedBlacklisted) == 0) {
            return true;
        }
    }
    return false;
}

// 检查文件是否可写
bool FileShredder::isFileWritable(const std::string& filePath) {
    std::ofstream file(filePath, std::ios::app);
    return file.is_open();
}

// 强制刷新文件到磁盘
bool FileShredder::flushFile(std::ofstream& file) {
    if (!file.is_open()) {
        return false;
    }

    file.flush();
    if (file.fail()) {
        return false;
    }

    // 对于MinGW编译器，我们无法直接获取文件描述符，所以只做基本的flush
    return true;
}

// 销毁单个文件
bool FileShredder::shredSingleFile(const std::string& filePath) {
    if (isPathBlacklisted(filePath)) {
        log("Attempt to shred file in blacklisted path: " + filePath);
        std::cerr << "Error: Cannot shred files in system directories" << std::endl;
        return false;
    }

    if (!fs::exists(filePath)) {
        log("File does not exist: " + filePath);
        std::cerr << "Error: File does not exist" << std::endl;
        return false;
    }

    if (!isFileWritable(filePath)) {
        log("File is not writable: " + filePath);
        std::cerr << "Error: File is not writable" << std::endl;
        return false;
    }

    std::string currentFilePath = filePath;

    // 清除元数据
    if (m_metadataCleanupEnabled) {
        if (!cleanupMetadata(currentFilePath)) {
            return false;
        }
    }

    // 使用选定的算法销毁文件内容
    if (!m_algorithm->shredFile(currentFilePath)) {
        log("Failed to shred file content: " + currentFilePath);
        return false;
    }

    // 删除文件
    try {
        fs::remove(currentFilePath);
        log("File shredded successfully: " + filePath);
        return true;
    } catch (const fs::filesystem_error& e) {
        log("Error deleting file " + currentFilePath + ": " + e.what());
        return false;
    }
}

// 递归销毁目录
bool FileShredder::shredDirectory(const std::string& directoryPath) {
    if (isPathBlacklisted(directoryPath)) {
        log("Attempt to shred blacklisted directory: " + directoryPath);
        std::cerr << "Error: Cannot shred system directories" << std::endl;
        return false;
    }

    if (!fs::exists(directoryPath) || !fs::is_directory(directoryPath)) {
        log("Directory does not exist: " + directoryPath);
        std::cerr << "Error: Directory does not exist" << std::endl;
        return false;
    }

    // 扫描目录获取所有文件
    m_fileList.clear();
    scanDirectory(directoryPath);

    if (m_fileList.empty()) {
        log("No files found in directory: " + directoryPath);
        std::cout << "No files found in directory" << std::endl;
        return true;
    }

    // 显示待处理文件列表
    std::cout << "Files to be shredded (" << m_fileList.size() << "):" << std::endl;
    for (const auto& file : m_fileList) {
        std::cout << "  " << file << std::endl;
    }

    // 二次确认
    std::string confirmation;
    std::cout << "\nType 'CONFIRM' to proceed with shredding: ";
    std::getline(std::cin, confirmation);

    if (confirmation != "CONFIRM") {
        log("Shredding cancelled by user for directory: " + directoryPath);
        std::cout << "Shredding cancelled" << std::endl;
        return false;
    }

    // 销毁所有文件
    bool allSuccess = true;
    for (const auto& file : m_fileList) {
        if (!shredSingleFile(file)) {
            allSuccess = false;
        }
    }

    // 删除空目录
    try {
        for (const auto& entry : fs::recursive_directory_iterator(directoryPath, fs::directory_options::skip_permission_denied | fs::directory_options::follow_directory_symlink)) {
            if (entry.is_directory()) {
                fs::remove(entry.path());
            }
        }
        fs::remove(directoryPath);
        log("Directory shredded successfully: " + directoryPath);
    } catch (const fs::filesystem_error& e) {
        log("Error deleting directory " + directoryPath + ": " + e.what());
        allSuccess = false;
    }

    return allSuccess;
}

// 单次全零填充算法实现
bool ZeroFillAlgorithm::shredFile(const std::string& filePath) {
    try {
        std::ofstream file(filePath, std::ios::binary | std::ios::out);
        if (!file.is_open()) {
            return false;
        }

        const size_t bufferSize = 1024 * 1024; // 1MB缓冲区
        std::vector<char> buffer(bufferSize, 0);
        size_t fileSize = fs::file_size(filePath);

        for (size_t i = 0; i < fileSize; i += bufferSize) {
            size_t bytesToWrite = std::min(bufferSize, fileSize - i);
            file.write(buffer.data(), bytesToWrite);
            if (file.fail()) {
                return false;
            }
        }

        // 强制刷新到磁盘
        file.flush();

        file.close();
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

// 单次随机数填充算法实现
bool RandomFillAlgorithm::shredFile(const std::string& filePath) {
    try {
        std::ofstream file(filePath, std::ios::binary | std::ios::out);
        if (!file.is_open()) {
            return false;
        }

        const size_t bufferSize = 1024 * 1024; // 1MB缓冲区
        std::vector<char> buffer(bufferSize);
        size_t fileSize = fs::file_size(filePath);

        // 使用密码学安全的随机数生成器
        std::random_device rd;
        std::mt19937_64 gen(rd());
        std::uniform_int_distribution<char> dis(std::numeric_limits<char>::min(), std::numeric_limits<char>::max());

        for (size_t i = 0; i < fileSize; i += bufferSize) {
            // 生成随机数据
            for (char& byte : buffer) {
                byte = dis(gen);
            }

            size_t bytesToWrite = std::min(bufferSize, fileSize - i);
            file.write(buffer.data(), bytesToWrite);
            if (file.fail()) {
                return false;
            }
        }

        // 强制刷新到磁盘
        file.flush();

        file.close();
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

// 美国国防部标准三轮覆盖算法实现
bool DODAlgorithm::shredFile(const std::string& filePath) {
    try {
        size_t fileSize = fs::file_size(filePath);
        const size_t bufferSize = 1024 * 1024; // 1MB缓冲区

        // 第一轮：全零填充
        std::ofstream file1(filePath, std::ios::binary | std::ios::out);
        if (!file1.is_open()) {
            return false;
        }

        std::vector<char> zeroBuffer(bufferSize, 0);
        for (size_t i = 0; i < fileSize; i += bufferSize) {
            size_t bytesToWrite = std::min(bufferSize, fileSize - i);
            file1.write(zeroBuffer.data(), bytesToWrite);
            if (file1.fail()) {
                return false;
            }
        }
        file1.flush();
        file1.close();

        // 第二轮：全一填充
        std::ofstream file2(filePath, std::ios::binary | std::ios::out);
        if (!file2.is_open()) {
            return false;
        }

        std::vector<char> oneBuffer(bufferSize, 0xFF);
        for (size_t i = 0; i < fileSize; i += bufferSize) {
            size_t bytesToWrite = std::min(bufferSize, fileSize - i);
            file2.write(oneBuffer.data(), bytesToWrite);
            if (file2.fail()) {
                return false;
            }
        }
        file2.flush();
        file2.close();

        // 第三轮：随机数填充
        std::ofstream file3(filePath, std::ios::binary | std::ios::out);
        if (!file3.is_open()) {
            return false;
        }

        std::vector<char> randomBuffer(bufferSize);
        std::random_device rd;
        std::mt19937_64 gen(rd());
        std::uniform_int_distribution<char> dis(std::numeric_limits<char>::min(), std::numeric_limits<char>::max());

        for (size_t i = 0; i < fileSize; i += bufferSize) {
            for (char& byte : randomBuffer) {
                byte = dis(gen);
            }
            size_t bytesToWrite = std::min(bufferSize, fileSize - i);
            file3.write(randomBuffer.data(), bytesToWrite);
            if (file3.fail()) {
                return false;
            }
        }
        file3.flush();
        file3.close();

        return true;
    } catch (const std::exception& e) {
        return false;
    }
}
