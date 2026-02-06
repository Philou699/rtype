# R-Type Build Guide

## Prerequisites

### Arch Linux
```bash
sudo pacman -S cmake gcc conan sfml
```

### Ubuntu/Debian
```bash
sudo apt install cmake g++ python3-pip libsfml-dev
pip3 install conan
```

### macOS
```bash
brew install cmake conan sfml
```

## Quick Installation

Use the automatic script:

```bash
./setup.sh
```

## Manual Installation

### 1. Configure Conan

```bash
# Detect profile
conan profile detect --force

# Ensure C++20 is used
sed -i 's/compiler.cppstd=gnu17/compiler.cppstd=20/' ~/.conan2/profiles/default
```

### 2. Install Dependencies

```bash
conan install . --output-folder=build --build=missing
```

### 3. Build

```bash
# Configuration
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=build/build/Release/generators/conan_toolchain.cmake

# Compilation
cmake --build build --config Release
```

## Running

```bash
# Server
./build/bin/server

# Client (in another terminal)
./build/bin/client
```

## Dependencies

- **SFML 3.0+** : Graphics and windowing (system)
- **Asio** : Asynchronous networking (Conan)
- **EnTT** : Entity Component System (Conan)
- **spdlog** : Logging (Conan)

## Common Issues

### Error with openal-soft
If you encounter a compilation error with `openal-soft`, this is normal - SFML is installed from the system and not via Conan.

### Error "gnu17" or "gnu20"
Modify your Conan profile to use the C++ standard without GNU extensions:
```bash
sed -i 's/compiler.cppstd=gnu.*/compiler.cppstd=20/' ~/.conan2/profiles/default
```

### SFML 2.x vs 3.x
This project uses SFML 3.0+. If you have SFML 2.x, the APIs are different.
