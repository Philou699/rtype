# Diagramme d'Architecture ECS - R-Type

## 🔄 Flux de Données

```
┌─────────────────────────────────────────────────────────────┐
│                         WORLD                                │
│  ┌──────────────────────────────────────────────────────┐  │
│  │              REGISTRY (EnTT)                          │  │
│  │  ┌──────────┐  ┌──────────┐  ┌──────────┐          │  │
│  │  │ Entity 1 │  │ Entity 2 │  │ Entity 3 │  ...     │  │
│  │  └──────────┘  └──────────┘  └──────────┘          │  │
│  │     │              │              │                  │  │
│  │     ├─ Position    ├─ Position    ├─ Position        │  │
│  │     ├─ Velocity    ├─ Velocity    ├─ Velocity        │  │
│  │     ├─ Sprite      ├─ Sprite      ├─ Sprite          │  │
│  │     ├─ Health      ├─ Health      ├─ Bullet          │  │
│  │     ├─ Player      ├─ Enemy       ├─ Collision       │  │
│  │     └─ Collision   └─ Collision   └─ Collision       │  │
│  └──────────────────────────────────────────────────────┘  │
│                                                             │
│  ┌──────────────────────────────────────────────────────┐  │
│  │                    SYSTEMS                           │  │
│  │                                                       │  │
│  │  1. MovementSystem    → Position += Velocity * dt    │  │
│  │  2. CollisionSystem   → Détection AABB              │  │
│  │  3. WeaponSystem      → Gestion cooldown tirs       │  │
│  │  4. BulletSystem      → Gestion lifetime projectiles│  │
│  │  5. RenderSystem      → Rendu SFML (client)         │  │
│  └──────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

## 🏗️ Structure des Composants

```
COMPONENTS (Données uniquement - POD)
├── Position { x, y }
├── Velocity { vx, vy }
├── Sprite { textureId, sourceRect, scaleX/Y, rotation, layer, color }
├── Health { currentHealth, maxHealth }
├── Collision { width, height, layer }
├── Player { speed, health, maxHealth }
├── Enemy { speed, health, damage, shootTimer, shootInterval }
├── Bullet { damage, lifetime, maxLifetime, ownerId, speed, isPlayerBullet }
├── Background { scrollSpeed, isRepeating, resetPositionX, startPositionX }
├── Projectile { ownerId, damage, speed }
├── MenuEntity { type, isSelected, isHovered }
├── MenuButton { size, colors, animationTime }
├── MenuText { content, colors, fontSize, isCentered }
└── Text { content, fontId, color, fontSize, centered, layer }
```

## ⚙️ Systèmes et leurs Dépendances

```
┌─────────────────┐
│ MovementSystem  │  → Met à jour Position selon Velocity
└────────┬────────┘
         │
         ▼
┌─────────────────┐
│ CollisionSystem │  → Détection AABB entre entités
└────────┬────────┘
         │
         ▼
┌─────────────────┐
│  WeaponSystem   │  → Gère cooldown des armes
└────────┬────────┘
         │
         ▼
┌─────────────────┐
│  BulletSystem   │  → Gère lifetime et destruction des projectiles
└────────┬────────┘
         │
         ▼
┌─────────────────┐
│  RenderSystem   │  → Rendu SFML (client uniquement)
└─────────────────┘
```

## 🎮 Exemple : Création d'un Joueur

```
World::createEntity() + Components
    │
    ├─► Entity player = world.createEntity()
    │
    ├─► registry.emplace<Position>(player, x, y)
    │
    ├─► registry.emplace<Velocity>(player, 0, 0)
    │
    ├─► registry.emplace<Sprite>(player, "player_texture", ...)
    │
    ├─► registry.emplace<Health>(player, 100, 100)
    │
    ├─► registry.emplace<Collision>(player, 32.0f, 32.0f, 0)
    │
    └─► registry.emplace<Player>(player, 200.0f, 100, 100)
```

## 🔄 Exemple : Mise à jour d'une Frame

```
Frame Start (deltaTime = 0.016s)
    │
    ├─► MovementSystem::update()
    │   └─► Pour chaque entité avec Position + Velocity:
    │       Position.x += Velocity.vx * deltaTime
    │       Position.y += Velocity.vy * deltaTime
    │
    ├─► CollisionSystem::update()
    │   └─► Pour chaque paire d'entités avec Position + Collision:
    │       Si collision AABB détectée:
    │           └─► Traiter collision
    │
    ├─► WeaponSystem::update()
    │   └─► Pour chaque entité avec Player:
    │       Gérer cooldown des armes
    │
    ├─► BulletSystem::update()
    │   └─► Pour chaque entité avec Bullet:
    │       Bullet.lifetime -= deltaTime
    │       Si Bullet.lifetime <= 0 ou hors écran:
    │           └─► Détruire entité
    │
    └─► RenderSystem::render()  (Client)
        └─► Pour chaque entité avec Position + Sprite:
            └─► Dessiner sprite à la position (trié par layer)
