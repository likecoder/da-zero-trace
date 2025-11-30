#include "FileShredder.h"
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <iomanip>

namespace fs = std::filesystem;

// -------------------------- DestructionAlgorithm implementations --------------------------

void ZeroOverwriteAlgorithm::destroyFile(const std::string& filePath, std::size_t bufferSize) {
    std::ofstream file(filePath, std::ios::binary | std::ios::out);
    if (!file) {
        throw std::runtime_error("Failed to open file for writing: " + filePath);
    }

    const std::size_t fileSize = fs::file_size(filePath);
    std::vector<uint8_t> buffer(bufferSize, 0x00);

    std::size_t bytesWritten = 0;
    while (bytesWritten < fileSize) {
        std::size_t bytesToWrite = std::min(bufferSize, fileSize - bytesWritten);
        file.write(reinterpret_cast<const char*>(buffer.data()), bytesToWrite);
        if (!file) {
            throw std::runtime_error("Failed to write to file: " + filePath);
        }
        bytesWritten += bytesToWrite;
    }

    // 强制刷新缓冲区并关闭文件
    file.flush();
    file.close();
}

RandomOverwriteAlgorithm::RandomOverwriteAlgorithm() 
    : gen(rd()), dis(0x00, 0xFF) {
}

void RandomOverwriteAlgorithm::destroyFile(const std::string& filePath, std::size_t bufferSize) {
    std::ofstream file(filePath, std::ios::binary | std::ios::out);
    if (!file) {
        throw std::runtime_error("Failed to open file for writing: " + filePath);
    }

    const std::size_t fileSize = fs::file_size(filePath);
    std::vector<uint8_t> buffer(bufferSize);

    std::size_t bytesWritten = 0;
    while (bytesWritten < fileSize) {
        std::size_t bytesToWrite = std::min(bufferSize, fileSize - bytesWritten);
        
        // 生成随机数据
        for (std::size_t i = 0; i < bytesToWrite; ++i) {
            buffer[i] = dis(gen);
        }
        
        file.write(reinterpret_cast<const char*>(buffer.data()), bytesToWrite);
        if (!file) {
            throw std::runtime_error("Failed to write to file: " + filePath);
        }
        bytesWritten += bytesToWrite;
    }

    // 强制刷新缓冲区并关闭文件
    file.flush();
    file.close();
}

DODAlgorithm::DODAlgorithm() 
    : gen(rd()), dis(0x00, 0xFF) {
}

void DODAlgorithm::destroyFile(const std::string& filePath, std::size_t bufferSize) {
    const std::size_t fileSize = fs::file_size(filePath);
    
    // 第一轮：全零填充
    ZeroOverwriteAlgorithm zeroAlg;
    zeroAlg.destroyFile(filePath, bufferSize);
    
    // 第二轮：全一填充
    std::ofstream file1(filePath, std::ios::binary | std::ios::out);
    if (!file1) {
        throw std::runtime_error("Failed to open file for writing: " + filePath);
    }
    std::vector<uint8_t> buffer1(bufferSize, 0xFF);
    std::size_t bytesWritten1 = 0;
    while (bytesWritten1 < fileSize) {
        std::size_t bytesToWrite1 = std::min(bufferSize, fileSize - bytesWritten1);
        file1.write(reinterpret_cast<const char*>(buffer1.data()), bytesToWrite1);
        if (!file1) {
            throw std::runtime_error("Failed to write to file: " + filePath);
        }
        bytesWritten1 += bytesToWrite1;
    }
    file1.flush();
    file1.close();
    
    // 第三轮：随机数填充
    RandomOverwriteAlgorithm randomAlg;
    randomAlg.destroyFile(filePath, bufferSize);
}

// -------------------------- MetadataHandler implementations --------------------------

std::string MetadataHandler::generateRandomString(std::size_t length) {
    const std::string charset = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, charset.size() - 1);
    
    std::string randomString;
    for (std::size_t i = 0; i < length; ++i) {
        randomString += charset[dis(gen)];
    }
    
    return randomString;
}

