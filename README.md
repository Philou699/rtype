# R-Type Project

A video game project in C++20 with client-server architecture and ECS engine.

## 🚀 Quick Start

### Setup and Build

**Linux/macOS:**
```bash
./setup.sh
```

**Windows:**
```cmd
setup.bat
```

The setup scripts will:
- Check for required tools (Conan, CMake)
- Configure the Conan profile
- Install Conan dependencies
- Configure CMake
- Build the project

**Note (Linux)**: The script will attempt to automatically install X11 dependencies with `sudo` if needed. If you don't have sudo rights, install them manually:

```bash
sudo pacman -S libxaw libxcb libfontenc libice libsm libxcomposite libxcursor
```

### Run

```bash
# In one terminal
./build/bin/server

# In another terminal
./build/bin/client
```

## 📁 Project Structure

```
RType/
├── CMakeLists.txt          # Main CMake configuration
├── conanfile.txt           # Conan dependencies
├── setup.sh                # Setup and build script
├── engine/                 # Shared game engine (ECS)
│   ├── CMakeLists.txt
│   └── include/            # Engine headers
├── client/                 # Client application (SFML)
│   ├── CMakeLists.txt
│   └── src/main.cpp
└── server/                 # Server application (ASIO)
    ├── CMakeLists.txt
    └── src/main.cpp
```

## 📚 Documentation

**📖 [Full Developer Documentation](https://YOUR_USERNAME.github.io/G-CPP-500-LYN-5-2-rtype-1)** - Complete online documentation

### Quick Links

- [HOW_TO_CONTRIBUTE.md](HOW_TO_CONTRIBUTE.md) - Contributing guidelines
- [DEPLOY_DOCS.md](DEPLOY_DOCS.md) - Documentation deployment guide
- [docs/BUILD.md](docs/BUILD.md) - Detailed build guide (Linux/macOS)
- [docs/BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md) - Windows build guide
- [docs/technical_stack.md](docs/technical_stack.md) - Technical choices
- [docs/ecs_architecture.md](docs/ecs_architecture.md) - ECS architecture
- [docs/network_protocol.md](docs/network_protocol.md) - Network protocol documentation
- [docs/tasks_part1.md](docs/tasks_part1.md) - Task list

### Documentation Structure

The documentation is built with MkDocs and includes:

- **Getting Started** - Installation and quick start guides
- **Architecture** - ECS, network, and system architecture
- **Network Protocol** - Complete network protocol documentation
- **Development** - Contributing, build guides, technical stack
- **Game Systems** - Modular system, data-driven architecture, registry

## 🛠️ Technologies

- **C++20** - Programming language
- **CMake** 3.20+ - Build system
- **Conan** 2.x - Dependency manager
- **SFML** 2.6.0 - Graphics and windows
- **ASIO** 1.28.0 - Asynchronous networking
- **EnTT** 3.12.2 - ECS system
- **spdlog** 1.12.0 - Logging

## 📝 Notes

The project is configured to build with CMake and Conan. See [docs/BUILD.md](docs/BUILD.md) for more details.

### ⚠️ Platform Compatibility

**Windows Support**: The project can now be built on Windows using `setup.bat`. However, the audio system currently uses Unix-specific commands (`mpv`, `paplay`) and will not work on Windows. See [docs/BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md) for details.

**Known Issue with openal-soft**: If you encounter compilation errors with `openal-soft` (errors related to `enum CompatFlags : uint8_t`), this may be due to a compatibility issue with GCC 15. The `setup.sh` script uses C++17 to compile dependencies, but if the problem persists, consult the troubleshooting section in [docs/BUILD.md](docs/BUILD.md).
