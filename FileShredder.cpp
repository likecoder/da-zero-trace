#include "FileShredder.h"

// 实现DestroyAlgorithm子类的destroy方法
void ZeroFillAlgorithm::destroy(FileDestroyer& destroyer, const std::filesystem::path& filePath) {
    try {
        // 获取文件大小
        size_t fileSize = std::filesystem::file_size(filePath);
        
        // 确保缓冲区大小适合文件
        size_t bufferSize = std::min(FileDestroyer::BUFFER_SIZE, fileSize);
        
        // 创建全零缓冲区
        std::vector<uint8_t> buffer(bufferSize, 0);
        destroyer.overwriteFile(filePath, buffer);
    } catch (const std::exception& e) {
        destroyer.getLogManager()->log("零填充算法执行异常: " + std::string(e.what()));
    }
}

void RandomFillAlgorithm::destroy(FileDestroyer& destroyer, const std::filesystem::path& filePath) {
    try {
        // 获取文件大小
        size_t fileSize = std::filesystem::file_size(filePath);
        
        // 确保缓冲区大小适合文件
        size_t bufferSize = std::min(FileDestroyer::BUFFER_SIZE, fileSize);
        
        // 生成随机缓冲区
        std::vector<uint8_t> buffer = destroyer.generateSecureRandom(bufferSize);
        destroyer.overwriteFile(filePath, buffer);
    } catch (const std::exception& e) {
        destroyer.getLogManager()->log("随机填充算法执行异常: " + std::string(e.what()));
    }
}

void DoDStandardAlgorithm::destroy(FileDestroyer& destroyer, const std::filesystem::path& filePath) {
    // DoD 5220.22-M标准: 三轮覆盖
    try {
        // 获取文件大小
        size_t fileSize = std::filesystem::file_size(filePath);
        
        // 确保缓冲区大小适合文件
        size_t bufferSize = std::min(FileDestroyer::BUFFER_SIZE, fileSize);
        
        // 第一轮: 写入字符0x00
        std::vector<uint8_t> buffer0(bufferSize, 0x00);
        destroyer.overwriteFile(filePath, buffer0);
        
        // 第二轮: 写入字符0xFF
        std::vector<uint8_t> bufferFF(bufferSize, 0xFF);
        destroyer.overwriteFile(filePath, bufferFF);
        
        // 第三轮: 写入随机数据
        std::vector<uint8_t> randomBuffer = destroyer.generateSecureRandom(bufferSize);
        destroyer.overwriteFile(filePath, randomBuffer);
    } catch (const std::exception& e) {
        destroyer.getLogManager()->log("DoD算法执行异常: " + std::string(e.what()));
    }
}

// FileDestroyer类实现
FileDestroyer::FileDestroyer(std::shared_ptr<DestroyAlgorithm> algorithm, std::shared_ptr<LogManager> logManager)
    : m_algorithm(algorithm), m_logManager(logManager), m_randomEngine(m_randomDevice()) {
}

bool FileDestroyer::destroyFile(const std::filesystem::path& filePath) {
    try {
        if (!std::filesystem::exists(filePath)) {
            m_logManager->log("错误: 文件不存在 - " + filePath.string());
            return false;
        }
        
        if (!std::filesystem::is_regular_file(filePath)) {
            m_logManager->log("错误: 不是常规文件 - " + filePath.string());
            return false;
        }
        
        // 保存原始路径用于日志
        std::string originalPath = filePath.string();
        
        // 创建一个可修改的路径副本
        std::filesystem::path workingPath = filePath;
        
        // 混淆元数据 - 需要返回新的文件路径
        std::filesystem::path newPath = scrambleMetadata(workingPath);
        if (newPath.empty()) {
            m_logManager->log("警告: 元数据混淆失败 - " + originalPath);
            newPath = workingPath; // 如果失败，使用原始路径
        } else {
            workingPath = newPath; // 更新工作路径为新路径
        }
        
        // 执行销毁算法
        m_algorithm->destroy(*this, workingPath);
        
        // 删除文件
        if (std::filesystem::remove(workingPath)) {
            m_logManager->logFileDestroyed(originalPath, m_algorithm->getName(), true);
            return true;
        } else {
            m_logManager->logFileDestroyed(originalPath, m_algorithm->getName(), false);
            return false;
        }
    } catch (const std::exception& e) {
        m_logManager->log("异常: " + std::string(e.what()) + " - " + filePath.string());
        return false;
    }
}

