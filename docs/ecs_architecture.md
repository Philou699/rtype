# Architecture ECS - R-Type Engine

## 📐 Vue d'ensemble

Cette architecture ECS (Entity Component System) est conçue pour R-Type, un shoot'em up en temps réel nécessitant :
- **Performance** : Mise à jour de centaines d'entités par frame (60 FPS)
- **Flexibilité** : Ajout facile de nouveaux types d'entités (ennemis, power-ups, etc.)
- **Séparation des responsabilités** : Logique serveur vs rendu client
- **Extensibilité** : Facile d'ajouter de nouveaux systèmes et composants

## 🏗️ Structure de l'Architecture

```
engine/
├── include/
│   └── engine/
│       ├── Entity.hpp            # Type alias pour les entités
│       ├── World.hpp             # Classe principale gérant registry + systèmes
│       ├── ISystem.hpp           # Interface de base pour les systèmes
│       │
│       ├── components/           # Composants (données uniquement)
│       │   ├── Position.hpp      # Position 2D (x, y)
│       │   ├── Velocity.hpp       # Vélocité 2D (vx, vy)
│       │   ├── Sprite.hpp        # Informations de rendu (textureId, rect, layer)
│       │   ├── Health.hpp        # Points de vie (currentHealth, maxHealth)
│       │   ├── Collision.hpp     # Collision AABB (width, height, layer)
│       │   ├── Player.hpp        # Component joueur (speed, health, maxHealth)
│       │   ├── Enemy.hpp         # Component ennemi (speed, health, damage)
│       │   ├── Bullet.hpp        # Component projectile (damage, lifetime, speed)
│       │   └── Gameplay.hpp      # Composants gameplay (Background, Projectile, Menu, Text)
│       │
│       └── systems/              # Systèmes (logique)
│           ├── MovementSystem.hpp    # Met à jour Position selon Velocity
│           ├── CollisionSystem.hpp    # Détection AABB
│           ├── WeaponSystem.hpp       # Gestion cooldown des armes
│           ├── BulletSystem.hpp       # Gestion lifetime des projectiles
│           ├── RenderSystem.hpp       # Interface abstraite pour le rendu
│           └── RenderSystemWrapper.hpp # Wrapper pour intégrer RenderSystem
```

## 🧩 Composants (Components)

### Principe
Les composants sont des **structures de données simples** (POD - Plain Old Data) sans logique. Ils représentent les propriétés des entités.

### Composants de Base

#### `Position` - Position 2D
```cpp
struct Position {
    float x = 0.0f;
    float y = 0.0f;
};
```

#### `Velocity` - Vélocité 2D
```cpp
struct Velocity {
    float vx = 0.0f;
    float vy = 0.0f;
};
```

#### `Sprite` - Informations de rendu
```cpp
struct Sprite {
    std::string textureId;        // Identifiant de texture (géré par TextureManager)
    struct Rectangle {
        int x, y, width, height;  // Rectangle source (pour spritesheet)
    } sourceRect;
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    float rotation = 0.0f;        // Rotation en degrés
    float originX = 0.5f;         // Origine pour rotation/scaling (normalisée)
    float originY = 0.5f;
    struct Color {
        unsigned char r, g, b, a; // Couleur et transparence
    } color;
    int layer = 0;                // Ordre de rendu (layer)
    bool visible = true;
    bool flipX = false;
    bool flipY = false;
};
```

#### `Health` - Points de vie
```cpp
struct Health {
    int currentHealth;            // Points de vie actuels
    int maxHealth;                 // Points de vie maximum
    
    Health() = default;
    Health(int maxHealth_, int currentHealth_);
};
```

#### `Collision` - Collision AABB
```cpp
struct Collision {
    float width;                   // Largeur de la hitbox
    float height;                  // Hauteur de la hitbox
    int layer;                     // Layer pour filtrage des collisions
    
    Collision(float w = 0.0f, float h = 0.0f, int collisionLayer = 0);
};
```

### Composants Spécifiques au Jeu

#### `Player` - Component joueur
```cpp
struct Player {
    float speed = 200.0f;          // Vitesse de déplacement
    int health = 100;               // Points de vie actuels
    int maxHealth = 100;           // Points de vie maximum
    
    Player() = default;
    Player(float playerSpeed, int playerHealth = 100);
};
```