```

## 🌐 Architecture Client/Serveur

```
┌─────────────────────────────────────────────────────────────┐
│                        SERVEUR                              │
│                                                             │
│  ┌──────────┐                                              │
│  │  World   │  (Authoritative - toutes les entités)        │
│  └────┬─────┘                                              │
│       │                                                     │
│       ├─► MovementSystem                                    │
│       ├─► CollisionSystem                                   │
│       ├─► WeaponSystem                                      │
│       └─► BulletSystem                                      │
│                                                             │
└─────────────────────────────────────────────────────────────┘
                                │
                                │ UDP/TCP (ASIO)
                                │
┌───────────────────────────────┼─────────────────────────────┐
│                               │                             │
│  ┌──────────┐                │                             │
│  │  World   │  (Réplique - entités synchronisées)          │
│  └────┬─────┘                │                             │
│       │                      │                             │
│       ├─► MovementSystem (interpolation/prédiction)         │
│       │                                                      │
│       └─► RenderSystem (SFML)                              │
│           └─► Affichage des sprites                         │
│                                                              │
│                        CLIENT                               │
└─────────────────────────────────────────────────────────────┘
```

## 📊 Performance - SoA (Structure of Arrays)

EnTT stocke les composants en SoA pour optimiser le cache :

```
Traditionnel (AoS - Array of Structures):
Entity 1: [Position][Velocity][Sprite][Health]
Entity 2: [Position][Velocity][Sprite][Health]
Entity 3: [Position][Velocity][Sprite][Health]
         └─ Cache miss fréquent

EnTT (SoA - Structure of Arrays):
Position:  [Pos1][Pos2][Pos3]  ──┐
Velocity:  [Vel1][Vel2][Vel3]  ──┤ Tous les Position ensemble
Sprite:    [Spr1][Spr2][Spr3]  ──┤ → Meilleur cache locality
Health:    [Hlt1][Hlt2][Hlt3]  ──┘
         └─ Cache hit optimal
```

## 🎯 Patterns d'Utilisation

### Pattern 1 : Système Simple (Classe héritant de ISystem)
```cpp
class MovementSystem : public ISystem {
public:
    void update(entt::registry& registry, float deltaTime) override {
        auto view = registry.view<Position, Velocity>();
        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& vel = view.get<Velocity>(entity);
            pos.x += vel.vx * deltaTime;
            pos.y += vel.vy * deltaTime;
        }
    }
};
```

### Pattern 2 : Système avec État (Classe)
```cpp
class CollisionSystem : public ISystem {
public:
    void update(entt::registry& registry, float deltaTime) override {
        // Détection collisions AABB
        // Vérification entre toutes les paires d'entités
    }
    
    bool checkCollision(const Position& posA, const Collision& colA,
                        const Position& posB, const Collision& colB);
};
```

### Pattern 3 : Système avec Logique Métier
```cpp
class BulletSystem : public ISystem {
public:
    void update(entt::registry& registry, float deltaTime) override {
        auto view = registry.view<Bullet, Position>();
        for (auto entity : view) {
            auto& bullet = view.get<Bullet>(entity);
            bullet.lifetime -= deltaTime;
            if (bullet.lifetime <= 0 || isOutOfBounds(pos)) {
                registry.destroy(entity);
            }
        }
    }
};
```

## 🔍 Queries Efficaces avec EnTT

```cpp
// View simple (entités avec Position ET Velocity)
auto view = registry.view<Position, Velocity>();

// View avec exclusion (Position SANS Velocity)
auto view = registry.view<Position>(entt::exclude<Velocity>);

// Group (optimisé pour combinaisons fréquentes)
auto group = registry.group<Position, Velocity, Sprite>();

// Runtime view (dynamique)
auto runtimeView = registry.runtime_view(
    std::forward_as_tuple(registry.storage<Position>()),
    std::forward_as_tuple(registry.storage<Velocity>())
);
```

Cette architecture garantit une **séparation claire des responsabilités**, une **performance optimale** et une **extensibilité** maximale ! 🚀

