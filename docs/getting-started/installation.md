# Installation Guide

This guide will help you set up the R-Type development environment on your platform.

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

## Quick Installation

### Linux/macOS

Use the automatic setup script:

```bash
./setup.sh
```

The script will:
1. Check for required tools (Conan, CMake)
2. Configure the Conan profile
3. Install Conan dependencies
4. Configure CMake
5. Build the project

**Note (Linux)**: The script will attempt to automatically install X11 dependencies with `sudo` if needed. If you don't have sudo rights, install them manually:

```bash
sudo pacman -S libxaw libxcb libfontenc libice libsm libxcomposite libxcursor
```

### Windows

Use the automatic setup script:

```cmd
setup.bat
```

## Manual Installation

If you prefer manual setup:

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

## Verify Installation

After installation, verify everything works:

```bash
# Check build output
ls build/bin/

# You should see:
# - client
# - server
```

## Troubleshooting

### openal-soft Compilation Errors

If you encounter compilation errors with `openal-soft` (errors related to `enum CompatFlags : uint8_t`), this may be due to a compatibility issue with GCC 15. The `setup.sh` script uses C++17 to compile dependencies, but if the problem persists:

1. Try using an older GCC version (GCC 13 or 14)
2. Or manually compile openal-soft with C++17

### Windows Audio System

**Note**: The audio system currently uses Unix-specific commands (`mpv`, `paplay`) and will not work on Windows. This is a known limitation. See [BUILD_WINDOWS.md](../development/build.md#windows-specific-notes) for details.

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

## Next Steps

Once installation is complete:

- [Quick Start Guide](quick-start.md) - Run your first game
- [Build Guide](../development/build.md) - Detailed build instructions
- [Contributing Guide](../development/contributing.md) - Start contributing