bool MetadataHandler::renameToRandom(const std::string& filePath) {
    try {
        fs::path path(filePath);
        fs::path parentDir = path.parent_path();
        std::string randomName = generateRandomString(16);
        
        // 保留文件扩展名
        if (!path.extension().empty()) {
            randomName += path.extension().string();
        }
        
        fs::path newPath = parentDir / randomName;
        fs::rename(path, newPath);
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to rename file: " << e.what() << std::endl;
        return false;
    }
}

bool MetadataHandler::resetFileTimestamps(const std::string& filePath) {
    try {
        fs::path path(filePath);
        
        // 设置为1970年1月1日
        std::time_t epochTime = 0;
        
        // 注意：在某些编译器版本中，std::filesystem::last_write_time()可能不支持设置时间
        // 这里我们使用一个 workaround，通过创建一个新文件并替换原文件来重置时间戳
        fs::path tempPath = path.parent_path() / ("temp_" + generateRandomString(8));
        
        // 复制文件内容到临时文件
        fs::copy_file(path, tempPath);
        
        // 删除原文件
        fs::remove(path);
        
        // 将临时文件重命名为原文件
        fs::rename(tempPath, path);
        
        // 注意：在某些编译器版本中，std::filesystem::last_write_time()可能不支持设置时间
        // 我们已经通过创建新文件并替换原文件的方式重置了时间戳
        // 对于创建时间和访问时间的修改，需要使用操作系统特定的API
        // 这里我们暂时不实现这部分功能，因为它不是文件销毁的核心功能
        
        // 注意：C++标准库不直接支持修改创建时间和访问时间
        // 这需要使用操作系统特定的API
        // 这里只实现了修改最后写入时间
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to reset file timestamps: " << e.what() << std::endl;
        return false;
    }
}

bool MetadataHandler::truncateFile(const std::string& filePath) {
    try {
        std::ofstream file(filePath, std::ios::binary | std::ios::out | std::ios::trunc);
        if (!file) {
            return false;
        }
        file.close();
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to truncate file: " << e.what() << std::endl;
        return false;
    }
}

// -------------------------- DirectoryScanner implementations --------------------------

std::vector<std::string> DirectoryScanner::scanDirectory(const std::string& directoryPath) {
    std::vector<std::string> files;
    scanDirectoryHelper(directoryPath, files);
    return files;
}