bool FileDestroyer::destroyDirectory(const std::filesystem::path& dirPath) {
    try {
        if (!std::filesystem::exists(dirPath)) {
            m_logManager->log("错误: 目录不存在 - " + dirPath.string());
            return false;
        }
        
        if (!std::filesystem::is_directory(dirPath)) {
            m_logManager->log("错误: 不是目录 - " + dirPath.string());
            return false;
        }
        
        // 收集所有文件（深度优先，先处理子目录）
        std::vector<std::filesystem::path> filesToDestroy;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(dirPath, 
             std::filesystem::directory_options::skip_permission_denied)) {
            if (std::filesystem::is_regular_file(entry)) {
                filesToDestroy.push_back(entry.path());
            }
        }
        
        // 销毁所有文件
        bool allSuccess = true;
        for (const auto& filePath : filesToDestroy) {
            if (!destroyFile(filePath)) {
                allSuccess = false;
            }
        }
        
        // 删除空目录（从最深层开始）
        std::vector<std::filesystem::path> directoriesToRemove;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(dirPath, 
             std::filesystem::directory_options::skip_permission_denied |
             std::filesystem::directory_options::follow_directory_symlink)) {
            if (std::filesystem::is_directory(entry)) {
                directoriesToRemove.push_back(entry.path());
            }
        }
        
        // 反向排序，确保从最深层目录开始删除
        std::sort(directoriesToRemove.begin(), directoriesToRemove.end(), 
                 [](const auto& a, const auto& b) { return a.string().length() > b.string().length(); });
        
        for (const auto& dir : directoriesToRemove) {
            if (std::filesystem::is_empty(dir)) {
                std::filesystem::remove(dir);
            }
        }
        
        // 最后删除顶层目录（如果为空）
        if (std::filesystem::is_empty(dirPath)) {
            std::filesystem::remove(dirPath);
        }
        
        return allSuccess;
    } catch (const std::exception& e) {
        m_logManager->log("目录销毁异常: " + std::string(e.what()) + " - " + dirPath.string());
        return false;
    }
}

bool FileDestroyer::overwriteFile(const std::filesystem::path& filePath, const std::vector<uint8_t>& buffer) {
    try {
        std::ofstream file(filePath, std::ios::binary | std::ios::out);
        if (!file.is_open()) {
            m_logManager->log("错误: 无法打开文件进行覆写 - " + filePath.string());
            return false;
        }
        
        // 获取文件大小
        size_t fileSize = std::filesystem::file_size(filePath);
        size_t remainingSize = fileSize;
        
        // 循环写入数据
        while (remainingSize > 0) {
            size_t writeSize = std::min(remainingSize, buffer.size());
            file.write(reinterpret_cast<const char*>(buffer.data()), writeSize);
            
            // 强制刷新缓冲区到磁盘
            file.flush();
            std::fflush(nullptr);
            
            remainingSize -= writeSize;
        }
        
        file.close();
        return true;
    } catch (const std::exception& e) {
        m_logManager->log("文件覆写异常: " + std::string(e.what()) + " - " + filePath.string());
        return false;
    }
}

