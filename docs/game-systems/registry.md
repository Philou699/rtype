# Registry Explained

Deep dive into the EnTT registry used in R-Type.

## Overview

The `entt::registry` is the core of the ECS system. It stores all entities, components, and provides efficient access patterns.

## Entity Management

### Creating Entities

```cpp
auto entity = registry.create();
```

### Destroying Entities

```cpp
registry.destroy(entity);
```

### Checking Validity

```cpp
if (registry.valid(entity)) {
    // Entity exists
}
```

## Component Management

### Adding Components

```cpp
registry.emplace<Position>(entity, 100.0f, 200.0f);
registry.emplace<Velocity>(entity, 50.0f, 0.0f);
```

### Getting Components

```cpp
auto& pos = registry.get<Position>(entity);
auto& vel = registry.get<Velocity>(entity);
```

### Removing Components

```cpp
registry.remove<Position>(entity);
```

### Checking Components

```cpp
if (registry.all_of<Position, Velocity>(entity)) {
    // Entity has both components
}
```

## Views

Views provide efficient iteration over entities with specific components.

### Single Component View

```cpp
auto view = registry.view<Position>();
for (auto entity : view) {
    auto& pos = view.get<Position>(entity);
    // ...
}
```

### Multi-Component View

```cpp
auto view = registry.view<Position, Velocity>();
for (auto entity : view) {
    auto& pos = view.get<Position>(entity);
    auto& vel = view.get<Velocity>(entity);
    // ...
}
```

### Excluded Components

```cpp
auto view = registry.view<Position>(entt::exclude<Destroyed>);
for (auto entity : view) {
    // Only entities with Position but not Destroyed
}
```

## Groups

Groups provide even faster iteration for common component combinations:

```cpp
auto group = registry.group<Position>(entt::get<Velocity>);
for (auto entity : group) {
    auto& [pos, vel] = group.get<Position, Velocity>(entity);
    // ...
}
```

## Performance Considerations

- **Views**: Use views for efficient component access
- **Groups**: Use groups for frequently accessed component combinations
- **Component Order**: Order components by access frequency in views
- **Cache Locality**: Process entities in batches for better cache performance

## Best Practices

1. Use views for iteration
2. Use groups for frequently accessed combinations
3. Avoid manual entity iteration
4. Keep components small for better cache performance
5. Use `all_of` for component checks

## Further Reading

- [ECS Architecture](../architecture/ecs.md) - Complete ECS documentation
- [EnTT Documentation](https://github.com/skypjack/entt) - Official EnTT docs