#### `Enemy` - Component ennemi
```cpp
struct Enemy {
    float speed = 100.0f;          // Vitesse de déplacement
    int health = 10;                // Points de vie
    int damage = 10;                // Dégâts infligés
    float shootTimer = 0.0f;        // Timer pour les tirs
    float shootInterval = 2.0f;     // Intervalle entre les tirs
    
    Enemy() = default;
    Enemy(float enemySpeed, int enemyHealth = 10, int enemyDamage = 10);
};
```

#### `Bullet` - Component projectile
```cpp
struct Bullet {
    int damage = 10;                // Dégâts infligés
    float lifetime = 5.0f;          // Temps restant avant destruction
    float maxLifetime = 5.0f;       // Temps de vie maximum
    uint32_t ownerId = 0;           // ID de l'entité propriétaire
    float speed = 500.0f;           // Vitesse du projectile
    bool isPlayerBullet = true;     // Tiré par joueur ou ennemi
    
    Bullet() = default;
    Bullet(int damage_, float lifetime_, uint32_t ownerId_, 
           float speed_, bool isPlayerBullet_ = true);
};
```

#### Composants Gameplay (dans `Gameplay.hpp`)
```cpp
// Background pour scrolling
struct Background {
    float scrollSpeed = 50.0f;
    bool isRepeating = true;
    float resetPositionX = -100.0f;
    float startPositionX = 800.0f;
};

// Projectile (alternative à Bullet)
struct Projectile {
    uint32_t ownerId = 0;
    float damage = 10.0f;
    float speed = 500.0f;
};

// Composants pour les menus
struct MenuEntity {
    enum Type { TITLE, START_BUTTON, OPTIONS_BUTTON, EXIT_BUTTON, BACKGROUND_STAR };
    Type type = BACKGROUND_STAR;
    bool isSelected = false;
    bool isHovered = false;
};

struct MenuButton {
    sf::Vector2f size{200.0f, 50.0f};
    sf::Color normalColor, hoveredColor, selectedColor;
    float animationTime = 0.0f;
};

struct MenuText {
    std::string content;
    sf::Color textColor, hoveredTextColor, selectedTextColor;
    int fontSize = 24;
    bool isCentered = true;
};

struct Text {
    std::string content;
    std::string fontId = "__fallback_font__";
    sf::Color color{255, 255, 255, 255};
    int fontSize = 24;
    bool centered = true;
    int layer = 1;
};
```

## ⚙️ Systèmes (Systems)

### Principe
Les systèmes contiennent la **logique** et opèrent sur les entités ayant les composants requis. Ils sont exécutés chaque frame dans un ordre défini.

### Systèmes de Base

#### `MovementSystem` - Mise à jour des positions
**Composants requis** : `Position`, `Velocity`

**Responsabilités** :
- Met à jour `Position` selon `Velocity` et le deltaTime
- Gère les limites de l'écran (wrap-around ou destruction)

**Exécution** : Chaque frame, avant les collisions

#### `CollisionSystem` - Détection de collisions
**Composants requis** : `Position`, `Collision`

**Responsabilités** :
- Détection AABB (Axis-Aligned Bounding Box)
- Vérification des collisions entre toutes les paires d'entités
- Méthode `checkCollision()` pour tester deux entités

**Exécution** : Après MovementSystem

#### `WeaponSystem` - Gestion des armes
**Composants requis** : `Player`

**Responsabilités** :
- Gère le cooldown des armes pour les joueurs
- Méthodes `canShoot()` et `resetCooldown()` pour gérer les tirs
- Le cooldown est géré automatiquement chaque frame

**Exécution** : Après MovementSystem

#### `BulletSystem` - Gestion des projectiles
**Composants requis** : `Bullet`, `Position`

**Responsabilités** :
- Met à jour le `lifetime` des projectiles
- Détruit les projectiles expirés ou hors écran
- Gère la destruction automatique des bullets

**Exécution** : Après WeaponSystem

#### `RenderSystem` - Interface de rendu
**Composants requis** : `Position`, `Sprite`

