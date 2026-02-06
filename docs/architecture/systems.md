# System Overview

Overview of all systems in the R-Type engine.

## System Execution Order

Systems are executed in a specific order each frame:

1. **MovementSystem** - Updates entity positions
2. **CollisionSystem** - Detects collisions
3. **WeaponSystem** - Manages weapon cooldowns
4. **BulletSystem** - Manages bullet lifetimes
5. **RenderSystem** (client only) - Renders entities

## System Details

### MovementSystem

Updates entity positions based on velocity.

**Required Components**: `Position`, `Velocity`

**Functionality**:
- Applies velocity to position each frame
- Handles screen boundaries
- Updates position: `pos += vel * deltaTime`

### CollisionSystem

Detects collisions between entities using AABB (Axis-Aligned Bounding Box).

**Required Components**: `Position`, `Collision`

**Functionality**:
- Checks collisions between all entity pairs
- Filters by collision layer
- Triggers collision callbacks

### WeaponSystem

Manages weapon cooldowns and shooting.

**Required Components**: `Player`

**Functionality**:
- Tracks weapon cooldown timers
- Determines if entity can shoot
- Resets cooldowns after shooting

### BulletSystem

Manages bullet lifetimes and cleanup.

**Required Components**: `Bullet`, `Position`

**Functionality**:
- Decrements bullet lifetime each frame
- Destroys expired bullets
- Removes off-screen bullets

### RenderSystem

Renders entities to the screen (client only).

**Required Components**: `Position`, `Sprite`

**Functionality**:
- Renders sprites in layer order
- Handles texture loading
- Manages rendering state

## System Registration

Systems are registered with the `World`:

```cpp
world.registerSystem(std::make_unique<MovementSystem>());
world.registerSystem(std::make_unique<CollisionSystem>());
world.registerSystem(std::make_unique<WeaponSystem>());
world.registerSystem(std::make_unique<BulletSystem>());

// Client only
world.setRenderSystem(std::make_unique<RenderSystemWrapper>(renderSystem));
```

## Custom Systems

You can create custom systems by implementing `ISystem`:

```cpp
class CustomSystem : public ISystem {
public:
    void update(entt::registry& registry, float deltaTime) override {
        auto view = registry.view<YourComponent>();
        for (auto entity : view) {
            // Your logic here
        }
    }
};
```

## Further Reading

- [ECS Architecture](ecs.md) - Complete ECS documentation
- [Network Architecture](network.md) - Network system overview

