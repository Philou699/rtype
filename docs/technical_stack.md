# Technical Stack Choices - R-Type Project

This document explains the technological choices made for the development of the R-Type project, a networked shoot'em up video game.

## Overview

The R-Type project requires:
- A game engine with 2D graphics rendering
- A client-server architecture for multiplayer
- Efficient entity and component management
- A logging system for debugging
- Modern C++ dependency management

## Selected Technologies

### 1. **SFML (Simple and Fast Multimedia Library) - Version 2.6.0**

**Why SFML?**

SFML is a modern and lightweight multimedia library, perfectly suited for 2D game development in C++.

**Advantages:**
- **Ease of use**: Intuitive and well-documented API, ideal for academic projects
- **Performance**: Native optimized C++ library, more performant than solutions based on bindings
- **Complete features**: 2D rendering, audio, user input (keyboard, mouse, joystick), and networking
- **Cross-platform**: Native support for Windows, Linux, macOS
- **Sprite management**: Perfect for 2D games with texture and animation management
- **Active community**: Rich documentation and numerous tutorials available

**Alternatives considered:**
- **SDL2**: Lower level, requires more boilerplate code
- **Raylib**: Simpler but fewer integrated networking features
- **Direct OpenGL**: Too complex for a project of this scope

### 2. **ASIO (Asynchronous I/O) - Version 1.28.0**

**Why ASIO?**

ASIO is a C++ library for asynchronous network programming, essential for a real-time multiplayer game.

**Advantages:**
- **Asynchronous**: Allows managing multiple simultaneous connections without blocking the main thread
- **Performance**: Very efficient for real-time applications requiring low latency
- **Cross-platform**: Works on Windows, Linux, macOS
- **Industry standard**: Used by many C++ projects for networking
- **TCP/UDP**: Support for both protocols as needed (TCP for reliability, UDP for performance)
- **Header-only**: Easy to integrate, no separate compilation needed

**Alternatives considered:**
- **SFML Network**: Simpler but less performant and less flexible
- **Boost.Asio**: Older version, standalone ASIO is more modern
- **Raw sockets**: Too complex and error-prone

### 3. **EnTT - Version 3.12.2**

**Why EnTT?**

EnTT is a modern and performant header-only ECS (Entity Component System) framework for C++.

**Advantages:**
- **Exceptional performance**: Optimized for CPU caching, ideal for games
- **Header-only**: Easy to integrate, no separate compilation
- **ECS architecture**: Enables clear separation of data (Components), logic (Systems), and identities (Entities)
- **Flexibility**: View and group system for efficient component access
- **Modern C++**: Uses latest C++17/20 features (metaprogramming, concepts)
- **Lightweight**: No external dependencies, very fast to compile
- **Documentation**: Well documented with numerous examples

**Alternatives considered:**
- **Unity ECS**: Unity-specific, not suitable for a standalone project
- **Flecs**: More complex, steeper learning curve
- **Custom ECS**: Too much development time for an academic project

### 4. **spdlog - Version 1.12.0**

**Why spdlog?**

spdlog is a fast and modern logging library for C++.

**Advantages:**
- **Performance**: Very fast, optimized for high-performance applications
- **Header-only**: Easy to integrate
- **Modern formatting**: Support for Python-style formatting with `fmt`
- **Multi-thread**: Thread-safe by default
- **Flexibility**: Support for multiple sinks (console, files, etc.)
- **Log levels**: Trace, Debug, Info, Warn, Error, Critical
- **Asynchronous**: Support for asynchronous logging to avoid blocking the main thread

**Alternatives considered:**
- **Boost.Log**: Heavier, dependency on Boost
- **glog**: Less modern, less intuitive API
- **printf/cout**: No level management, not thread-safe

### 5. **CMake - Version 3.20+**

**Why CMake?**

CMake is the industry standard for generating build systems in C++.

**Advantages:**
- **Cross-platform**: Generates project files for different systems (Makefiles, Visual Studio, Xcode, etc.)
- **Industry standard**: Used by the majority of modern C++ projects
- **Integration**: Excellent support with Conan for dependency management
- **Modular**: Allows organizing the project into sub-projects (engine, client, server)
- **C++20**: Native support for modern C++ standards
- **Community**: Large community and numerous resources available

**Alternatives considered:**
- **Make**: Too low-level, requires a lot of manual configuration
- **Bazel**: More complex, steeper learning curve
- **Meson**: Less widespread, less community support

### 6. **Conan - Dependency Manager**

**Why Conan?**

Conan is a modern package manager for C++ that greatly simplifies dependency management.

**Advantages:**
- **Dependency management**: Automatically resolves transitive dependencies
- **Cross-platform**: Automatically handles differences between platforms
- **CMake integration**: Native integration with CMake via CMakeDeps and CMakeToolchain
- **Reproducibility**: Allows locking exact dependency versions
- **Centralized**: Single `conanfile.txt` file for all dependencies
- **Cache**: Caches builds to speed up subsequent compilations
- **Community**: Large repository of available packages (ConanCenter)

**Alternatives considered:**
- **vcpkg**: Popular alternative but less integration with CMake
- **Hunter**: Less maintained, fewer packages available
- **Manual management**: Too much work and source of errors

### 7. **C++20**

**Why C++20?**

C++20 brings many modern features that improve code productivity and safety.

**Advantages:**
- **Concepts**: Enables better type validation at compile time
- **Ranges**: Modern API for manipulating collections
- **Coroutines**: Useful for asynchronous programming (potentially for networking)
- **Modules**: Improves compilation times (future)
- **Modernity**: Used by modern libraries like EnTT
- **Performance**: No overhead compared to previous versions

## Project Architecture

The project is organized into three main components:

1. **Engine**: Shared game engine with ECS logic, rendering systems, etc.
2. **Client**: Client application using SFML for display and ASIO for network communication
3. **Server**: Game server using ASIO to manage connections and game logic

This separation enables:
- Code reusability (shared engine)
- Separate compilation for faster development
- Independent deployment of client and server

## Conclusion

The technological choices made prioritize:
- **Performance**: All libraries are optimized for real-time applications
- **Modernity**: Use of modern standards and libraries (C++20, header-only libraries)
- **Simplicity**: Intuitive APIs to reduce development time
- **Maintainability**: Standardized tools (CMake, Conan) to facilitate collaboration
- **Cross-platform**: All technologies work on major platforms

This technical stack enables the development of a performant multiplayer game while remaining accessible for an academic project.