**Responsabilités** :
- Interface abstraite pour le rendu (classe abstraite)
- Méthodes virtuelles : `initialize()`, `render()`, `beginFrame()`, `endFrame()`
- Implémentation côté client avec SFML via `RenderSystemWrapper`
- Tri par `layer` pour le rendu correct

**Exécution** : Dernier système, uniquement côté client

#### `RenderSystemWrapper` - Wrapper pour RenderSystem
**Composants requis** : `Position`, `Sprite`

**Responsabilités** :
- Wrapper qui implémente `ISystem` et utilise `RenderSystem`
- Permet d'intégrer `RenderSystem` dans le système de `World`
- Appelle `RenderSystem::render()` dans sa méthode `update()`

**Exécution** : Dernier système, uniquement côté client

## 🌍 World - Classe Principale

### Responsabilités
La classe `World` est le **point d'entrée** de l'engine ECS. Elle :
- Gère le `Registry` EnTT
- Contient et exécute les systèmes dans l'ordre
- Fournit des méthodes pour créer/supprimer des entités
- Gère le cycle de vie (update, render)

### Interface Réelle
```cpp
class World {
public:
    World();
    ~World();

    // Gestion des entités
    Entity createEntity();
    void destroyEntity(Entity entity);
    bool isValid(Entity entity) const;

    // Accès au registry EnTT
    entt::registry& getRegistry();
    const entt::registry& getRegistry() const;

    // Gestion des systèmes
    void registerSystem(std::unique_ptr<ISystem> system);
    void setRenderSystem(std::unique_ptr<ISystem> renderSystemWrapper);
    void update(float deltaTime);
    void render(float deltaTime = 0.0f);  // Uniquement côté client

private:
    entt::registry _registry;
    std::vector<std::unique_ptr<ISystem>> _systems;
    std::unique_ptr<ISystem> _renderSystem;  // Système de rendu séparé
};
```

## 🔄 Cycle de Vie d'une Frame

### Côté Serveur
```
1. MovementSystem::update()      // Mise à jour positions
2. CollisionSystem::update()     // Détection collisions
3. WeaponSystem::update()        // Gestion cooldown armes
4. BulletSystem::update()        // Gestion lifetime projectiles
```

### Côté Client
```
1. MovementSystem::update()      // Mise à jour positions (interpolation)
2. CollisionSystem::update()     // Détection collisions (optionnel)
3. WeaponSystem::update()        // Gestion cooldown armes
4. BulletSystem::update()        // Gestion lifetime projectiles
5. RenderSystem::render()        // Rendu SFML
```

## 🎯 Patterns et Bonnes Pratiques

### 1. Utilisation d'EnTT Views
Pour des performances optimales, utiliser les `view` et `group` d'EnTT :

```cpp
// ✅ BON : Utiliser une view pour itérer efficacement
auto view = registry.view<Position, Velocity>();
for (auto entity : view) {
    auto& pos = view.get<Position>(entity);
    auto& vel = view.get<Velocity>(entity);
    pos.x += vel.vx * deltaTime;
    pos.y += vel.vy * deltaTime;
}

// ❌ MAUVAIS : Itérer manuellement (lent)
for (auto entity : registry.view<Position>()) {
    if (registry.all_of<Velocity>(entity)) {
        // ...
    }
}
```

### 2. Systèmes comme Fonctions
Les systèmes peuvent être des fonctions libres ou des classes :

```cpp
// Option 1 : Fonction libre (simple)
void movementSystem(Registry& registry, float deltaTime) {
    auto view = registry.view<Position, Velocity>();
    for (auto entity : view) {
        // ...
    }
}

// Option 2 : Classe (plus flexible, peut avoir un état)
class MovementSystem : public ISystem {
public:
    void update(entt::registry& registry, float deltaTime) override {
        auto view = registry.view<Position, Velocity>();
        for (auto entity : view) {
            // ...
        }
    }
};
```

### 3. Events avec EnTT
Utiliser le système d'événements d'EnTT pour la communication entre systèmes :

