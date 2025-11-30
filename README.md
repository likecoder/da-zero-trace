# ZeroTrace File Shredder

ZeroTrace is a high-security file shredder tool developed in C++ that bypasses the operating system's recycle bin mechanism to directly overwrite physical disk sectors. It provides multiple destruction algorithms, metadata obfuscation, and system protection mechanisms to ensure data is irrecoverable and operations are secure.

## Features

### 1. Low-level File Stream Overwriting
- Opens files in binary mode and positions the file pointer at the beginning
- Uses block buffering technology to handle large files efficiently
- Forces system-level IO buffer flushing after each write operation to ensure data is written directly to physical disk

### 2. Multi-level Destruction Algorithms
- **Zero Fill**: Single pass with zeros (fastest, least secure)
- **Random Fill**: Single pass with cryptographically secure random numbers (medium speed, medium security)
- **DoD Standard**: Three-pass overwrite compliant with US Department of Defense standard 5220.22-M (slowest, most secure)

### 3. Anti-forensic and Metadata Clearing
- Renames original files to random meaningless strings before destruction
- Resets file creation, modification, and access times to a fixed early timestamp (1970-01-01)
- Truncates file size to zero bytes to彻底破坏文件系统索引

### 4. Recursive Directory Scanning and Batch Processing
- Supports specifying folder paths for recursive scanning
- Destroys file contents first, then deletes empty directory structures

### 5. System Protection and Interactive Confirmation
- Built-in sensitive path blacklist to prevent accidental operation on operating system core directories
- Displays list of files to be processed before execution
- Requires user to enter specific verification command for secondary confirmation

### 6. Operation Auditing and Logging
- Records detailed destruction task information to local log file
- Includes original file path, algorithm used, operation timestamp, and success/failure status

## System Requirements

- Windows operating system (tested on Windows 10/11)
- C++17 compatible compiler (MSVC 2019+, GCC 8+, Clang 7+)
- CMake 3.12 or higher

## Build Instructions

### Using CMake

1. Create a build directory:
   ```bash
   mkdir build
   cd build
   ```

2. Generate build files:
   ```bash
   cmake ..
   ```

3. Build the project:
   ```bash
   cmake --build . --config Release
   ```

4. The executable file `zerotrace.exe` will be in the `build/Release` directory

## Usage

### Command Line Options

```
ZeroTrace File Shredder - High Security File Destruction Tool
Usage: zerotrace [options] <file/directory path>

Options:
  -h, --help              Show this help message
  -a, --algorithm <type>  Select shredding algorithm:
                          0 - Zero Fill (fastest, least secure)
                          1 - Random Fill (medium speed, medium security)
                          2 - DoD Standard (slowest, most secure - default)
  -n, --no-metadata       Disable metadata cleanup
  -l, --log <path>        Specify log file path (default: shredder.log)
  -q, --quiet             Disable logging
```

### Examples

1. Shred a single file using default DoD algorithm:
   ```bash
   zerotrace C:\Temp\secret.txt
   ```

2. Shred a directory using Random Fill algorithm:
   ```bash
   zerotrace -a 1 C:\Temp\Documents
   ```

3. Shred a directory with custom log file:
   ```bash
   zerotrace -l C:\Logs\shred.log -a 2 C:\Temp\Confidential
   ```

4. Shred a file without metadata cleanup:
   ```bash
   zerotrace -n C:\Temp\tempfile.txt
   ```

## Security Features

### Sensitive Path Blacklist
ZeroTrace prevents accidental shredding of system directories by blocking access to:
- C:\Windows
- C:\Program Files
- C:\Program Files (x86)
- C:\ProgramData
- C:\Users\All Users
- C:\Users\Default
- C:\Users\Public

### Interactive Confirmation
Before any destruction operation, ZeroTrace displays the list of files to be processed and requires the user to type 'CONFIRM' to proceed.

### Logging
All operations are logged to a file (default: shredder.log) with timestamps and detailed information about each file processed.

## License

This project is licensed under the MIT License. See the LICENSE file for details.

## Disclaimer

ZeroTrace is a powerful tool that permanently destroys data. Use it with extreme caution. The authors are not responsible for any data loss or damage caused by the use of this tool.
