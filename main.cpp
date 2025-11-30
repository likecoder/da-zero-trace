#include "FileShredder.h"
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <filesystem>

void showHelp() {
    std::cout << "\n=== Zero-Trace File Shredder ===\n";
    std::cout << "A high-security file shredder that bypasses the recycle bin and overwrites file data.\n\n";
    std::cout << "Usage: zero-trace [OPTIONS] <TARGET>\n\n";
    std::cout << "TARGET: Path to the file or directory to shred.\n\n";
    std::cout << "Options:\n";
    std::cout << "  -h, --help              Show this help message and exit.\n";
    std::cout << "  -a, --algorithm <TYPE>  Select the shredding algorithm.\n";
    std::cout << "                           Available types:\n";
    std::cout << "                           0: Zero Overwrite (fastest, single pass with zeros)\n";
    std::cout << "                           1: Random Overwrite (single pass with random data)\n";
    std::cout << "                           2: DOD Standard (3 passes: zeros, ones, random)\n";
    std::cout << "  -b, --buffer <SIZE>     Set the buffer size in bytes (default: 4096).\n";
    std::cout << "  -l, --log <PATH>        Set the log file path (default: shred_log.txt).\n\n";
    std::cout << "Examples:\n";
    std::cout << "  zero-trace C:\\Users\\User\\Documents\\sensitive_file.txt\n";
    std::cout << "  zero-trace -a 2 -b 8192 C:\\Users\\User\\Documents\\secret_folder\n";
    std::cout << "  zero-trace --algorithm 1 --log C:\\Logs\\shred.log C:\\Temp\\file_to_shred.exe\n\n";
    std::cout << "WARNING: This operation is irreversible. Please use with extreme caution.\n";
}

int main(int argc, char* argv[]) {
    std::vector<std::string> args(argv, argv + argc);
    
    // 检查是否需要显示帮助
    if (argc == 1 || std::find(args.begin(), args.end(), "-h") != args.end() ||
        std::find(args.begin(), args.end(), "--help") != args.end()) {
        showHelp();
        return 0;
    }
    
    // 解析命令行参数
    std::string targetPath;
    ShredAlgorithm algorithm = ShredAlgorithm::ZERO_OVERWRITE;
    std::size_t bufferSize = 4096;
    std::string logPath = "shred_log.txt";
    
    for (std::size_t i = 1; i < args.size(); ++i) {
        if (args[i] == "-a" || args[i] == "--algorithm") {
            if (i + 1 < args.size()) {
                int algoType = std::stoi(args[i + 1]);
                switch (algoType) {
                    case 0:
                        algorithm = ShredAlgorithm::ZERO_OVERWRITE;
                        break;
                    case 1:
                        algorithm = ShredAlgorithm::RANDOM_OVERWRITE;
                        break;
                    case 2:
                        algorithm = ShredAlgorithm::DOD_STANDARD;
                        break;
                    default:
                        std::cerr << "Error: Invalid algorithm type. Using default (Zero Overwrite).\n";
                        algorithm = ShredAlgorithm::ZERO_OVERWRITE;
                        break;
                }
                i++;
            } else {
                std::cerr << "Error: Algorithm type not specified. Using default (Zero Overwrite).\n";
            }
        } else if (args[i] == "-b" || args[i] == "--buffer") {
            if (i + 1 < args.size()) {
                bufferSize = std::stoul(args[i + 1]);
                if (bufferSize == 0) {
                    std::cerr << "Error: Buffer size must be greater than 0. Using default (4096).\n";
                    bufferSize = 4096;
                }
                i++;
            } else {
                std::cerr << "Error: Buffer size not specified. Using default (4096).\n";
            }
        } else if (args[i] == "-l" || args[i] == "--log") {
            if (i + 1 < args.size()) {
                logPath = args[i + 1];
                i++;
            } else {
                std::cerr << "Error: Log file path not specified. Using default (shred_log.txt).\n";
            }
        } else {
            if (targetPath.empty()) {
                targetPath = args[i];
            } else {
                std::cerr << "Error: Multiple target paths specified.\n";
                showHelp();
                return 1;
            }
        }
    }
    
    // 检查目标路径是否指定
    if (targetPath.empty()) {
        std::cerr << "Error: Target path not specified.\n";
        showHelp();
        return 1;
    }
    
    // 初始化日志记录器
    if (!Logger::initialize(logPath)) {
        std::cerr << "Warning: Failed to initialize logger. No log will be created.\n";
    }
    
    // 创建FileShredder实例并设置参数
    FileShredder shredder;
    shredder.setAlgorithm(algorithm);
    shredder.setBufferSize(bufferSize);
    
    // 执行销毁操作
    bool success = false;
    if (std::filesystem::is_regular_file(targetPath)) {
        success = shredder.shredFile(targetPath);
    } else if (std::filesystem::is_directory(targetPath)) {
        success = shredder.shredDirectory(targetPath);
    } else {
        std::cerr << "Error: Target is not a file or directory: " << targetPath << std::endl;
        Logger::logShredOperation(targetPath, algorithm, false, "Target is not a file or directory");
    }
    
    // 关闭日志记录器
    Logger::close();
    
    // 输出最终结果
    if (success) {
        std::cout << "\nAll shred operations completed successfully.\n";
        return 0;
    } else {
        std::cout << "\nSome shred operations failed. Please check the log file for details.\n";
        return 1;
    }
}