```cpp
// Définir un événement
struct CollisionEvent {
    Entity entity1;
    Entity entity2;
    ColliderType type1;
    ColliderType type2;
};

// Émettre un événement
dispatcher.trigger<CollisionEvent>(entity1, entity2, type1, type2);

// Écouter un événement
dispatcher.sink<CollisionEvent>().connect<&HealthSystem::onCollision>(this);
```

### 4. Tags vs Components
- **Tag components** : Structures vides pour marquer des entités (`Player`, `Enemy`)
- **Data components** : Contiennent des données (`Position`, `Health`)

```cpp
// Tag component (vide)
struct Player {};

// Data component (avec données)
struct Health {
    int currentHp;
    int maxHp;
};
```

## 📊 Performance

### Optimisations EnTT
- **SoA (Structure of Arrays)** : EnTT stocke les composants en SoA pour un meilleur cache locality
- **Views** : Accès efficace aux entités avec certains composants
- **Groups** : Pour les combinaisons fréquentes de composants

### Recommandations
1. **Minimiser les allocations** : Réutiliser les entités avec object pooling
2. **Batch operations** : Traiter les entités par lots
3. **Spatial partitioning** : Pour les collisions, utiliser un quadtree ou grid
4. **Dirty flags** : Marquer les entités qui ont changé pour éviter les mises à jour inutiles

## 🔌 Intégration Client/Serveur

### Serveur (Authoritative)
- Toutes les entités de jeu sont gérées côté serveur
- Le serveur exécute tous les systèmes de logique
- Le serveur envoie les mises à jour aux clients

### Client (Rendu + Prédiction)
- Le client reçoit les mises à jour du serveur
- Le client peut faire de la prédiction pour les entités locales
- Le client gère uniquement le `RenderSystem`

## 📝 Exemple d'Utilisation

```cpp
// Créer un World
engine::World world;

// Enregistrer les systèmes
world.registerSystem(std::make_unique<engine::MovementSystem>());
world.registerSystem(std::make_unique<engine::CollisionSystem>());
world.registerSystem(std::make_unique<engine::WeaponSystem>());
world.registerSystem(std::make_unique<engine::BulletSystem>());

// Créer une entité joueur
auto& registry = world.getRegistry();
Entity player = world.createEntity();
registry.emplace<Position>(player, 100.0f, 300.0f);
registry.emplace<Velocity>(player, 0.0f, 0.0f);
registry.emplace<Player>(player, 200.0f, 100, 100);
registry.emplace<Sprite>(player, "player_texture");
registry.emplace<Collision>(player, 32.0f, 32.0f, 0);

// Créer une entité ennemi
Entity enemy = world.createEntity();
registry.emplace<Position>(enemy, 800.0f, 200.0f);
registry.emplace<Velocity>(enemy, -100.0f, 0.0f);
registry.emplace<Enemy>(enemy, 100.0f, 50, 10);
registry.emplace<Sprite>(enemy, "enemy_texture");
registry.emplace<Collision>(enemy, 48.0f, 48.0f, 0);

// Boucle de jeu
while (running) {
    float deltaTime = clock.restart().asSeconds();
    world.update(deltaTime);
    world.render(deltaTime);  // Côté client uniquement
}
```

## 🚀 État Actuel

1. ✅ **Structure de base** : Entity, World, ISystem implémentés
2. ✅ **Composants de base** : Position, Velocity, Sprite, Health, Collision, etc.
3. ✅ **Systèmes implémentés** : MovementSystem, CollisionSystem, WeaponSystem, BulletSystem
4. ✅ **RenderSystem** : Interface abstraite + RenderSystemWrapper
5. ✅ **GameConfigLoader** : Chargement de configuration JSON
6. ✅ **GameFactory** : Création d'entités depuis JSON

## 📝 Prochaines Étapes Possibles

1. **Ajouter HealthSystem** : Gestion automatique de la mort des entités
2. **Ajouter AISystem** : Comportement intelligent pour les ennemis
3. **Améliorer CollisionSystem** : Résolution de collisions plus avancée
4. **Synchronisation réseau** : NetworkSystem pour client/serveur
5. **Optimisations** : Spatial partitioning pour collisions, object pooling

Cette architecture est **modulaire**, **performante** et **extensible**, parfaite pour un jeu shoot'em up comme R-Type ! 🎮

