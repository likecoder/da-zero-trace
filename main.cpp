#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <filesystem>
#include "FileShredder.h"

namespace fs = std::filesystem;

void showHelp() {
    std::cout << "ZeroTrace File Shredder - High Security File Destruction Tool" << std::endl;
    std::cout << "Usage: zerotrace [options] <file/directory path>" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -h, --help              Show this help message" << std::endl;
    std::cout << "  -a, --algorithm <type>  Select shredding algorithm:" << std::endl;
    std::cout << "                          0 - Zero Fill (fastest, least secure)" << std::endl;
    std::cout << "                          1 - Random Fill (medium speed, medium security)" << std::endl;
    std::cout << "                          2 - DoD Standard (slowest, most secure - default)" << std::endl;
    std::cout << "  -n, --no-metadata       Disable metadata cleanup" << std::endl;
    std::cout << "  -l, --log <path>        Specify log file path (default: shredder.log)" << std::endl;
    std::cout << "  -q, --quiet             Disable logging" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  zerotrace C:\\Temp\\secret.txt" << std::endl;
    std::cout << "  zerotrace -a 1 C:\\Temp\\Documents" << std::endl;
    std::cout << "  zerotrace -l C:\\Logs\\shred.log -a 2 C:\\Temp\\Confidential" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        showHelp();
        return 1;
    }

    FileShredder shredder;
    std::string targetPath;
    bool showHelpFlag = false;

    // 解析命令行参数
    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "-h" || arg == "--help") {
            showHelpFlag = true;
        } else if (arg == "-a" || arg == "--algorithm") {
            if (i + 1 < argc) {
                int algoType = std::stoi(argv[++i]);
                switch (algoType) {
                    case 0:
                        shredder.setAlgorithm(ShredAlgorithm::ZERO_FILL);
                        break;
                    case 1:
                        shredder.setAlgorithm(ShredAlgorithm::RANDOM_FILL);
                        break;
                    case 2:
                        shredder.setAlgorithm(ShredAlgorithm::DOD_STANDARD);
                        break;
                    default:
                        std::cerr << "Error: Invalid algorithm type. Use 0, 1, or 2." << std::endl;
                        return 1;
                }
            } else {
                std::cerr << "Error: Algorithm type required after -a/--algorithm" << std::endl;
                return 1;
            }
        } else if (arg == "-n" || arg == "--no-metadata") {
            shredder.setMetadataCleanupEnabled(false);
        } else if (arg == "-l" || arg == "--log") {
            if (i + 1 < argc) {
                shredder.setLogFilePath(argv[++i]);
            } else {
                std::cerr << "Error: Log file path required after -l/--log" << std::endl;
                return 1;
            }
        } else if (arg == "-q" || arg == "--quiet") {
            shredder.setLoggingEnabled(false);
        } else {
            if (targetPath.empty()) {
                targetPath = arg;
            } else {
                std::cerr << "Error: Multiple target paths specified." << std::endl;
                return 1;
            }
        }
    }

    if (showHelpFlag) {
        showHelp();
        return 0;
    }

    if (targetPath.empty()) {
        std::cerr << "Error: No target file or directory specified." << std::endl;
        showHelp();
        return 1;
    }

    try {
        std::filesystem::path path(targetPath);
        if (std::filesystem::is_regular_file(path)) {
            // 显示待处理文件
            std::cout << "File to be shredded: " << targetPath << std::endl;

            // 二次确认
            std::string confirmation;
            std::cout << "\nType 'CONFIRM' to proceed with shredding: ";
            std::getline(std::cin, confirmation);

            if (confirmation != "CONFIRM") {
                std::cout << "Shredding cancelled" << std::endl;
                return 0;
            }

            // 销毁单个文件
            if (shredder.shredSingleFile(targetPath)) {
                std::cout << "File shredded successfully" << std::endl;
                return 0;
            } else {
                std::cerr << "Error: Failed to shred file" << std::endl;
                return 1;
            }
        } else if (std::filesystem::is_directory(path)) {
            // 销毁目录
            if (shredder.shredDirectory(targetPath)) {
                std::cout << "Directory shredded successfully" << std::endl;
                return 0;
            } else {
                std::cerr << "Error: Failed to shred directory" << std::endl;
                return 1;
            }
        } else {
            std::cerr << "Error: Target is not a file or directory" << std::endl;
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
