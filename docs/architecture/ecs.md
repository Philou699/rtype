# ECS Architecture

Complete documentation of the Entity Component System (ECS) architecture used in R-Type.

## Overview

The R-Type engine uses an Entity Component System (ECS) architecture designed for:

- **Performance**: Update hundreds of entities per frame (60 FPS)
- **Flexibility**: Easy addition of new entity types (enemies, power-ups, etc.)
- **Separation of concerns**: Server logic vs client rendering
- **Extensibility**: Easy to add new systems and components

## Architecture Structure

```
engine/
├── include/
│   └── engine/
│       ├── Entity.hpp            # Entity type alias
│       ├── World.hpp             # Main class managing registry + systems
│       ├── ISystem.hpp           # Base interface for systems
│       │
│       ├── components/           # Components (data only)
│       │   ├── Position.hpp      # 2D position (x, y)
│       │   ├── Velocity.hpp      # 2D velocity (vx, vy)
│       │   ├── Sprite.hpp        # Rendering info (textureId, rect, layer)
│       │   ├── Health.hpp        # Health points (currentHealth, maxHealth)
│       │   ├── Collision.hpp     # AABB collision (width, height, layer)
│       │   ├── Player.hpp        # Player component (speed, health)
│       │   ├── Enemy.hpp         # Enemy component (speed, health, damage)
│       │   ├── Bullet.hpp        # Bullet component (damage, lifetime, speed)
│       │   └── Gameplay.hpp      # Gameplay components
│       │
│       └── systems/              # Systems (logic)
│           ├── MovementSystem.hpp    # Updates Position based on Velocity
│           ├── CollisionSystem.hpp   # AABB collision detection
│           ├── WeaponSystem.hpp      # Weapon cooldown management
│           ├── BulletSystem.hpp     # Bullet lifetime management
│           ├── RenderSystem.hpp      # Abstract rendering interface
│           └── RenderSystemWrapper.hpp # Wrapper for RenderSystem
```

## Components

### Principle

Components are **simple data structures** (POD - Plain Old Data) without logic. They represent entity properties.

### Base Components

#### `Position` - 2D Position

```cpp
struct Position {
    float x = 0.0f;
    float y = 0.0f;
};
```

#### `Velocity` - 2D Velocity

```cpp
struct Velocity {
    float vx = 0.0f;
    float vy = 0.0f;
};
```

#### `Sprite` - Rendering Information

```cpp
struct Sprite {
    std::string textureId;        // Texture identifier
    struct Rectangle {
        int x, y, width, height;  // Source rectangle (for spritesheet)
    } sourceRect;
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    float rotation = 0.0f;        // Rotation in degrees
    float originX = 0.5f;         // Origin for rotation/scaling (normalized)
    float originY = 0.5f;
    struct Color {
        unsigned char r, g, b, a; // Color and transparency
    } color;
    int layer = 0;                // Render order (layer)
    bool visible = true;
    bool flipX = false;
    bool flipY = false;
};
```

#### `Health` - Health Points

```cpp
struct Health {
    int currentHealth;            // Current health points
    int maxHealth;                // Maximum health points

    Health() = default;
    Health(int maxHealth_, int currentHealth_);
};
```

#### `Collision` - AABB Collision

```cpp
struct Collision {
    float width;                   // Hitbox width
    float height;                  // Hitbox height
    int layer;                     // Layer for collision filtering

    Collision(float w = 0.0f, float h = 0.0f, int collisionLayer = 0);
};
```

### Game-Specific Components

#### `Player` - Player Component

```cpp
struct Player {
    float speed = 200.0f;          // Movement speed
    int health = 100;              // Current health points
    int maxHealth = 100;           // Maximum health points

    Player() = default;
    Player(float playerSpeed, int playerHealth = 100);
};
```

#### `Enemy` - Enemy Component

```cpp
struct Enemy {
    float speed = 100.0f;          // Movement speed
    int health = 10;               // Health points
    int damage = 10;               // Damage dealt
    float shootTimer = 0.0f;        // Timer for shooting
    float shootInterval = 2.0f;    // Interval between shots

    Enemy() = default;
    Enemy(float enemySpeed, int enemyHealth = 10, int enemyDamage = 10);
};
```

#### `Bullet` - Bullet Component

```cpp
struct Bullet {
    int damage = 10;               // Damage dealt
    float lifetime = 5.0f;         // Remaining time before destruction
    float maxLifetime = 5.0f;      // Maximum lifetime
    uint32_t ownerId = 0;          // Owner entity ID
    float speed = 500.0f;          // Bullet speed
    bool isPlayerBullet = true;    // Shot by player or enemy

    Bullet() = default;
    Bullet(int damage_, float lifetime_, uint32_t ownerId_,
           float speed_, bool isPlayerBullet_ = true);
};
```

## Systems

