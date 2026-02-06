# Modular Game System

Documentation for the modular game system architecture.

## Overview

R-Type uses a modular system that allows different game modes (R-Type, Pong) to share the same engine while having different gameplay logic.

## Game Configuration

Games are configured using JSON files in `game_configs/`:

- `rtype.json` - R-Type game configuration
- `pong.json` - Pong game configuration

## Configuration Structure

Each game configuration file contains:

- Entity templates
- Sprite definitions
- Game rules
- Level definitions

## Game Mode Selection

Game modes are selected during connection:

```cpp
struct ConnectMessage {
    char player_name[32];
    uint8_t client_version;
    uint8_t game_mode; // 0 = R-Type, 1 = Pong
};
```

## Server Game Handlers

Different game modes use different handlers:

- `ServerGameplay` - R-Type gameplay handler
- `ServerPong` - Pong gameplay handler

Each handler implements game-specific logic while using the shared ECS engine.

## Further Reading

- [Data-Driven Architecture](data-driven.md) - JSON-based configuration
- [ECS Architecture](../architecture/ecs.md) - Entity Component System

