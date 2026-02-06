# Système Modulaire de Configuration de Jeu

## 📋 Vue d'ensemble

Ce document explique comment créer un système modulaire permettant à n'importe qui d'ajouter son jeu à l'engine en utilisant simplement un fichier JSON de configuration. Le système parse le JSON et crée automatiquement les entités, composants et systèmes nécessaires.

## 🎯 Objectifs

- **Simplicité** : Un développeur peut créer un jeu en éditant un seul fichier JSON
- **Flexibilité** : Support de différents types de jeux (shoot'em up, platformer, puzzle, etc.)
- **Extensibilité** : Facile d'ajouter de nouveaux types d'entités et comportements
- **Séparation** : La logique du jeu est séparée de l'engine

## 🏗️ Architecture Proposée

```
engine/
├── include/engine/
│   ├── GameConfigLoader.hpp      # Charge et parse le JSON
│   ├── GameFactory.hpp           # Crée les entités depuis le JSON
│   └── components/               # Composants ECS
│
game_configs/
├── rtype.json                    # Configuration R-Type
├── platformer.json               # Configuration platformer
└── puzzle.json                   # Configuration puzzle
```

## 📄 Structure du Fichier JSON

### Format de Base

```json
{
  "game": {
    "name": "R-Type",
    "version": "1.0.0",
    "window": {
      "width": 1920,
      "height": 1080,
      "title": "R-Type - Space Shooter"
    }
  },
  "entities": [
    {
      "id": "player",
      "type": "player",
      "components": {
        "position": { "x": 100, "y": 300 },
        "velocity": { "vx": 0, "vy": 0 },
        "sprite": {
          "texture": "player",
          "rect": { "x": 0, "y": 0, "width": 64, "height": 64 },
          "scaleX": 1.0,
          "scaleY": 1.0,
          "layer": 1
        },
        "player": {
          "speed": 200.0,
          "health": 100,
          "maxHealth": 100
        },
        "collision": { "width": 64, "height": 64, "layer": 0 }
      }
    },
    {
      "id": "enemy_basic",
      "type": "enemy",
      "components": {
        "position": { "x": 800, "y": 200 },
        "velocity": { "vx": -100, "vy": 0 },
        "sprite": {
          "texture": "enemy",
          "rect": { "x": 0, "y": 0, "width": 48, "height": 48 },
          "layer": 1
        },
        "enemy": {
          "speed": 100.0,
          "health": 50,
          "damage": 10,
          "shootInterval": 2.0
        },
        "collision": { "width": 48, "height": 48, "layer": 0 }
      }
    }
  ],
  "systems": {
    "movement": { "enabled": true, "priority": 1 },
    "collision": { "enabled": true, "priority": 2 },
    "weapon": { "enabled": true, "priority": 3 },
    "bullet": { "enabled": true, "priority": 4 },
    "render": { "enabled": true, "priority": 10 }
  },
  "resources": {
    "textures": [
      { "id": "player", "path": "assets/sprites/player.png" },
      { "id": "enemy", "path": "assets/sprites/enemy.png" },
      { "id": "bullet", "path": "assets/sprites/bullet.png" }
    ],
    "sounds": [
      { "id": "shoot", "path": "assets/sound/shoot.wav" },
      { "id": "explosion", "path": "assets/sound/explosion.wav" }
    ]
  }
}
```

## 🔧 Implémentation

### 1. GameConfigLoader - Parser JSON

Le `GameConfigLoader` charge et parse le fichier JSON, puis stocke les données pour utilisation ultérieure.

```cpp
// engine/include/engine/GameConfigLoader.hpp
#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <fstream>
#include <memory>

namespace engine {

    struct GameConfig {
        struct Window {
            int width = 1920;
            int height = 1080;
            std::string title = "Game";
        };

        struct EntityConfig {
            std::string id;
            std::string type;
            nlohmann::json components;
        };

        std::string name;
        std::string version;
        Window window;
        std::vector<EntityConfig> entities;
        nlohmann::json systems;
        nlohmann::json resources;
    };

    class GameConfigLoader {
    public:
        GameConfigLoader();
        ~GameConfigLoader();

        /**
         * @brief Load configuration from a JSON file
         * @param filepath Path to the JSON configuration file
         * @return true if loaded successfully, false otherwise
         */
        bool loadFromFile(const std::string& filepath);

        /**
         * @brief Get the parsed game configuration
         * @return Reference to the game configuration
         */
        const GameConfig& getConfig() const { return _config; }

        /**
         * @brief Check if configuration is valid
         * @return true if valid, false otherwise
         */
        bool isValid() const { return _isValid; }

    private:
        GameConfig _config;
        bool _isValid = false;

        bool parseGameInfo(const nlohmann::json& json);
        bool parseEntities(const nlohmann::json& json);
        bool parseSystems(const nlohmann::json& json);
        bool parseResources(const nlohmann::json& json);
        bool validateConfig() const;
    };
}
```

### 2. Implémentation du Parser

```cpp
// engine/src/GameConfigLoader.cpp
#include "engine/GameConfigLoader.hpp"
#include <iostream>
#include <exception>

namespace engine {

    GameConfigLoader::GameConfigLoader() = default;
    GameConfigLoader::~GameConfigLoader() = default;

    bool GameConfigLoader::loadFromFile(const std::string& filepath) {
        std::ifstream file(filepath);
        
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open config file: " << filepath << std::endl;
            _isValid = false;
            return false;
        }

        try {
            nlohmann::json jsonData = nlohmann::json::parse(file);
            
            // Parse each section
            if (!parseGameInfo(jsonData)) {
                std::cerr << "Error: Failed to parse game info" << std::endl;
                _isValid = false;
                return false;
            }

            if (!parseEntities(jsonData)) {
                std::cerr << "Error: Failed to parse entities" << std::endl;
                _isValid = false;
                return false;
            }

            if (!parseSystems(jsonData)) {
                std::cerr << "Warning: Failed to parse systems, using defaults" << std::endl;
            }

            if (!parseResources(jsonData)) {
                std::cerr << "Warning: Failed to parse resources" << std::endl;
            }

            if (!validateConfig()) {
                std::cerr << "Error: Configuration validation failed" << std::endl;
                _isValid = false;
                return false;
            }

            _isValid = true;
            std::cout << "Successfully loaded game config: " << _config.name << std::endl;
            return true;

        } catch (const nlohmann::json::parse_error& e) {
            std::cerr << "JSON parse error: " << e.what() << std::endl;
            _isValid = false;
            return false;
        } catch (const std::exception& e) {
            std::cerr << "Error loading config: " << e.what() << std::endl;
            _isValid = false;
            return false;
        }
    }

    bool GameConfigLoader::parseGameInfo(const nlohmann::json& json) {
        if (!json.contains("game")) {
            return false;
        }

        const auto& game = json["game"];
        
        if (game.contains("name")) {
            _config.name = game["name"].get<std::string>();
        }
        
        if (game.contains("version")) {
            _config.version = game["version"].get<std::string>();
        }

        if (game.contains("window")) {
            const auto& window = game["window"];
            if (window.contains("width")) {
                _config.window.width = window["width"].get<int>();
            }
            if (window.contains("height")) {
                _config.window.height = window["height"].get<int>();
            }
            if (window.contains("title")) {
                _config.window.title = window["title"].get<std::string>();
            }
        }

        return true;
    }

    bool GameConfigLoader::parseEntities(const nlohmann::json& json) {
        if (!json.contains("entities") || !json["entities"].is_array()) {
            return false;
        }

        _config.entities.clear();
        
        for (const auto& entityJson : json["entities"]) {
            GameConfig::EntityConfig entity;
            
            if (entityJson.contains("id")) {
                entity.id = entityJson["id"].get<std::string>();
            }
            
            if (entityJson.contains("type")) {
                entity.type = entityJson["type"].get<std::string>();
            }
            
            if (entityJson.contains("components")) {
                entity.components = entityJson["components"];
            }

            _config.entities.push_back(entity);
        }

        return true;
    }

    bool GameConfigLoader::parseSystems(const nlohmann::json& json) {
        if (json.contains("systems")) {
            _config.systems = json["systems"];
            return true;
        }
        return false;
    }

    bool GameConfigLoader::parseResources(const nlohmann::json& json) {
        if (json.contains("resources")) {
            _config.resources = json["resources"];
            return true;
        }
        return false;
    }

    bool GameConfigLoader::validateConfig() const {
        // Validation de base
        if (_config.name.empty()) {
            return false;
        }
        
        if (_config.window.width <= 0 || _config.window.height <= 0) {
            return false;
        }

        return true;
    }
}
```

### 3. GameFactory - Création d'Entités

Le `GameFactory` crée les entités dans le World à partir de la configuration parsée.

```cpp
// engine/include/engine/GameFactory.hpp
#pragma once

#include "engine/World.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/Sprite.hpp"
// ... autres includes de composants

namespace engine {

    class GameFactory {
    public:
        GameFactory(World& world);
        ~GameFactory();

        /**
         * @brief Create all entities from a game configuration
         * @param config The game configuration to use
         * @return true if all entities were created successfully
         */
        bool createEntitiesFromConfig(const GameConfig& config);

        /**
         * @brief Create a single entity from JSON component data
         * @param entityConfig The entity configuration
         * @return The created entity, or invalid entity on failure
         */
        Entity createEntity(const GameConfig::EntityConfig& entityConfig);

    private:
        World& _world;

        // Helper methods to create components from JSON
        void createPositionComponent(Entity entity, const nlohmann::json& json);
        void createVelocityComponent(Entity entity, const nlohmann::json& json);
        void createSpriteComponent(Entity entity, const nlohmann::json& json);
        void createHealthComponent(Entity entity, const nlohmann::json& json);
        void createCollisionComponent(Entity entity, const nlohmann::json& json);
        void createPlayerComponent(Entity entity, const nlohmann::json& json);
        void createEnemyComponent(Entity entity, const nlohmann::json& json);
        void createBackgroundComponent(Entity entity, const nlohmann::json& json);
    };
}
```

### 4. Implémentation de GameFactory

```cpp
// engine/src/GameFactory.cpp
#include "engine/GameFactory.hpp"
#include <iostream>

namespace engine {

    GameFactory::GameFactory(World& world) : _world(world) {}
    GameFactory::~GameFactory() = default;

    bool GameFactory::createEntitiesFromConfig(const GameConfig& config) {
        bool allSuccess = true;

        for (const auto& entityConfig : config.entities) {
            Entity entity = createEntity(entityConfig);
            
            if (!_world.isValid(entity)) {
                std::cerr << "Failed to create entity: " << entityConfig.id << std::endl;
                allSuccess = false;
            } else {
                std::cout << "Created entity: " << entityConfig.id << " (type: " << entityConfig.type << ")" << std::endl;
            }
        }

        return allSuccess;
    }

    Entity GameFactory::createEntity(const GameConfig::EntityConfig& entityConfig) {
        Entity entity = _world.createEntity();

        // Parse and create components based on JSON
        if (entityConfig.components.contains("position")) {
            createPositionComponent(entity, entityConfig.components["position"]);
        }

        if (entityConfig.components.contains("velocity")) {
            createVelocityComponent(entity, entityConfig.components["velocity"]);
        }

        if (entityConfig.components.contains("sprite")) {
            createSpriteComponent(entity, entityConfig.components["sprite"]);
        }

        if (entityConfig.components.contains("health")) {
            createHealthComponent(entity, entityConfig.components["health"]);
        }

        if (entityConfig.components.contains("collision")) {
            createCollisionComponent(entity, entityConfig.components["collision"]);
        }

        if (entityConfig.components.contains("player")) {
            createPlayerComponent(entity, entityConfig.components["player"]);
        }

        if (entityConfig.components.contains("enemy")) {
            createEnemyComponent(entity, entityConfig.components["enemy"]);
        }

        if (entityConfig.components.contains("background")) {
            createBackgroundComponent(entity, entityConfig.components["background"]);
        }

        return entity;
    }

    void GameFactory::createPositionComponent(Entity entity, const nlohmann::json& json) {
        auto& registry = _world.getRegistry();
        
        Position pos;
        if (json.contains("x")) {
            pos.x = json["x"].get<float>();
        }
        if (json.contains("y")) {
            pos.y = json["y"].get<float>();
        }

        registry.emplace<Position>(entity, pos);
    }

    void GameFactory::createVelocityComponent(Entity entity, const nlohmann::json& json) {
        auto& registry = _world.getRegistry();
        
        Velocity vel;
        if (json.contains("vx")) {
            vel.vx = json["vx"].get<float>();
        }
        if (json.contains("vy")) {
            vel.vy = json["vy"].get<float>();
        }

        registry.emplace<Velocity>(entity, vel);
    }

    void GameFactory::createSpriteComponent(Entity entity, const nlohmann::json& json) {
        auto& registry = _world.getRegistry();
        
        Sprite sprite;
        if (json.contains("texture")) {
            sprite.textureId = json["texture"].get<std::string>();
        }
        if (json.contains("rect")) {
            const auto& rect = json["rect"];
            if (rect.contains("x") && rect.contains("y") && 
                rect.contains("width") && rect.contains("height")) {
                sprite.sourceRect = Sprite::Rectangle(
                    rect["x"].get<int>(),
                    rect["y"].get<int>(),
                    rect["width"].get<int>(),
                    rect["height"].get<int>()
                );
            }
        }
        if (json.contains("scaleX")) {
            sprite.scaleX = json["scaleX"].get<float>();
        }
        if (json.contains("scaleY")) {
            sprite.scaleY = json["scaleY"].get<float>();
        }
        if (json.contains("layer")) {
            sprite.layer = json["layer"].get<int>();
        }
        if (json.contains("centerOrigin") && json["centerOrigin"].get<bool>()) {
            sprite.setCenterOrigin();
        }

        registry.emplace<Sprite>(entity, sprite);
    }

    // ... Implémenter les autres méthodes create*Component de la même manière
}
```

## 🚀 Utilisation

### Exemple d'Intégration dans le Main

```cpp
// client/src/main.cpp
#include "engine/World.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/GameFactory.hpp"
#include "engine/systems/MovementSystem.hpp"
#include "engine/systems/CollisionSystem.hpp"
// ... autres includes

int main() {
    // 1. Charger la configuration
    engine::GameConfigLoader configLoader;
    if (!configLoader.loadFromFile("game_configs/rtype.json")) {
        std::cerr << "Failed to load game configuration" << std::endl;
        return 1;
    }

    const auto& config = configLoader.getConfig();

    // 2. Créer le World
    engine::World world;

    // 3. Enregistrer les systèmes selon la configuration
    if (config.systems.contains("movement") && 
        config.systems["movement"]["enabled"].get<bool>()) {
        world.registerSystem(std::make_unique<engine::MovementSystem>());
    }
    
    if (config.systems.contains("collision") && 
        config.systems["collision"]["enabled"].get<bool>()) {
        world.registerSystem(std::make_unique<engine::CollisionSystem>());
    }
    
    // ... autres systèmes

    // 4. Créer les entités depuis la configuration
    engine::GameFactory factory(world);
    if (!factory.createEntitiesFromConfig(config)) {
        std::cerr << "Failed to create some entities" << std::endl;
    }

    // 5. Boucle de jeu
    sf::Clock clock;
    while (window.isOpen()) {
        float deltaTime = clock.restart().asSeconds();
        
        // Gestion des événements
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
        }

        // Update
        world.update(deltaTime);

        // Render
        window.clear();
        world.render();
        window.display();
    }

    return 0;
}
```

## 📝 Exemples de Configurations

### Exemple 1 : Shoot'em Up (R-Type)

```json
{
  "game": {
    "name": "R-Type",
    "version": "1.0.0",
    "window": {
      "width": 1920,
      "height": 1080,
      "title": "R-Type"
    }
  },
  "entities": [
    {
      "id": "player",
      "type": "player",
      "components": {
        "position": { "x": 100, "y": 540 },
        "velocity": { "vx": 0, "vy": 0 },
        "sprite": {
          "texture": "player",
          "rect": { "x": 0, "y": 0, "width": 64, "height": 64 },
          "layer": 1
        },
        "player": {
          "speed": 200.0,
          "health": 100,
          "maxHealth": 100
        },
        "collision": { "width": 64, "height": 64, "layer": 0 }
      }
    }
  ],
  "systems": {
    "movement": { "enabled": true, "priority": 1 },
    "collision": { "enabled": true, "priority": 2 },
    "weapon": { "enabled": true, "priority": 3 },
    "bullet": { "enabled": true, "priority": 4 }
  }
}
```

### Exemple 2 : Platformer

```json
{
  "game": {
    "name": "Platformer",
    "version": "1.0.0",
    "window": {
      "width": 1280,
      "height": 720,
      "title": "My Platformer"
    }
  },
  "entities": [
    {
      "id": "player",
      "type": "player",
      "components": {
        "position": { "x": 100, "y": 500 },
        "velocity": { "vx": 0, "vy": 0 },
        "sprite": {
          "texture": "player",
          "rect": { "x": 0, "y": 0, "width": 32, "height": 32 },
          "layer": 1
        },
        "player": {
          "speed": 150.0,
          "health": 3,
          "maxHealth": 3
        },
        "collision": { "width": 32, "height": 32, "layer": 0 }
      }
    },
    {
      "id": "platform_1",
      "type": "platform",
      "components": {
        "position": { "x": 200, "y": 600 },
        "sprite": {
          "texture": "platform",
          "rect": { "x": 0, "y": 0, "width": 200, "height": 32 },
          "layer": 0
        },
        "collision": { "width": 200, "height": 32, "layer": 0 }
      }
    }
  ],
  "systems": {
    "movement": { "enabled": true, "priority": 1 },
    "collision": { "enabled": true, "priority": 2 }
  }
}
```

## 🔌 Extension du Système

### Ajouter un Nouveau Type de Composant

1. **Créer le composant** dans `engine/include/engine/components/`

```cpp
// engine/include/engine/components/Score.hpp
#pragma once

namespace engine {
    struct Score {
        int points = 0;
        int multiplier = 1;
    };
}
```

2. **Ajouter le parsing dans GameFactory**

```cpp
void GameFactory::createScoreComponent(Entity entity, const nlohmann::json& json) {
    auto& registry = _world.getRegistry();
    
    Score score;
    if (json.contains("points")) {
        score.points = json["points"].get<int>();
    }
    if (json.contains("multiplier")) {
        score.multiplier = json["multiplier"].get<int>();
    }

    registry.emplace<Score>(entity, score);
}
```

3. **Utiliser dans le JSON**

```json
{
  "id": "player",
  "components": {
    "score": {
      "points": 0,
      "multiplier": 1
    }
  }
}
```

### Ajouter un Nouveau Système

1. **Créer le système** dans `engine/include/engine/systems/`

2. **L'enregistrer conditionnellement dans le main**

```cpp
if (config.systems.contains("score") && 
    config.systems["score"]["enabled"].get<bool>()) {
    world.registerSystem(std::make_unique<engine::ScoreSystem>());
}
```

3. **Ajouter dans le JSON**

```json
{
  "systems": {
    "score": { "enabled": true, "priority": 5 }
  }
}
```

## ✅ Avantages de cette Approche

1. **Séparation des préoccupations** : La logique du jeu est dans le JSON, l'engine reste générique
2. **Rapidité de développement** : Créer un nouveau jeu = éditer un fichier JSON
3. **Pas de recompilation** : Changer le jeu ne nécessite pas de rebuild
4. **Facilité de test** : Facile de tester différentes configurations
5. **Modularité** : Chaque jeu peut avoir ses propres systèmes activés/désactivés

## 🎯 Prochaines Étapes

1. **Implémenter GameConfigLoader** avec parsing complet
2. **Implémenter GameFactory** avec création de tous les composants
3. **Créer des templates JSON** pour différents types de jeux
4. **Ajouter la validation** des configurations JSON
5. **Documenter tous les composants** disponibles dans le JSON
6. **Créer un éditeur visuel** (optionnel) pour générer les JSON

## 📚 Ressources

- [Documentation nlohmann/json](https://github.com/nlohmann/json)
- [Architecture ECS](./ecs_architecture.md)
- [Documentation EnTT](https://github.com/skypjack/entt)

---

Ce système modulaire permet à n'importe qui de créer un jeu avec votre engine en quelques minutes ! 🚀

