# R-Type Build Guide - Windows

## Prerequisites

### Required Software

1. **Visual Studio 2022** (or later) with C++ Desktop Development workload
   - Or **MinGW-w64** with GCC 11+ or Clang 14+
   - C++20 support is required

2. **CMake** 3.20 or later
   - Download from: https://cmake.org/download/
   - Add to PATH during installation

3. **Python** 3.8 or later
   - Download from: https://www.python.org/downloads/
   - Ensure "Add Python to PATH" is checked

4. **Conan** 2.x
   ```powershell
   pip install conan
   ```

## Quick Installation

Use the automatic script:

```cmd
setup.bat
```

This script will:
- Check for required tools (Conan, CMake)
- Configure the Conan profile
- Install Conan dependencies
- Configure CMake
- Build the project

## Manual Installation

### 1. Configure Conan

```cmd
conan profile detect --force
```

Edit the default profile to use C++20:
- Profile location: `%USERPROFILE%\.conan2\profiles\default`
- Change `compiler.cppstd=17` to `compiler.cppstd=20`

### 2. Install Dependencies

```cmd
conan install . --output-folder=build --build=missing
```

### 3. Configure CMake

**Using Visual Studio:**
```cmd
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=build\build\Release\generators\conan_toolchain.cmake
```

**Using MinGW:**
```cmd
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=build\build\Release\generators\conan_toolchain.cmake
```

### 4. Build

**Using Visual Studio:**
```cmd
cmake --build build --config Release --parallel
```

**Using MinGW:**
```cmd
cmake --build build --config Release -j%NUMBER_OF_PROCESSORS%
```

## Running

```cmd
REM In one terminal
build\bin\Release\server.exe

REM In another terminal
build\bin\Release\client.exe
```

## Dependencies

All dependencies are managed via Conan:
- **SFML 2.6.1** : Graphics and windowing (via Conan)
- **Asio 1.28.0** : Asynchronous networking (via Conan)
- **EnTT 3.12.2** : Entity Component System (via Conan)
- **spdlog 1.12.0** : Logging (via Conan)
- **nlohmann_json 3.11.3** : JSON parsing (via Conan)

Audio dependencies (OpenAL, Vorbis, FLAC) are bundled with SFML on Windows, so no additional system packages are needed.

## Known Limitations

### Audio System
⚠️ **The current audio system uses Unix-specific commands (`mpv`, `paplay`) and will not work on Windows.**

The `AudioManager` class currently relies on external Unix tools. To enable audio on Windows, you would need to:
1. Enable SFML Audio in `conanfile.txt` (change `sfml/*:audio=False` to `sfml/*:audio=True`)
2. Refactor `AudioManager` to use SFML's `sf::Music` and `sf::Sound` classes instead of system commands

## Common Issues

### Error: "compiler.cppstd" not set
Edit your Conan profile and add:
```
compiler.cppstd=20
```

### Error: CMake can't find SFML
Ensure Conan dependencies are installed first:
```cmd
conan install . --output-folder=build --build=missing
```

### Error: Missing DLL files at runtime
Copy the required DLLs to the executable directory:
- SFML DLLs from Conan package
- Visual C++ Redistributables (if using MSVC)

### Error: "pkg-config not found"
This is normal on Windows. The build system automatically uses SFML's bundled dependencies instead of system packages.

### Audio not working
The current audio implementation uses Unix commands. Audio will be silent on Windows until the AudioManager is refactored to use SFML Audio.

## Notes

- The project uses **SFML 2.6.1** via Conan (not system SFML)
- Audio is disabled in `conanfile.txt`, so audio dependencies are handled by SFML's bundled libraries
- The build system automatically detects Windows and uses appropriate dependency resolution