std::filesystem::path FileDestroyer::scrambleMetadata(const std::filesystem::path& filePath) {
    try {
        // 保存文件所在目录
        std::filesystem::path parentDir = filePath.parent_path();
        
        // 生成随机文件名
        std::string randomName;
        for (int i = 0; i < 32; ++i) {
            randomName += "0123456789ABCDEF"[m_randomEngine() % 16];
        }
        
        // 重命名文件
        std::filesystem::path newPath = parentDir / randomName;
        std::filesystem::rename(filePath, newPath);
        
        // 重置时间戳为1970-01-01
        try {
            auto oldTime = std::chrono::time_point<std::chrono::system_clock>(std::chrono::seconds(0));
            #ifdef _WIN32
            // Windows平台可能需要不同的时间戳处理
            FILETIME ft;
            LARGE_INTEGER li = {0};
            li.QuadPart = 10000000LL * 60LL * 60LL * 24LL * 365LL * 70LL; // 1970-01-01
            ft.dwLowDateTime = li.LowPart;
            ft.dwHighDateTime = li.HighPart;
            HANDLE hFile = CreateFileW(newPath.wstring().c_str(), GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
            if (hFile != INVALID_HANDLE_VALUE) {
                SetFileTime(hFile, &ft, &ft, &ft);
                CloseHandle(hFile);
            }
            #else
            std::filesystem::last_write_time(newPath, oldTime);
            #endif
        } catch (...) {
            // 如果设置时间戳失败，记录警告但继续执行
            m_logManager->log("警告: 无法设置文件时间戳 - " + newPath.string());
        }
        
        // 返回重命名后的文件路径
        return newPath;
    } catch (const std::exception& e) {
        m_logManager->log("元数据混淆异常: " + std::string(e.what()) + " - " + filePath.string());
        return std::filesystem::path(); // 返回空路径表示失败
    }
}

void FileDestroyer::setAlgorithm(std::shared_ptr<DestroyAlgorithm> algorithm) {
    m_algorithm = algorithm;
}

std::shared_ptr<LogManager> FileDestroyer::getLogManager() const {
    return m_logManager;
}

std::vector<uint8_t> FileDestroyer::generateSecureRandom(size_t size) {
    std::vector<uint8_t> randomData(size);
    
    // 使用Mersenne Twister生成随机数
    for (size_t i = 0; i < size; ++i) {
        randomData[i] = static_cast<uint8_t>(m_randomEngine() & 0xFF);
    }
    
    // 在实际应用中，可以考虑使用更安全的随机数生成方法
    // 例如，在Windows上使用CryptGenRandom，在Linux上使用/dev/urandom
    
    return randomData;
}

// LogManager类实现
LogManager::LogManager(const std::string& logFilePath) {
    m_logFile.open(logFilePath, std::ios::out | std::ios::app);
    if (!m_logFile.is_open()) {
        std::cerr << "警告: 无法打开日志文件 - " << logFilePath << std::endl;
    }
    
    log("===== 零痕迹文件粉碎器启动 =====");
}

LogManager::~LogManager() {
    if (m_logFile.is_open()) {
        log("===== 零痕迹文件粉碎器关闭 =====");
        m_logFile.close();
    }
}

void LogManager::log(const std::string& message) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::string logEntry = getCurrentTimestamp() + " - " + message;
    
    // 输出到控制台
    std::cout << logEntry << std::endl;
    
    // 写入日志文件
    if (m_logFile.is_open()) {
        m_logFile << logEntry << std::endl;
        m_logFile.flush();
    }
}

void LogManager::logFileDestroyed(const std::filesystem::path& filePath, const std::string& algorithm, bool success) {
    std::string status = success ? "成功" : "失败";
    std::string message = "文件销毁" + status + " [" + algorithm + "] - " + filePath.string();
    log(message);
}

