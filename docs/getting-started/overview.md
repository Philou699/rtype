# Overview

R-Type is a multiplayer shoot'em up game built with modern C++20, featuring a client-server architecture and an Entity Component System (ECS) engine.

## Project Goals

- **Real-time multiplayer gameplay** with low latency
- **Scalable architecture** using ECS for efficient entity management
- **Cross-platform support** (Linux, macOS, Windows)
- **Modern C++20** with industry-standard libraries
- **Authoritative server** for fair gameplay

## Key Features

### Gameplay
- Multiplayer shoot'em up action
- Real-time entity synchronization
- Multiple game modes (R-Type, Pong)
- Lobby system for matchmaking

### Technical
- Entity Component System (ECS) architecture
- UDP-based networking protocol
- Client-server architecture
- Data-driven game configuration (JSON)
- Modular system design

## Architecture Overview

```
┌─────────────┐         ┌─────────────┐
│   Client    │◄──────►│   Server    │
│   (SFML)    │  UDP   │   (ASIO)    │
└─────────────┘         └─────────────┘
      │                       │
      │                       │
      ▼                       ▼
┌─────────────┐         ┌─────────────┐
│   Engine    │         │   Engine    │
│   (ECS)     │         │   (ECS)     │
└─────────────┘         └─────────────┘
```

### Components

1. **Engine**: Shared ECS game engine with components and systems
2. **Client**: SFML-based rendering and input handling
3. **Server**: ASIO-based authoritative game server

## Technology Stack

- **C++20**: Modern C++ features
- **SFML 2.6.0**: Graphics and windowing
- **ASIO 1.28.0**: Asynchronous networking
- **EnTT 3.12.2**: Entity Component System
- **CMake 3.20+**: Build system
- **Conan 2.x**: Dependency management
- **spdlog 1.12.0**: Logging

## Next Steps

- [Installation Guide](installation.md) - Set up your development environment
- [Quick Start](quick-start.md) - Run your first game
- [ECS Architecture](../architecture/ecs.md) - Learn about the ECS system
- [Network Protocol](../network/protocol.md) - Understand the networking layer

