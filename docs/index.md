# R-Type Developer Documentation

Welcome to the comprehensive developer documentation for the **R-Type** project, a multiplayer shoot'em up game built with modern C++20.

## 🎮 About R-Type

R-Type is a networked multiplayer shoot'em up game featuring:

- **Real-time multiplayer gameplay** using UDP networking
- **Entity Component System (ECS)** architecture for efficient game logic
- **Client-server architecture** with authoritative server
- **Cross-platform support** (Linux, macOS, Windows)
- **Modern C++20** with industry-standard libraries

## 🚀 Quick Start

Get started with R-Type in minutes:

```bash
# Clone the repository
git clone https://github.com/YOUR_USERNAME/G-CPP-500-LYN-5-2-rtype-1.git
cd G-CPP-500-LYN-5-2-rtype-1

# Setup and build (Linux/macOS)
./setup.sh

# Or on Windows
setup.bat

# Run the server
./build/bin/server

# Run the client (in another terminal)
./build/bin/client
```

For detailed installation instructions, see the [Installation Guide](getting-started/installation.md).

## 📚 Documentation Overview

### Getting Started
- **[Overview](getting-started/overview.md)** - Project overview and goals
- **[Installation](getting-started/installation.md)** - Setup instructions for all platforms
- **[Quick Start](getting-started/quick-start.md)** - Run your first game

### Architecture
- **[ECS Architecture](architecture/ecs.md)** - Entity Component System design
- **[Network Architecture](architecture/network.md)** - Client-server communication
- **[System Overview](architecture/systems.md)** - Game systems explained

### Network Protocol
- **[Protocol Overview](network/protocol.md)** - Complete network protocol documentation
- **[Message Types](network/messages.md)** - All message types and structures
- **[Implementation](network/implementation.md)** - Network implementation details

### Development
- **[Contributing](development/contributing.md)** - How to contribute to the project
- **[Build Guide](development/build.md)** - Detailed build instructions
- **[Technical Stack](development/technical-stack.md)** - Technology choices and rationale

### Game Systems
- **[Modular System](game-systems/modular.md)** - Modular game architecture
- **[Data-Driven Design](game-systems/data-driven.md)** - JSON-based configuration
- **[Registry Explained](game-systems/registry.md)** - ECS registry deep dive

## 🛠️ Technology Stack

R-Type is built with modern, high-performance technologies:

| Technology | Version | Purpose |
|------------|---------|---------|
| **C++20** | Latest | Programming language |
| **SFML** | 2.6.0 | Graphics and windowing |
| **ASIO** | 1.28.0 | Asynchronous networking |
| **EnTT** | 3.12.2 | Entity Component System |
| **CMake** | 3.20+ | Build system |
| **Conan** | 2.x | Dependency management |
| **spdlog** | 1.12.0 | Logging |

See [Technical Stack](development/technical-stack.md) for detailed rationale.

## 🏗️ Project Structure

```
RType/
├── engine/          # Shared ECS game engine
├── client/          # SFML-based client application
├── server/          # ASIO-based game server
├── tests/           # Unit and integration tests
├── game_configs/    # JSON game configurations
└── docs/            # Documentation
```

## 📖 Key Concepts

### Entity Component System (ECS)

R-Type uses an ECS architecture for efficient game logic:

- **Entities**: Unique identifiers for game objects
- **Components**: Data containers (Position, Velocity, Sprite, etc.)
- **Systems**: Logic that operates on entities with specific components

Learn more in the [ECS Architecture](architecture/ecs.md) documentation.

### Network Protocol

The game uses a custom UDP-based protocol for real-time multiplayer:

- **Low latency** communication
- **Authoritative server** architecture
- **Heartbeat system** for connection management
- **Entity synchronization** for game state

See the [Network Protocol](network/protocol.md) documentation for complete details.

### Client-Server Architecture

- **Server**: Authoritative game state, collision detection, entity management
- **Client**: Rendering, input handling, network communication
- **Synchronization**: Server broadcasts entity updates to all clients

## 🎯 Common Tasks

### Building the Project

```bash
# Automatic setup
./setup.sh  # Linux/macOS
setup.bat   # Windows

# Manual build
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

### Running Tests

```bash
cd build
ctest --output-on-failure
```

### Contributing

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Make your changes
4. Commit with clear messages (`git commit -m 'feat: Add amazing feature'`)
5. Push to your branch (`git push origin feature/amazing-feature`)
6. Open a Pull Request

See [Contributing Guide](development/contributing.md) for detailed guidelines.

## 🔗 Useful Links

- **GitHub Repository**: [View on GitHub](https://github.com/YOUR_USERNAME/G-CPP-500-LYN-5-2-rtype-1)
- **Issues**: [Report a Bug](https://github.com/YOUR_USERNAME/G-CPP-500-LYN-5-2-rtype-1/issues)
- **Discussions**: [Join Discussions](https://github.com/YOUR_USERNAME/G-CPP-500-LYN-5-2-rtype-1/discussions)

## 📝 License

This project is part of an academic program (EPITECH). Please respect academic integrity guidelines.

## 🤝 Support

Need help? Check out:

- [Documentation Index](#documentation-overview)
- [Contributing Guide](development/contributing.md)
- [GitHub Issues](https://github.com/YOUR_USERNAME/G-CPP-500-LYN-5-2-rtype-1/issues)

---

**Happy coding! 🚀**