std::string LogManager::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto now_c = std::chrono::system_clock::to_time_t(now);
    std::tm now_tm;
    
    #ifdef _WIN32
    localtime_s(&now_tm, &now_c);
    #else
    localtime_r(&now_c, &now_tm);
    #endif
    
    std::stringstream ss;
    ss << std::put_time(&now_tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

// DirectoryScanner类实现
DirectoryScanner::DirectoryScanner(std::shared_ptr<SystemProtector> systemProtector)
    : m_systemProtector(systemProtector) {
}

std::vector<std::filesystem::path> DirectoryScanner::scanDirectory(const std::filesystem::path& dirPath, bool recursive) {
    std::vector<std::filesystem::path> fileList;
    
    if (!std::filesystem::exists(dirPath)) {
        return fileList;
    }
    
    if (!std::filesystem::is_directory(dirPath)) {
        // 如果是文件，直接添加
        if (std::filesystem::is_regular_file(dirPath) && !m_systemProtector->isPathProtected(dirPath)) {
            fileList.push_back(dirPath);
        }
        return fileList;
    }
    
    if (recursive) {
        scanDirectoryRecursive(dirPath, fileList);
    } else {
        // 非递归扫描
        for (const auto& entry : std::filesystem::directory_iterator(dirPath, 
             std::filesystem::directory_options::skip_permission_denied)) {
            if (std::filesystem::is_regular_file(entry) && !m_systemProtector->isPathProtected(entry.path())) {
                fileList.push_back(entry.path());
            }
        }
    }
    
    return fileList;
}

void DirectoryScanner::scanDirectoryRecursive(const std::filesystem::path& dirPath, std::vector<std::filesystem::path>& fileList) {
    try {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(dirPath, 
             std::filesystem::directory_options::skip_permission_denied)) {
            if (std::filesystem::is_regular_file(entry) && !m_systemProtector->isPathProtected(entry.path())) {
                fileList.push_back(entry.path());
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "扫描目录异常: " << e.what() << std::endl;
    }
}

// SystemProtector类实现
SystemProtector::SystemProtector() {
    initializeProtectedPaths();
}

bool SystemProtector::isPathProtected(const std::filesystem::path& path) {
    try {
        std::string pathStr = std::filesystem::canonical(path).string();
        
        // 转换为小写以进行大小写不敏感的匹配
        std::transform(pathStr.begin(), pathStr.end(), pathStr.begin(), ::tolower);
        
        for (const auto& pattern : m_protectedPathPatterns) {
            if (std::regex_search(pathStr, pattern)) {
                return true;
            }
        }
        
        return false;
    } catch (const std::exception&) {
        // 如果无法规范化路径，默认为保护路径
        return true;
    }
}

bool SystemProtector::confirmOperation(const std::vector<std::filesystem::path>& filesToDestroy) {
    std::cout << "\n警告！以下文件将被永久销毁且不可恢复：\n" << std::endl;
    
    // 显示前10个文件，避免输出过多
    size_t displayCount = std::min(filesToDestroy.size(), size_t(10));
    for (size_t i = 0; i < displayCount; ++i) {
        std::cout << "  " << filesToDestroy[i].string() << std::endl;
    }
    
    if (filesToDestroy.size() > displayCount) {
        std::cout << "  ... 以及其他 " << (filesToDestroy.size() - displayCount) << " 个文件" << std::endl;
    }
    
    std::cout << "\n销毁文件总数: " << filesToDestroy.size() << std::endl;
    std::cout << "\n请确认是否继续操作？" << std::endl;
    std::cout << "输入 'DESTROY' 确认执行永久销毁: " << std::flush;
    
    std::string confirmation;
    std::getline(std::cin, confirmation);
    
    return (confirmation == "DESTROY");
}

void SystemProtector::initializeProtectedPaths() {
    // 初始化受保护路径模式
    // Windows系统路径
    m_protectedPathPatterns.push_back(std::regex(R"(.*[\\/]windows[\\/].*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(.*[\\/]program files[\\/].*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(.*[\\/]program files \(x86\)[\\/].*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(.*[\\/]system32[\\/].*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(.*[\\/]syswow64[\\/].*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(.*[\\/]appdata[\\/].*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(.*[\\/]users[\\/].*[\\/]desktop[\\/].*)", std::regex::icase));
    
    // Linux系统路径
    m_protectedPathPatterns.push_back(std::regex(R"(^/bin/.*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(^/sbin/.*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(^/lib/.*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(^/usr/.*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(^/etc/.*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(^/proc/.*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(^/sys/.*)", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(^/boot/.*)", std::regex::icase));
    
    // 主分区根目录
    m_protectedPathPatterns.push_back(std::regex(R"(^[a-zA-Z]:\\$")", std::regex::icase));
    m_protectedPathPatterns.push_back(std::regex(R"(^/$)", std::regex::icase));
}

// ZeroTraceApp类实现
ZeroTraceApp::ZeroTraceApp() {
    m_logManager = std::make_shared<LogManager>();
    m_protector = std::make_shared<SystemProtector>();
    m_scanner = std::make_shared<DirectoryScanner>(m_protector);
    
    // 默认使用DoD标准算法
    m_destroyer = std::make_shared<FileDestroyer>(selectAlgorithm(3), m_logManager);
}

int ZeroTraceApp::run(int argc, char* argv[]) {
    std::cout << "==========================================" << std::endl;
    std::cout << "          零痕迹文件粉碎器 v1.0          " << std::endl;
    std::cout << "  高安全性文件粉碎工具 - 数据不可恢复    " << std::endl;
    std::cout << "==========================================\n" << std::endl;
    
    // 处理命令行参数
    if (argc < 2) {
        displayHelp();
        return 1;
    }
    
    std::string command = argv[1];
    
    if (command == "-h" || command == "--help") {
        displayHelp();
        return 0;
    }
    
    if (command == "-v" || command == "--version") {
        displayVersion();
        return 0;
    }
    
    if (command == "destroy") {
        if (argc < 3) {
            std::cerr << "错误: 请指定要销毁的文件或目录路径\n" << std::endl;
            displayHelp();
            return 1;
        }
        
        // 解析算法参数
        int algorithmType = 3; // 默认DoD算法
        if (argc >= 4) {
            try {
                algorithmType = std::stoi(argv[3]);
            } catch (...) {
                std::cerr << "错误: 无效的算法类型参数，使用默认算法\n" << std::endl;
            }
        }
        
        m_destroyer->setAlgorithm(selectAlgorithm(algorithmType));
        
        std::string targetPath = argv[2];
        std::filesystem::path path(targetPath);
        
        // 检查路径是否受保护
        if (m_protector->isPathProtected(path)) {
            std::cerr << "错误: 目标路径受到保护，不允许操作\n" << std::endl;
            return 1;
        }
        
        // 扫描目标路径
        std::vector<std::filesystem::path> filesToDestroy;
        if (std::filesystem::is_directory(path)) {
            filesToDestroy = m_scanner->scanDirectory(path, true);
        } else if (std::filesystem::is_regular_file(path)) {
            filesToDestroy.push_back(path);
        } else {
            std::cerr << "错误: 无效的文件或目录路径\n" << std::endl;
            return 1;
        }
        
        // 确认操作
        if (filesToDestroy.empty()) {
            std::cout << "没有找到可销毁的文件\n" << std::endl;
            return 0;
        }
        
        if (!m_protector->confirmOperation(filesToDestroy)) {
            std::cout << "操作已取消\n" << std::endl;
            return 0;
        }
        
        // 执行销毁
        std::cout << "\n开始执行文件销毁操作...\n" << std::endl;
        bool success;
        
        if (std::filesystem::is_directory(path)) {
            success = m_destroyer->destroyDirectory(path);
        } else {
            success = m_destroyer->destroyFile(path);
        }
        
        std::cout << "\n" << (success ? "销毁操作完成" : "销毁操作部分失败") << "\n" << std::endl;
        std::cout << "详细日志已记录到 zero_trace.log\n" << std::endl;
        
        return success ? 0 : 1;
    }
    
    std::cerr << "错误: 未知命令 - " << command << "\n" << std::endl;
    displayHelp();
    return 1;
}

void ZeroTraceApp::displayHelp() {
    std::cout << "使用方法: zero_trace [命令] [选项]\n" << std::endl;
    std::cout << "命令:\n" << std::endl;
    std::cout << "  destroy [路径] [算法类型]    销毁指定文件或目录" << std::endl;
    std::cout << "  -h, --help                  显示帮助信息" << std::endl;
    std::cout << "  -v, --version               显示版本信息" << std::endl;
    std::cout << "\n算法类型:\n" << std::endl;
    std::cout << "  1                           单次全零填充 (快速)" << std::endl;
    std::cout << "  2                           单次随机数填充" << std::endl;
    std::cout << "  3                           DoD 5220.22-M 三轮覆盖 (最安全)" << std::endl;
    std::cout << "\n示例:\n" << std::endl;
    std::cout << "  zero_trace destroy example.txt 3     使用DoD算法销毁单个文件" << std::endl;
    std::cout << "  zero_trace destroy ./documents/ 2    使用随机数算法销毁目录\n" << std::endl;
}

void ZeroTraceApp::displayVersion() {
    std::cout << "零痕迹文件粉碎器 v1.0\n" << std::endl;
    std::cout << "高安全性文件粉碎工具，支持多种数据销毁算法" << std::endl;
    std::cout << "采用面向对象设计，提供全面的系统保护机制\n" << std::endl;
}

std::shared_ptr<DestroyAlgorithm> ZeroTraceApp::selectAlgorithm(int algorithmType) {
    switch (algorithmType) {
        case 1:
            return std::make_shared<ZeroFillAlgorithm>();
        case 2:
            return std::make_shared<RandomFillAlgorithm>();
        case 3:
        default:
            return std::make_shared<DoDStandardAlgorithm>();
    }
}