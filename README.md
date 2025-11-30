# Zero-Trace File Shredder

A high-security file shredder tool developed in C++ that bypasses the operating system recycle bin and overwrites file data directly on physical disk sectors.

## Features

### 1. Low-Level File Stream Overwrite
- Opens files in binary mode and positions the file pointer to the beginning
- Uses block buffering technology to handle large files efficiently
- Forces system IO buffer flushing after each write operation to ensure data is written directly to physical disk

### 2. Multi-Level Destruction Algorithms
- **Zero Overwrite**: Single pass with zeros (fastest option)
- **Random Overwrite**: Single pass with cryptographically secure random data
- **DOD Standard**: Three passes (zeros, ones, random data)符合美国国防部标准

### 3. Anti-Forensic and Metadata Clearing
- Renames files to random meaningless string sequences before deletion
- Resets file creation, modification, and access timestamps to an early fixed timestamp
- Truncates files to zero bytes to彻底破坏文件系统索引

### 4. Recursive Directory Scanning and Batch Processing
- Supports specifying folder paths for batch processing
- Automatically traverses all files in the target directory and its subdirectories
- Destroys file contents first, then deletes empty directory structures

### 5. Critical System Protection and Interactive Confirmation
- Built-in sensitive path blacklist to prevent accidental operations on operating system core directories
- Displays a list of files to be processed before executing destruction tasks
- Forces users to enter a specific verification command for secondary confirmation

### 6. Operation Audit and Logging
- Records detailed execution information of destruction tasks to a local log file
- Log contents include original file path, selected algorithm strength, operation timestamp, and final success or failure status

## Installation

### Prerequisites
- C++17 compatible compiler (GCC 8+, Clang 7+, Visual Studio 2019+)
- CMake 3.10 or higher

### Build Steps

1. **Clone the repository** (if applicable):
   ```bash
   git clone <repository-url>
   cd zero-trace
   ```

2. **Create a build directory**:
   ```bash
   mkdir build
   cd build
   ```

3. **Generate build files with CMake**:
   ```bash
   cmake ..
   ```

4. **Build the project**:
   ```bash
   # For Unix-like systems (GCC/Clang)
   make
   
   # For Windows (Visual Studio)
   cmake --build . --config Release
   ```

5. **Install the executable** (optional):
   ```bash
   # For Unix-like systems
   sudo make install
   
   # For Windows, the executable will be in the Release directory
   ```

## Usage

### Command Line Syntax
```bash
zero-trace [OPTIONS] <TARGET>
```

### Options
- `-h, --help`: Show help message and exit
- `-a, --algorithm <TYPE>`: Select shredding algorithm
  - `0`: Zero Overwrite (fastest, single pass with zeros)
  - `1`: Random Overwrite (single pass with random data)
  - `2`: DOD Standard (3 passes: zeros, ones, random)
- `-b, --buffer <SIZE>`: Set buffer size in bytes (default: 4096)
- `-l, --log <PATH>`: Set log file path (default: shred_log.txt)

### Examples

1. **Shred a single file**:
   ```bash
   zero-trace C:\Users\User\Documents\sensitive_file.txt
   ```

2. **Shred a directory with DOD standard algorithm**:
   ```bash
   zero-trace -a 2 C:\Users\User\Documents\secret_folder
   ```

3. **Shred a file with custom buffer size and log path**:
   ```bash
   zero-trace -b 8192 -l C:\Logs\shred.log C:\Temp\file_to_shred.exe
   ```

## Security Considerations

1. **Irreversible Operation**: Once files are shredded, they cannot be recovered. Always double-check before proceeding.

2. **Sensitive Path Protection**: The tool includes a blacklist of sensitive system directories to prevent accidental damage to the operating system.

3. **Verification Requirement**: Users must enter a specific verification command ("CONFIRM") to execute destruction tasks, reducing the risk of accidental operations.

4. **Random Number Generation**: The tool uses cryptographically secure random number generators for random data overwriting, ensuring high security.

## Logging

The tool records all destruction operations to a log file. The default log file path is `shred_log.txt` in the current working directory. Users can specify a custom log file path using the `-l` or `--log` option.

Log entries include:
- Timestamp of the operation
- Original file path
- Selected shredding algorithm
- Operation status (SUCCESS/FAILED)
- Error message (if operation failed)

## Limitations

1. **Solid-State Drives (SSDs)**: Due to the wear-leveling feature of SSDs, overwriting data may not be as effective as on traditional hard disk drives (HDDs). For SSDs, it is recommended to use the secure erase feature provided by the SSD manufacturer.

2. **File System Limitations**: The tool may not be able to overwrite data that has been fragmented across multiple non-contiguous sectors. However, this is a limitation of all file shredding tools.

3. **Operating System Limitations**: The tool may not be able to overwrite system files or files that are currently in use by the operating system or other applications.

## License

This project is licensed under the MIT License. See the `LICENSE` file for more information.

## Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

## Disclaimer

This tool is provided for educational and informational purposes only. The author is not responsible for any damage or data loss caused by the use of this tool. Users should use this tool at their own risk.