### Principle

Systems contain the **logic** and operate on entities with required components. They are executed each frame in a defined order.

### Base Systems

#### `MovementSystem` - Position Updates

**Required components**: `Position`, `Velocity`

**Responsibilities**:
- Updates `Position` based on `Velocity` and deltaTime
- Handles screen boundaries (wrap-around or destruction)

**Execution**: Each frame, before collisions

#### `CollisionSystem` - Collision Detection

**Required components**: `Position`, `Collision`

**Responsibilities**:
- AABB (Axis-Aligned Bounding Box) detection
- Checks collisions between all entity pairs
- `checkCollision()` method to test two entities

**Execution**: After MovementSystem

#### `WeaponSystem` - Weapon Management

**Required components**: `Player`

**Responsibilities**:
- Manages weapon cooldown for players
- `canShoot()` and `resetCooldown()` methods for shooting management
- Cooldown automatically managed each frame

**Execution**: After MovementSystem

#### `BulletSystem` - Bullet Management

**Required components**: `Bullet`, `Position`

**Responsibilities**:
- Updates bullet `lifetime`
- Destroys expired or off-screen bullets
- Manages automatic bullet destruction

**Execution**: After WeaponSystem

#### `RenderSystem` - Rendering Interface

**Required components**: `Position`, `Sprite`

**Responsibilities**:
- Abstract interface for rendering (abstract class)
- Virtual methods: `initialize()`, `render()`, `beginFrame()`, `endFrame()`
- Client-side implementation with SFML via `RenderSystemWrapper`
- Sorting by `layer` for correct rendering

**Execution**: Last system, client-side only

## World - Main Class

### Responsibilities

The `World` class is the **entry point** of the ECS engine. It:
- Manages the EnTT `Registry`
- Contains and executes systems in order
- Provides methods to create/delete entities
- Manages lifecycle (update, render)

### Interface

```cpp
class World {
public:
    World();
    ~World();

    // Entity management
    Entity createEntity();
    void destroyEntity(Entity entity);
    bool isValid(Entity entity) const;

    // Access to EnTT registry
    entt::registry& getRegistry();
    const entt::registry& getRegistry() const;

    // System management
    void registerSystem(std::unique_ptr<ISystem> system);
    void setRenderSystem(std::unique_ptr<ISystem> renderSystemWrapper);
    void update(float deltaTime);
    void render(float deltaTime = 0.0f);  // Client-side only

private:
    entt::registry _registry;
    std::vector<std::unique_ptr<ISystem>> _systems;
    std::unique_ptr<ISystem> _renderSystem;  // Separate render system
};
```

## Frame Lifecycle

### Server Side

```
1. MovementSystem::update()      // Update positions
2. CollisionSystem::update()     // Collision detection
3. WeaponSystem::update()        // Weapon cooldown management
4. BulletSystem::update()        // Bullet lifetime management
```

### Client Side

```
1. MovementSystem::update()      // Update positions (interpolation)
2. CollisionSystem::update()     // Collision detection (optional)
3. WeaponSystem::update()        // Weapon cooldown management
4. BulletSystem::update()        // Bullet lifetime management
5. RenderSystem::render()        // SFML rendering
```

## Best Practices

### 1. Using EnTT Views

For optimal performance, use EnTT `view` and `group`:

```cpp
// ✅ GOOD: Use a view for efficient iteration
auto view = registry.view<Position, Velocity>();
for (auto entity : view) {
    auto& pos = view.get<Position>(entity);
    auto& vel = view.get<Velocity>(entity);
    pos.x += vel.vx * deltaTime;
    pos.y += vel.vy * deltaTime;
}

// ❌ BAD: Manual iteration (slow)
for (auto entity : registry.view<Position>()) {
    if (registry.all_of<Velocity>(entity)) {
        // ...
    }
}
```

### 2. Systems as Functions

Systems can be free functions or classes:

```cpp
// Function-based system
void movementSystem(entt::registry& registry, float deltaTime) {
    auto view = registry.view<Position, Velocity>();
    for (auto entity : view) {
        // ...
    }
}

// Class-based system
class MovementSystem : public ISystem {
public:
    void update(entt::registry& registry, float deltaTime) override {
        // ...
    }
};
```

### 3. Component Guidelines

- Components should be **POD** (Plain Old Data)
- No logic in components, only data
- Use default constructors when possible
- Document public members with comments

## Performance Considerations

- **EnTT Views**: Use views for efficient component access
- **System Order**: Order systems to minimize cache misses
- **Component Size**: Keep components small for better cache performance
- **Batch Operations**: Process entities in batches when possible

## Further Reading

- [EnTT Documentation](https://github.com/skypjack/entt)
- [ECS Pattern Overview](https://en.wikipedia.org/wiki/Entity_component_system)
- [Registry Explained](../game-systems/registry.md)

