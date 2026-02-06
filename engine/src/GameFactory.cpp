/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** GameFactory - Implementation
*/

#include "engine/GameFactory.hpp"
#include "engine/components/Ball.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/Collision.hpp"
#include "engine/components/Gameplay.hpp"
#include "engine/components/Paddle.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Sprite.hpp"
#include "engine/components/Velocity.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>

using json = nlohmann::json;

namespace engine {

GameFactory::GameFactory(World &world) : _world(world) {}
GameFactory::~GameFactory() = default;

bool GameFactory::createEntitiesFromConfig(const GameConfig &config) {
  bool allSuccess = true;

  for (const auto &entityConfig : config.entities) {
    // Skip players and enemies - they are managed dynamically
    // Players are created on connection, enemies by the level system
    if (entityConfig.type == "enemy" || entityConfig.type == "player") {
      std::cout << "Skipping " << entityConfig.type
                << " entity: " << entityConfig.id << " (managed dynamically)"
                << std::endl;
      continue;
    }

    Entity entity = createEntity(entityConfig);

    if (!_world.isValid(entity)) {
      std::cerr << "Failed to create entity: " << entityConfig.id << std::endl;
      allSuccess = false;
    } else {
      std::cout << "Created entity: " << entityConfig.id
                << " (type: " << entityConfig.type << ")" << std::endl;
    }
  }

  return allSuccess;
}

Entity GameFactory::createEntity(const GameConfig::EntityConfig &entityConfig) {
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

  if (entityConfig.components.contains("player")) {
    createPlayerComponent(entity, entityConfig.components["player"]);
  }

  if (entityConfig.components.contains("enemy")) {
    createEnemyComponent(entity, entityConfig.components["enemy"]);
    // Set template ID
    auto &registry = _world.getRegistry();
    auto *enemy = registry.try_get<components::Enemy>(entity);
    if (enemy) {
      enemy->templateId = entityConfig.id;
    }
  }

  if (entityConfig.components.contains("background")) {
    createBackgroundComponent(entity, entityConfig.components["background"]);
  }

  if (entityConfig.components.contains("text")) {
    createTextComponent(entity, entityConfig.components["text"]);
  }

  if (entityConfig.components.contains("bullet")) {
    createBulletComponent(entity, entityConfig.components["bullet"]);
  }

  if (entityConfig.components.contains("collision")) {
    createCollisionComponent(entity, entityConfig.components["collision"]);
  }

  if (entityConfig.components.contains("paddle")) {
    createPaddleComponent(entity, entityConfig.components["paddle"]);
  }

  if (entityConfig.components.contains("ball")) {
    createBallComponent(entity, entityConfig.components["ball"]);
  }

  return entity;
}

void GameFactory::createPositionComponent(Entity entity,
                                          const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  components::Position pos;
  if (json.contains("x")) {
    pos.x = json["x"].get<float>();
  }
  if (json.contains("y")) {
    pos.y = json["y"].get<float>();
  }

  registry.emplace<components::Position>(entity, pos);
}

void GameFactory::createVelocityComponent(Entity entity,
                                          const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  components::Velocity vel;
  if (json.contains("vx")) {
    vel.vx = json["vx"].get<float>();
  }
  if (json.contains("vy")) {
    vel.vy = json["vy"].get<float>();
  }

  registry.emplace<components::Velocity>(entity, vel);
}

void GameFactory::createSpriteComponent(Entity entity,
                                        const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  components::Sprite sprite;

  // By default, sprites are invisible until gameplay state shows them
  sprite.visible = false;

  // Texture ID or path
  if (json.contains("texture")) {
    sprite.textureId = json["texture"].get<std::string>();
  } else if (json.contains("textureId")) {
    sprite.textureId = json["textureId"].get<std::string>();
  }

  // Source rectangle
  if (json.contains("rect")) {
    const auto &rect = json["rect"];
    if (rect.contains("x") && rect.contains("y") && rect.contains("width") &&
        rect.contains("height")) {
      // Support both int and float for coordinates
      int x = 0, y = 0, width = 0, height = 0;

      // Parse x
      if (rect["x"].is_number_integer()) {
        x = rect["x"].get<int>();
      } else if (rect["x"].is_number_float()) {
        x = static_cast<int>(std::round(rect["x"].get<float>()));
      }

      // Parse y
      if (rect["y"].is_number_integer()) {
        y = rect["y"].get<int>();
      } else if (rect["y"].is_number_float()) {
        y = static_cast<int>(std::round(rect["y"].get<float>()));
      }

      // Parse width
      if (rect["width"].is_number_integer()) {
        width = rect["width"].get<int>();
      } else if (rect["width"].is_number_float()) {
        width = static_cast<int>(std::round(rect["width"].get<float>()));
      }

      // Parse height
      if (rect["height"].is_number_integer()) {
        height = rect["height"].get<int>();
      } else if (rect["height"].is_number_float()) {
        height = static_cast<int>(std::round(rect["height"].get<float>()));
      }

      // Only set sourceRect if we have valid dimensions
      if (width > 0 && height > 0) {
        sprite.sourceRect = components::Sprite::Rectangle(x, y, width, height);
      }
    }
  }

  // Scale
  if (json.contains("scaleX")) {
    sprite.scaleX = json["scaleX"].get<float>();
  }
  if (json.contains("scaleY")) {
    sprite.scaleY = json["scaleY"].get<float>();
  }
  if (json.contains("scale")) {
    float scale = json["scale"].get<float>();
    sprite.setScale(scale);
  }

  // Rotation
  if (json.contains("rotation")) {
    sprite.rotation = json["rotation"].get<float>();
  }

  // Origin
  if (json.contains("originX")) {
    sprite.originX = json["originX"].get<float>();
  }
  if (json.contains("originY")) {
    sprite.originY = json["originY"].get<float>();
  }
  if (json.contains("centerOrigin") && json["centerOrigin"].get<bool>()) {
    sprite.setCenterOrigin();
  }

  // Color
  if (json.contains("color")) {
    const auto &color = json["color"];
    unsigned char r = 255, g = 255, b = 255, a = 255;
    if (color.contains("r"))
      r = color["r"].get<unsigned char>();
    if (color.contains("g"))
      g = color["g"].get<unsigned char>();
    if (color.contains("b"))
      b = color["b"].get<unsigned char>();
    if (color.contains("a"))
      a = color["a"].get<unsigned char>();
    sprite.setColor(r, g, b, a);
  }

  // Layer
  if (json.contains("layer")) {
    sprite.layer = json["layer"].get<int>();
  }

  // Visibility
  if (json.contains("visible")) {
    sprite.visible = json["visible"].get<bool>();
  }

  // Flip
  if (json.contains("flipX")) {
    sprite.flipX = json["flipX"].get<bool>();
  }
  if (json.contains("flipY")) {
    sprite.flipY = json["flipY"].get<bool>();
  }

  // Animation
  if (json.contains("animated")) {
    sprite.animated = json["animated"].get<bool>();
  }
  if (json.contains("verticalAnimation")) {
    sprite.verticalAnimation = json["verticalAnimation"].get<bool>();
  }
  if (json.contains("animationSpeed")) {
    sprite.animationSpeed = json["animationSpeed"].get<float>();
  }

  registry.emplace<components::Sprite>(entity, sprite);
}

void GameFactory::createPlayerComponent(Entity entity,
                                        const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  components::Player player;
  if (json.contains("speed")) {
    player.speed = json["speed"].get<float>();
  }
  if (json.contains("health")) {
    player.health = json["health"].get<int>();
  }
  if (json.contains("maxHealth")) {
    player.maxHealth = json["maxHealth"].get<int>();
  } else if (json.contains("health")) {
    player.maxHealth = player.health;
  }

  registry.emplace<components::Player>(entity, player);
}

void GameFactory::createEnemyComponent(Entity entity,
                                       const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  components::Enemy enemy;
  if (json.contains("speed")) {
    enemy.speed = json["speed"].get<float>();
  }
  if (json.contains("health")) {
    enemy.health = json["health"].get<int>();
  }
  if (json.contains("damage")) {
    enemy.damage = json["damage"].get<int>();
  }
  if (json.contains("shootInterval")) {
    enemy.shootInterval = json["shootInterval"].get<float>();
  }
  if (json.contains("score")) {
    enemy.score = json["score"].get<int>();
  }

  registry.emplace<components::Enemy>(entity, enemy);
}

void GameFactory::createBackgroundComponent(Entity entity,
                                            const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  components::Background background;
  if (json.contains("scrollSpeed")) {
    background.scrollSpeed = json["scrollSpeed"].get<float>();
  }
  if (json.contains("isRepeating")) {
    background.isRepeating = json["isRepeating"].get<bool>();
  }
  if (json.contains("resetPositionX")) {
    background.resetPositionX = json["resetPositionX"].get<float>();
  }
  if (json.contains("startPositionX")) {
    background.startPositionX = json["startPositionX"].get<float>();
  }

  registry.emplace<components::Background>(entity, background);

  // Check if this is a starfield background and create stars
  if (json.contains("type") && json["type"].get<std::string>() == "starfield") {
    int starCount =
        json.contains("starCount") ? json["starCount"].get<int>() : 200;
    float starSpeed = background.scrollSpeed;

    // Create star field
    createStarField(registry, 1920.0f, 1080.0f, starCount, starSpeed);
  }
}

void GameFactory::createTextComponent(Entity entity,
                                      const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  components::Text text;
  if (json.contains("content")) {
    text.content = json["content"].get<std::string>();
  }
  if (json.contains("fontId")) {
    text.fontId = json["fontId"].get<std::string>();
  }
  if (json.contains("fontSize")) {
    text.fontSize = json["fontSize"].get<int>();
  }
  if (json.contains("centered")) {
    text.centered = json["centered"].get<bool>();
  }
  if (json.contains("layer")) {
    text.layer = json["layer"].get<int>();
  }
  if (json.contains("color")) {
    const auto &color = json["color"];
    if (color.contains("r"))
      text.color.r = color["r"].get<unsigned char>();
    if (color.contains("g"))
      text.color.g = color["g"].get<unsigned char>();
    if (color.contains("b"))
      text.color.b = color["b"].get<unsigned char>();
    if (color.contains("a"))
      text.color.a = color["a"].get<unsigned char>();
  }

  registry.emplace<components::Text>(entity, text);
}

void GameFactory::createBulletComponent(Entity entity,
                                        const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  int damage = 10;
  float lifetime = 5.0f;
  float speed = 500.0f;
  uint32_t ownerId = 0;
  bool isPlayerBullet = true;

  if (json.contains("damage")) {
    damage = json["damage"].get<int>();
  }
  if (json.contains("lifetime")) {
    lifetime = json["lifetime"].get<float>();
  }
  if (json.contains("speed")) {
    speed = json["speed"].get<float>();
  }
  if (json.contains("ownerId")) {
    ownerId = json["ownerId"].get<uint32_t>();
  }
  if (json.contains("isPlayerBullet")) {
    isPlayerBullet = json["isPlayerBullet"].get<bool>();
  }

  registry.emplace<components::Bullet>(entity, damage, lifetime, ownerId, speed,
                                       isPlayerBullet);
}

void GameFactory::createCollisionComponent(Entity entity,
                                           const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  float width = 10.0f;
  float height = 10.0f;
  int layer = 1;

  if (json.contains("width")) {
    width = json["width"].get<float>();
  }
  if (json.contains("height")) {
    height = json["height"].get<float>();
  }
  if (json.contains("layer")) {
    layer = json["layer"].get<int>();
  }

  registry.emplace<components::Collision>(entity, width, height, layer);
}

void GameFactory::createPaddleComponent(Entity entity,
                                        const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  float speed = 500.0f;
  uint32_t playerId = 0;

  if (json.contains("speed")) {
    speed = json["speed"].get<float>();
  }
  if (json.contains("playerId")) {
    playerId = json["playerId"].get<uint32_t>();
  }

  auto &paddle = registry.emplace<components::Paddle>(entity);
  paddle.speed = speed;
  paddle.playerId = playerId;
  paddle.score = 0;
}

void GameFactory::createBallComponent(Entity entity,
                                      const nlohmann::json &json) {
  auto &registry = _world.getRegistry();

  float speed = 500.0f;

  if (json.contains("speed")) {
    speed = json["speed"].get<float>();
  }

  auto &ball = registry.emplace<components::Ball>(entity);
  ball.speed = speed;
  ball.active = true;
}

void GameFactory::createStarField(entt::registry &registry, float screenWidth,
                                  float screenHeight, int starCount,
                                  float scrollSpeed) {
  // Create stars distributed across the screen
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_real_distribution<float> posX(-50.0f, screenWidth + 50.0f);
  std::uniform_real_distribution<float> posY(-10.0f, screenHeight + 10.0f);
  std::uniform_int_distribution<int> size(1, 4);
  std::uniform_real_distribution<float> alpha(0.4f, 1.0f);

  for (int i = 0; i < starCount; ++i) {
    auto star = registry.create();

    float x = posX(gen);
    float y = posY(gen);
    int starSize = size(gen);
    float starAlpha = alpha(gen);

    // Add position component
    registry.emplace<components::Position>(star, x, y);

    // Add sprite component for rendering
    auto &starSprite = registry.emplace<components::Sprite>(star);
    starSprite.textureId =
        "__fallback__"; // Use fallback texture for simple rectangles
    starSprite.sourceRect = {0, 0, starSize, starSize};

    // Force white color explicitly
    starSprite.color.r = 255;
    starSprite.color.g = 255;
    starSprite.color.b = 255;
    starSprite.color.a = static_cast<unsigned char>(starAlpha * 255);

    starSprite.layer = 0; // Background layer
    starSprite.visible = true;
  }
}
} // namespace engine
