# Build Guide

Detailed build instructions for R-Type on all supported platforms.

## Prerequisites

### Required Tools

- **C++20 compatible compiler**
  - GCC 11+ (Linux)
  - Clang 14+ (macOS/Linux)
  - MSVC 2022+ (Windows)
- **CMake** 3.20 or later
- **Conan** 2.x (dependency manager)
- **Python** 3.8+ (required for Conan)
- **Git** for version control

### Platform-Specific Dependencies

#### Arch Linux
```bash
sudo pacman -S cmake gcc conan sfml libxaw libxcb libfontenc libice libsm libxcomposite libxcursor
```

#### Ubuntu/Debian
```bash
sudo apt install cmake g++ python3-pip libsfml-dev
pip3 install conan
```

#### macOS
```bash
brew install cmake conan sfml
```

#### Windows
- Install [Visual Studio 2022](https://visualstudio.microsoft.com/) with C++ development tools
- Install [CMake](https://cmake.org/download/)
- Install [Python 3.8+](https://www.python.org/downloads/)
- Install Conan via pip: `pip install conan`

## Quick Build

### Linux/macOS

```bash
./setup.sh
```

### Windows

```cmd
setup.bat
```

## Manual Build

### 1. Install Conan Profile

```bash
conan profile detect --force
```

### 2. Install Dependencies

```bash
conan install . --output-folder=build --build=missing
```

### 3. Configure CMake

```bash
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../build/Release/generators/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
```

### 4. Build

```bash
cmake --build . --config Release
```

## Build Output

After building, executables will be in:

```
build/bin/
├── client
└── server
```

## Build Configurations

### Release (Default)

```bash
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### Debug

```bash
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build . --config Debug
```

## Windows-Specific Notes

**Audio System Limitation**: The audio system currently uses Unix-specific commands (`mpv`, `paplay`) and will not work on Windows. This is a known limitation.

## Troubleshooting

### openal-soft Compilation Errors

If you encounter compilation errors with `openal-soft` (errors related to `enum CompatFlags : uint8_t`), this may be due to a compatibility issue with GCC 15. The `setup.sh` script uses C++17 to compile dependencies, but if the problem persists:

1. Try using an older GCC version (GCC 13 or 14)
2. Or manually compile openal-soft with C++17

### Missing Dependencies

If you encounter missing dependency errors:

1. Check that Conan is properly installed: `conan --version`
2. Verify your Conan profile: `conan profile show default`
3. Try rebuilding dependencies: `conan install . --output-folder=build --build=missing`

### CMake Configuration Errors

If CMake fails to configure:

1. Ensure CMake version is 3.20 or later: `cmake --version`
2. Check that the Conan toolchain file exists: `ls build/Release/generators/conan_toolchain.cmake`
3. Try cleaning and rebuilding: `rm -rf build && mkdir build`

## Testing the Build

After building, test the executables:

```bash
# Terminal 1: Start server
./build/bin/server

# Terminal 2: Start client
./build/bin/client
```

## Next Steps

- [Quick Start Guide](../getting-started/quick-start.md) - Run your first game
- [Contributing Guide](contributing.md) - Start contributing

