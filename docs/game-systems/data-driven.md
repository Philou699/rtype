# Data-Driven Architecture

Documentation for the data-driven game configuration system.

## Overview

R-Type uses JSON-based configuration files to define game entities, sprites, and gameplay rules. This allows for easy modification without recompiling.

## Configuration Files

Game configurations are stored in `game_configs/`:

- `rtype.json` - R-Type game configuration
- `pong.json` - Pong game configuration

## Configuration Structure

### Entity Templates

Entities are defined as templates:

```json
{
  "entities": {
    "enemy_basic_1": {
      "components": {
        "Position": { "x": 0, "y": 0 },
        "Velocity": { "vx": -100, "vy": 0 },
        "Sprite": {
          "textureId": "enemy",
          "sourceRect": { "x": 0, "y": 0, "width": 32, "height": 32 }
        },
        "Enemy": {
          "speed": 100,
          "health": 10,
          "damage": 10
        }
      }
    }
  }
}
```

### Sprite Definitions

Sprites reference texture files and define source rectangles:

```json
{
  "sprites": {
    "player": {
      "textureId": "r-typesheet1",
      "sourceRect": { "x": 0, "y": 0, "width": 64, "height": 64 },
      "layer": 1
    }
  }
}
```

## Loading Configuration

Configurations are loaded at runtime:

```cpp
// Load game configuration
auto config = loadGameConfig("game_configs/rtype.json");

// Create entity from template
auto entity = createEntityFromTemplate(config, "enemy_basic_1");
```

## Benefits

- **No recompilation**: Change game data without rebuilding
- **Easy iteration**: Quickly test different configurations
- **Modularity**: Different game modes use different configs
- **Extensibility**: Easy to add new entity types

## Further Reading

- [Modular System](modular.md) - Modular game architecture
- [ECS Architecture](../architecture/ecs.md) - Entity Component System