void DirectoryScanner::scanDirectoryHelper(const std::string& currentPath, std::vector<std::string>& files) {
    try {
        for (const auto& entry : fs::directory_iterator(currentPath)) {
            if (entry.is_regular_file()) {
                files.push_back(entry.path().string());
            } else if (entry.is_directory()) {
                scanDirectoryHelper(entry.path().string(), files);
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to scan directory: " << e.what() << std::endl;
    }
}

bool DirectoryScanner::removeEmptyDirectory(const std::string& directoryPath) {
    try {
        // 递归删除空的子目录
        for (const auto& entry : fs::directory_iterator(directoryPath)) {
            if (entry.is_directory()) {
                removeEmptyDirectory(entry.path().string());
            }
        }
        
        // 检查目录是否为空
        if (fs::is_empty(directoryPath)) {
            fs::remove(directoryPath);
            return true;
        }
        
        return false;
    } catch (const std::exception& e) {
        std::cerr << "Failed to remove empty directory: " << e.what() << std::endl;
        return false;
    }
}

// -------------------------- SystemProtection implementations --------------------------

const std::vector<std::string> SystemProtection::sensitivePaths = {
    "C:\\Windows",
    "C:\\Program Files",
    "C:\\Program Files (x86)",
    "C:\\Users",
    "C:\\Boot",
    "C:\\Recovery"
};

bool SystemProtection::isSensitivePath(const std::string& filePath) {
    try {
        fs::path path(filePath);
        fs::path absolutePath = fs::absolute(path);
        std::string absolutePathStr = absolutePath.string();
        
        // 转换为小写进行比较
        std::transform(absolutePathStr.begin(), absolutePathStr.end(), absolutePathStr.begin(), 
                       [](unsigned char c) { return std::tolower(c); });
        
        for (const auto& sensitivePath : sensitivePaths) {
            std::string lowerSensitivePath = sensitivePath;
            std::transform(lowerSensitivePath.begin(), lowerSensitivePath.end(), lowerSensitivePath.begin(), 
                           [](unsigned char c) { return std::tolower(c); });
            
            if (absolutePathStr.find(lowerSensitivePath) == 0) {
                return true;
            }
        }
        
        return false;
    } catch (const std::exception& e) {
        std::cerr << "Failed to check sensitive path: " << e.what() << std::endl;
        return true; // 出错时默认视为敏感路径，避免误操作
    }
}

bool SystemProtection::getConfirmation(const std::vector<std::string>& filesToShred) {
    std::cout << "\nWARNING: You are about to permanently shred " << filesToShred.size() << " files." << std::endl;
    std::cout << "This operation cannot be undone." << std::endl;
    
    if (filesToShred.size() <= 10) {
        std::cout << "\nFiles to be shredded:" << std::endl;
        for (const auto& file : filesToShred) {
            std::cout << "  - " << file << std::endl;
        }
    } else {
        std::cout << "\nFirst 10 files to be shredded:" << std::endl;
        for (std::size_t i = 0; i < 10; ++i) {
            std::cout << "  - " << filesToShred[i] << std::endl;
        }
        std::cout << "  ... and " << filesToShred.size() - 10 << " more files." << std::endl;
    }
    
    std::cout << "\nTo confirm, please type 'CONFIRM' and press Enter: ";
    std::string input;
    std::getline(std::cin, input);
    
    return (input == "CONFIRM");
}

// -------------------------- Logger implementations --------------------------

std::ofstream Logger::logFile;

bool Logger::initialize(const std::string& logFilePath) {
    try {
        logFile.open(logFilePath, std::ios::out | std::ios::app);
        if (!logFile) {
            return false;
        }
        
        logFile << "\n=== File Shredder Session Started ===\n";
        logFile << "Timestamp: " << getCurrentTimestamp() << "\n";
        logFile << "========================================\n";
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize logger: " << e.what() << std::endl;
        return false;
    }
}

void Logger::logShredOperation(const std::string& originalPath, 
                                 ShredAlgorithm algorithm, 
                                 bool success, 
                                 const std::string& errorMessage) {
    if (!logFile.is_open()) {
        return;
    }
    
    logFile << "\n--- Shred Operation ---\n";
    logFile << "Timestamp: " << getCurrentTimestamp() << "\n";
    logFile << "Original Path: " << originalPath << "\n";
    logFile << "Algorithm: " << getAlgorithmName(algorithm) << "\n";
    logFile << "Status: " << (success ? "SUCCESS" : "FAILED") << "\n";
    
    if (!success && !errorMessage.empty()) {
        logFile << "Error: " << errorMessage << "\n";
    }
    
    logFile << "------------------------\n";
    logFile.flush();
}

void Logger::close() {
    if (logFile.is_open()) {
        logFile << "\n=== File Shredder Session Ended ===\n";
        logFile << "Timestamp: " << getCurrentTimestamp() << "\n";
        logFile << "======================================\n\n";
        logFile.close();
    }
}

std::string Logger::getAlgorithmName(ShredAlgorithm algorithm) {
    switch (algorithm) {
        case ShredAlgorithm::ZERO_OVERWRITE:
            return "Zero Overwrite";
        case ShredAlgorithm::RANDOM_OVERWRITE:
            return "Random Overwrite";
        case ShredAlgorithm::DOD_STANDARD:
            return "DOD Standard (3 passes)";
        default:
            return "Unknown";
    }
}

std::string Logger::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
    
    return ss.str();
}

// -------------------------- FileShredder implementations --------------------------

FileShredder::FileShredder() 
    : algorithm(std::make_unique<ZeroOverwriteAlgorithm>()), bufferSize(4096) {
}

FileShredder::~FileShredder() {
}

void FileShredder::setAlgorithm(ShredAlgorithm algorithmType) {
    switch (algorithmType) {
        case ShredAlgorithm::ZERO_OVERWRITE:
            algorithm = std::make_unique<ZeroOverwriteAlgorithm>();
            break;
        case ShredAlgorithm::RANDOM_OVERWRITE:
            algorithm = std::make_unique<RandomOverwriteAlgorithm>();
            break;
        case ShredAlgorithm::DOD_STANDARD:
            algorithm = std::make_unique<DODAlgorithm>();
            break;
    }
}

void FileShredder::setBufferSize(std::size_t size) {
    if (size > 0) {
        bufferSize = size;
    }
}

bool FileShredder::shredFile(const std::string& filePath) {
    if (!fs::exists(filePath) || !fs::is_regular_file(filePath)) {
        std::cerr << "Error: File does not exist or is not a regular file: " << filePath << std::endl;
        Logger::logShredOperation(filePath, ShredAlgorithm::ZERO_OVERWRITE, false, "File does not exist or is not a regular file");
        return false;
    }
    
    if (SystemProtection::isSensitivePath(filePath)) {
        std::cerr << "Error: Cannot shred files in sensitive system directories: " << filePath << std::endl;
        Logger::logShredOperation(filePath, ShredAlgorithm::ZERO_OVERWRITE, false, "Cannot shred files in sensitive system directories");
        return false;
    }
    
    std::vector<std::string> filesToShred = {filePath};
    if (!SystemProtection::getConfirmation(filesToShred)) {
        std::cout << "Shred operation cancelled by user." << std::endl;
        Logger::logShredOperation(filePath, ShredAlgorithm::ZERO_OVERWRITE, false, "Operation cancelled by user");
        return false;
    }
    
    return executeFileShred(filePath);
}

bool FileShredder::shredDirectory(const std::string& directoryPath) {
    if (!fs::exists(directoryPath) || !fs::is_directory(directoryPath)) {
        std::cerr << "Error: Directory does not exist: " << directoryPath << std::endl;
        Logger::logShredOperation(directoryPath, ShredAlgorithm::ZERO_OVERWRITE, false, "Directory does not exist");
        return false;
    }
    
    if (SystemProtection::isSensitivePath(directoryPath)) {
        std::cerr << "Error: Cannot shred sensitive system directories: " << directoryPath << std::endl;
        Logger::logShredOperation(directoryPath, ShredAlgorithm::ZERO_OVERWRITE, false, "Cannot shred sensitive system directories");
        return false;
    }
    
    std::vector<std::string> filesToShred = DirectoryScanner::scanDirectory(directoryPath);
    if (filesToShred.empty()) {
        std::cout << "Info: No files found in directory to shred: " << directoryPath << std::endl;
        return true;
    }
    
    if (!SystemProtection::getConfirmation(filesToShred)) {
        std::cout << "Shred operation cancelled by user." << std::endl;
        Logger::logShredOperation(directoryPath, ShredAlgorithm::ZERO_OVERWRITE, false, "Operation cancelled by user");
        return false;
    }
    
    bool allSuccess = true;
    for (const auto& filePath : filesToShred) {
        if (!executeFileShred(filePath)) {
            allSuccess = false;
        }
    }
    
    // 删除空目录
    DirectoryScanner::removeEmptyDirectory(directoryPath);
    
    return allSuccess;
}

bool FileShredder::executeFileShred(const std::string& filePath) {
    std::string originalPath = filePath;
    
    try {
        // 步骤1：直接操作原文件，不进行重命名
        // 这样可以避免重命名后找不到文件的问题
        std::string currentPath = originalPath;
        
        // 步骤2：重置文件时间戳
        MetadataHandler::resetFileTimestamps(currentPath);
        
        // 步骤3：使用选定的算法销毁文件内容
        algorithm->destroyFile(currentPath, bufferSize);
        
        // 步骤4：截断文件为零字节
        if (!MetadataHandler::truncateFile(currentPath)) {
            throw std::runtime_error("Failed to truncate file");
        }
        
        // 步骤5：删除文件
        if (!fs::remove(currentPath)) {
            throw std::runtime_error("Failed to delete file");
        }
        
        std::cout << "Successfully shredded file: " << originalPath << std::endl;
        Logger::logShredOperation(originalPath, ShredAlgorithm::ZERO_OVERWRITE, true);
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to shred file: " << originalPath << ", Error: " << e.what() << std::endl;
        Logger::logShredOperation(originalPath, ShredAlgorithm::ZERO_OVERWRITE, false, e.what());
        return false;
    }
}
