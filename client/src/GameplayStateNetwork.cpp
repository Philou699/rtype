/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay State - Network Entity Handling Implementation
*/

#include "client/GameplayState.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/Collision.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/Explosion.hpp"
#include "engine/components/Player.hpp"
#include "engine/components/PlayerColor.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/PowerUp.hpp"
#include "engine/components/PowerUpEffect.hpp"
#include "engine/components/Sprite.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/GameConfigLoader.hpp"
#include <cmath>
#include <iostream>
#include <algorithm>

namespace client {

void GameplayState::handleEntityUpdate(uint32_t entityId, float x, float y,
                                       float vx, float vy, uint8_t state) {
  if (!_networkManager.isConnected()) {
    return;
  }

  auto &registry = _world.getRegistry();
  constexpr uint32_t BULLET_ID_OFFSET = 10000;
  constexpr uint32_t ENEMY_ID_OFFSET = 20000;
  constexpr uint32_t POWER_UP_ID_OFFSET = 30000;

  // Check if this is a power-up (ID >= 30000)
  if (entityId >= POWER_UP_ID_OFFSET) {
    // This is a power-up - update directly
    auto it = _networkEntities.find(entityId);
    if (it != _networkEntities.end() && _world.isValid(it->second)) {
      auto *pos =
          registry.template try_get<engine::components::Position>(it->second);
      auto *vel =
          registry.template try_get<engine::components::Velocity>(it->second);
      if (pos && vel) {
        // Direct update for power-ups
        pos->x = x;
        pos->y = y;
        vel->vx = vx;
        vel->vy = vy;

        // Remove any interpolation data for this power-up
        _interpolationData.erase(entityId);
      }
    }
    return;
  }

  // Check if this is an enemy (ID >= 20000)
  if (entityId >= ENEMY_ID_OFFSET) {
    // This is an enemy - update directly (no interpolation for fast-moving
    // enemies) Interpolation causes issues with enemies that move quickly
    auto it = _networkEntities.find(entityId);
    if (it != _networkEntities.end() && _world.isValid(it->second)) {
      auto *pos =
          registry.template try_get<engine::components::Position>(it->second);
      auto *vel =
          registry.template try_get<engine::components::Velocity>(it->second);
      if (pos && vel) {
        // Direct update for enemies (more responsive)
        pos->x = x;
        pos->y = y;
        vel->vx = vx;
        vel->vy = vy;

        // Remove any interpolation data for this enemy
        _interpolationData.erase(entityId);
      }
    }
    return;
  }

  // Check if this is a bullet (ID >= 10000)
  if (entityId >= BULLET_ID_OFFSET) {
    // This is a bullet - update directly (no interpolation for fast-moving
    // bullets) Bullets move too fast for interpolation to work well
    auto it = _networkEntities.find(entityId);
    if (it != _networkEntities.end() && _world.isValid(it->second)) {
      auto *pos =
          registry.template try_get<engine::components::Position>(it->second);
      auto *vel =
          registry.template try_get<engine::components::Velocity>(it->second);
      if (pos && vel) {
        // Direct update for bullets (more responsive)
        pos->x = x;
        pos->y = y;
        vel->vx = vx;
        vel->vy = vy;

        // Remove any interpolation data for this bullet
        _interpolationData.erase(entityId);
      }
    }
    return;
  }

  // This is a player entity
  uint32_t myClientId = _networkManager.getClientId();
  bool isLocalPlayer = (entityId == myClientId);

  // Find existing entity in network map
  auto it = _networkEntities.find(entityId);
  if (it != _networkEntities.end() && _world.isValid(it->second)) {
    // Update existing entity
    auto *pos =
        registry.template try_get<engine::components::Position>(it->second);
    auto *vel =
        registry.template try_get<engine::components::Velocity>(it->second);
    if (pos && vel) {
      if (isLocalPlayer) {
        // For local player: reconcile with server state instead of directly
        // overwriting
        reconcileWithServer(entityId, x, y, vx, vy);
      } else {
        // For other players: use interpolation for smooth movement
        auto &interpData = _interpolationData[entityId];

        // If the difference is large, snap immediately to avoid visible lag
        float dx = std::abs(x - pos->x);
        float dy = std::abs(y - pos->y);
        if (dx > 50.0f || dy > 50.0f) {
          // Large movement - snap immediately
          pos->x = x;
          pos->y = y;
          vel->vx = vx;
          vel->vy = vy;
          interpData.prevX = x;
          interpData.prevY = y;
          interpData.nextX = x;
          interpData.nextY = y;
          interpData.nextVx = vx;
          interpData.nextVy = vy;
          interpData.timestamp = 0.0f;
          interpData.interpolationTime = 0.0f;
        } else {
          // Normal movement - use interpolation
          interpData.prevX = pos->x;
          interpData.prevY = pos->y;
          interpData.prevVx = vel->vx;
          interpData.prevVy = vel->vy;

          // Store new target position
          interpData.nextX = x;
          interpData.nextY = y;
          interpData.nextVx = vx;
          interpData.nextVy = vy;
          interpData.timestamp = 0.0f; // Reset interpolation timer
          interpData.interpolationTime = 0.0f;
        }
      }
    }
  } else {
    // Entity doesn't exist yet, spawn it (handles both local and other players)
    std::cout << "[GameplayState] Spawning entity: " << entityId << std::endl;
    handleEntitySpawn(entityId, (entityId < 1000 ? 0 : 1), x,
                      y); // Simplified type detection

    // If this is the local player, store reference
    if (isLocalPlayer) {
      auto it2 = _networkEntities.find(entityId);
      if (it2 != _networkEntities.end()) {
        _localPlayerEntity = it2->second;
        _hasLocalPlayer = true;
        std::cout << "[GameplayState] Local player entity stored: " << entityId
                  << std::endl;
      }
    }
  }
}

void GameplayState::handleEntitySpawn(uint32_t entityId, uint8_t entityType,
                                      float x, float y,
                                      const std::string &enemyId) {
  if (!_networkManager.isConnected()) {
    return;
  }

  // If we're in transition and an enemy spawns, it means the new level has
  // started
  if (_inLevelTransition && entityType == 1) { // Enemy spawn
    _inLevelTransition = false;
    std::cout << "[GameplayState] Level transition ended, new level started "
                 "(enemy spawned: "
              << enemyId << ")" << std::endl;
  }

  auto &registry = _world.getRegistry();

  // Handle players (entity_type == 0)
  if (entityType == 0) {
    // Check if player already exists
    auto it = _networkEntities.find(entityId);
    if (it != _networkEntities.end() && _world.isValid(it->second)) {
      // Player already exists, just update position
      auto *pos =
          registry.template try_get<engine::components::Position>(it->second);
      if (pos) {
        pos->x = x;
        pos->y = y;
      }
      return;
    }

    // Create new player entity
    auto playerEntity = _world.createEntity();
    _networkEntities[entityId] = playerEntity;

    // Add components based on template or defaults
    registry.template emplace<engine::components::Position>(playerEntity, x, y);
    registry.template emplace<engine::components::Velocity>(playerEntity, 0.0f,
                                                            0.0f);
    registry.template emplace<engine::components::Player>(playerEntity);

    // Sprite
    engine::components::Sprite playerSprite;
    if (_playerConfigLoaded && _playerConfig.components.contains("sprite")) {
      const auto &spriteConfig = _playerConfig.components["sprite"];
      if (spriteConfig.contains("texture")) {
        playerSprite.textureId = spriteConfig["texture"].get<std::string>();
      } else {
        playerSprite.textureId = "player";
      }

      if (spriteConfig.contains("rect")) {
        const auto &rect = spriteConfig["rect"];
        int rx = rect.contains("x") ? rect["x"].get<int>() : 0;
        int ry = rect.contains("y") ? rect["y"].get<int>() : 0;
        int rw = rect.contains("width") ? rect["width"].get<int>() : 33;
        int rh = rect.contains("height") ? rect["height"].get<int>() : 17;

        // Apply color-based vertical offset
        uint8_t colorIndex = 0;
        auto colorIt = _playerColors.find(entityId);
        if (colorIt != _playerColors.end()) {
          colorIndex = colorIt->second;
        }

        ry = ry + (colorIndex * rh);
        playerSprite.sourceRect =
            engine::components::Sprite::Rectangle(rx, ry, rw, rh);

        registry.template emplace<engine::components::PlayerColor>(playerEntity,
                                                                   colorIndex);
      }

      if (spriteConfig.contains("scaleX"))
        playerSprite.scaleX = spriteConfig["scaleX"];
      if (spriteConfig.contains("scaleY"))
        playerSprite.scaleY = spriteConfig["scaleY"];
      if (spriteConfig.contains("animated"))
        playerSprite.animated = spriteConfig["animated"];
      playerSprite.visible = true;
    } else {
      // Fallback
      playerSprite.textureId = "player";
      uint8_t colorIndex = 0;
      auto colorIt = _playerColors.find(entityId);
      if (colorIt != _playerColors.end()) {
        colorIndex = colorIt->second;
      }
      int ry = colorIndex * 17;
      playerSprite.sourceRect =
          engine::components::Sprite::Rectangle(0, ry, 33, 17);
      playerSprite.scaleX = 3.0f;
      playerSprite.scaleY = 3.0f;
      playerSprite.visible = true;
      playerSprite.animated = true;
      registry.template emplace<engine::components::PlayerColor>(playerEntity,
                                                                 colorIndex);
    }

    registry.template emplace<engine::components::Sprite>(playerEntity,
                                                          playerSprite);

    // Check if this is the local player and store reference
    uint32_t myClientId = _networkManager.getClientId();
    if (entityId == myClientId) {
      _localPlayerEntity = playerEntity;
      _hasLocalPlayer = true;
    }

    return;
  }

  // Handle enemies (entity_type == 1)
  if (entityType == 1) {
    auto it = _networkEntities.find(entityId);
    if (it != _networkEntities.end() && _world.isValid(it->second)) {
      auto *pos =
          registry.template try_get<engine::components::Position>(it->second);
      if (pos) {
        pos->x = x;
        pos->y = y;
      }
      return;
    }

    // Create enemy entity using template
    auto enemyEntity = _world.createEntity();
    _networkEntities[entityId] = enemyEntity;

    registry.template emplace<engine::components::Position>(enemyEntity, x, y);
    registry.template emplace<engine::components::Velocity>(enemyEntity, -100.0f, 0.0f);

    // Find enemy template by ID
    engine::components::Enemy enemyComp;
    if (!enemyId.empty()) {
      auto templateIt = _enemyConfigTemplates.find(enemyId);
      if (templateIt != _enemyConfigTemplates.end()) {
        const auto &templateConfig = templateIt->second;
        enemyComp.templateId = enemyId;

        // Load enemy properties from template
        if (templateConfig.components.contains("enemy")) {
          const auto &enemyConfig = templateConfig.components["enemy"];
          if (enemyConfig.contains("speed"))
            enemyComp.speed = enemyConfig["speed"].get<float>();
          if (enemyConfig.contains("health"))
            enemyComp.health = enemyConfig["health"].get<int>();
          if (enemyConfig.contains("damage"))
            enemyComp.damage = enemyConfig["damage"].get<int>();
          if (enemyConfig.contains("shootInterval"))
            enemyComp.shootInterval = enemyConfig["shootInterval"].get<float>();
          if (enemyConfig.contains("score"))
            enemyComp.score = enemyConfig["score"].get<int>();
        }

        // Load velocity from template if available
        if (templateConfig.components.contains("velocity")) {
          const auto &velConfig = templateConfig.components["velocity"];
          auto *vel = registry.template try_get<engine::components::Velocity>(enemyEntity);
          if (vel) {
            if (velConfig.contains("vx"))
              vel->vx = velConfig["vx"].get<float>();
            if (velConfig.contains("vy"))
              vel->vy = velConfig["vy"].get<float>();
          }
        }

        // Load collision from template if available
        if (templateConfig.components.contains("collision")) {
          const auto &collisionConfig = templateConfig.components["collision"];
          float width = collisionConfig.contains("width") ? collisionConfig["width"].get<float>() : 50.0f;
          float height = collisionConfig.contains("height") ? collisionConfig["height"].get<float>() : 54.0f;
          int layer = collisionConfig.contains("layer") ? collisionConfig["layer"].get<int>() : 1;
          registry.template emplace<engine::components::Collision>(enemyEntity, width, height, layer);
        }
      }
    }
    registry.template emplace<engine::components::Enemy>(enemyEntity, enemyComp);

    // Create sprite from template
    engine::components::Sprite enemySprite;
    if (!enemyId.empty()) {
      auto templateIt = _enemyConfigTemplates.find(enemyId);
      if (templateIt != _enemyConfigTemplates.end() &&
          templateIt->second.components.contains("sprite")) {
        const auto &spriteConfig = templateIt->second.components["sprite"];

        // Texture
        if (spriteConfig.contains("texture")) {
          enemySprite.textureId = spriteConfig["texture"].get<std::string>();
        } else if (spriteConfig.contains("textureId")) {
          enemySprite.textureId = spriteConfig["textureId"].get<std::string>();
        } else {
          enemySprite.textureId = "enemy_1"; // Fallback
        }

        // Source rectangle
        if (spriteConfig.contains("rect")) {
          const auto &rect = spriteConfig["rect"];
          int rx = rect.contains("x") ? (rect["x"].is_number_integer() ? rect["x"].get<int>() : static_cast<int>(std::round(rect["x"].get<float>()))) : 0;
          int ry = rect.contains("y") ? (rect["y"].is_number_integer() ? rect["y"].get<int>() : static_cast<int>(std::round(rect["y"].get<float>()))) : 0;
          int rw = rect.contains("width") ? (rect["width"].is_number_integer() ? rect["width"].get<int>() : static_cast<int>(std::round(rect["width"].get<float>()))) : 33;
          int rh = rect.contains("height") ? (rect["height"].is_number_integer() ? rect["height"].get<int>() : static_cast<int>(std::round(rect["height"].get<float>()))) : 36;
          enemySprite.sourceRect = engine::components::Sprite::Rectangle(rx, ry, rw, rh);
        } else {
          enemySprite.sourceRect = engine::components::Sprite::Rectangle(0, 0, 33, 36);
        }

        // Scale
        if (spriteConfig.contains("scaleX"))
          enemySprite.scaleX = spriteConfig["scaleX"].get<float>();
        if (spriteConfig.contains("scaleY"))
          enemySprite.scaleY = spriteConfig["scaleY"].get<float>();
        if (spriteConfig.contains("scale")) {
          float scale = spriteConfig["scale"].get<float>();
          enemySprite.setScale(scale);
        }

        // Layer
        if (spriteConfig.contains("layer"))
          enemySprite.layer = spriteConfig["layer"].get<int>();

        // Visibility
        if (spriteConfig.contains("visible"))
          enemySprite.visible = spriteConfig["visible"].get<bool>();
        else
          enemySprite.visible = true;

        // Animation
        if (spriteConfig.contains("animated"))
          enemySprite.animated = spriteConfig["animated"].get<bool>();

        // Center origin
        if (spriteConfig.contains("centerOrigin") && spriteConfig["centerOrigin"].get<bool>())
          enemySprite.setCenterOrigin();
      } else {
        // Fallback if template not found
        enemySprite.textureId = "enemy_1";
        enemySprite.sourceRect = engine::components::Sprite::Rectangle(0, 0, 33, 36);
        enemySprite.scaleX = 1.5f;
        enemySprite.scaleY = 1.5f;
        enemySprite.visible = true;
      }
    } else {
      // Fallback if no enemyId provided
      enemySprite.textureId = "enemy_1";
      enemySprite.sourceRect = engine::components::Sprite::Rectangle(0, 0, 33, 36);
      enemySprite.scaleX = 1.5f;
      enemySprite.scaleY = 1.5f;
      enemySprite.visible = true;
    }
    registry.template emplace<engine::components::Sprite>(enemyEntity, enemySprite);

    return;
  }

  // Handle bullets (entity types 2 = normal, 3 = charged, 4 = enemy bullet)
  if (entityType == 2 || entityType == 3 || entityType == 4) {
    auto it = _networkEntities.find(entityId);
    if (it != _networkEntities.end() && _world.isValid(it->second)) {
      auto *pos =
          registry.template try_get<engine::components::Position>(it->second);
      if (pos) {
        pos->x = x;
        pos->y = y;
      }
      return;
    }

    auto bulletEntity = _world.createEntity();
    _networkEntities[entityId] = bulletEntity;

    // Select bullet config based on type
    const nlohmann::json *bulletConfigPtr = nullptr;
    if (entityType == 2) {
      bulletConfigPtr = &_bulletConfig; // Normal bullet
    } else if (entityType == 3) {
      bulletConfigPtr = &_chargedBulletConfig; // Charged bullet
    } else if (entityType == 4) {
      bulletConfigPtr = &_enemyBulletConfig; // Enemy bullet
    }

    // Load bullet properties from config
    float bulletSpeed = 1000.0f;
    float bulletLifetime = 2.0f;
    int bulletDamage = 10;
    float collisionWidth = 20.0f;
    float collisionHeight = 40.0f;
    int collisionLayer = 2;

    if (bulletConfigPtr && bulletConfigPtr->is_object()) {
      if (bulletConfigPtr->contains("speed"))
        bulletSpeed = bulletConfigPtr->at("speed").get<float>();
      if (bulletConfigPtr->contains("lifetime"))
        bulletLifetime = bulletConfigPtr->at("lifetime").get<float>();
      if (bulletConfigPtr->contains("damage"))
        bulletDamage = bulletConfigPtr->at("damage").get<int>();
      if (bulletConfigPtr->contains("collision")) {
        const auto &collisionConfig = bulletConfigPtr->at("collision");
        if (collisionConfig.contains("width"))
          collisionWidth = collisionConfig["width"].get<float>();
        if (collisionConfig.contains("height"))
          collisionHeight = collisionConfig["height"].get<float>();
        if (collisionConfig.contains("layer"))
          collisionLayer = collisionConfig["layer"].get<int>();
      }
    }

    registry.template emplace<engine::components::Position>(bulletEntity, x, y);
    registry.template emplace<engine::components::Velocity>(bulletEntity, bulletSpeed, 0.0f);
    registry.template emplace<engine::components::Bullet>(bulletEntity, bulletDamage, bulletLifetime, 0, bulletSpeed, true);
    registry.template emplace<engine::components::Collision>(bulletEntity, collisionWidth, collisionHeight, collisionLayer);

    // Create sprite from config
    engine::components::Sprite bulletSprite;
    if (bulletConfigPtr && bulletConfigPtr->is_object() && bulletConfigPtr->contains("sprite")) {
      const auto &spriteConfig = bulletConfigPtr->at("sprite");

      // Texture
      if (spriteConfig.contains("texture")) {
        bulletSprite.textureId = spriteConfig["texture"].get<std::string>();
      } else if (spriteConfig.contains("textureId")) {
        bulletSprite.textureId = spriteConfig["textureId"].get<std::string>();
      } else {
        bulletSprite.textureId = "r-typesheet1"; // Fallback
      }

      // Source rectangle
      if (spriteConfig.contains("rect")) {
        const auto &rect = spriteConfig["rect"];
        int rx = rect.contains("x") ? (rect["x"].is_number_integer() ? rect["x"].get<int>() : static_cast<int>(std::round(rect["x"].get<float>()))) : 0;
        int ry = rect.contains("y") ? (rect["y"].is_number_integer() ? rect["y"].get<int>() : static_cast<int>(std::round(rect["y"].get<float>()))) : 0;
        int rw = rect.contains("width") ? (rect["width"].is_number_integer() ? rect["width"].get<int>() : static_cast<int>(std::round(rect["width"].get<float>()))) : 18;
        int rh = rect.contains("height") ? (rect["height"].is_number_integer() ? rect["height"].get<int>() : static_cast<int>(std::round(rect["height"].get<float>()))) : 20;
        bulletSprite.sourceRect = engine::components::Sprite::Rectangle(rx, ry, rw, rh);
      } else {
        bulletSprite.sourceRect = engine::components::Sprite::Rectangle(0, 0, 18, 20);
      }

      // Scale
      if (spriteConfig.contains("scaleX"))
        bulletSprite.scaleX = spriteConfig["scaleX"].get<float>();
      if (spriteConfig.contains("scaleY"))
        bulletSprite.scaleY = spriteConfig["scaleY"].get<float>();
      if (spriteConfig.contains("scale")) {
        float scale = spriteConfig["scale"].get<float>();
        bulletSprite.setScale(scale);
      }

      // Layer
      if (spriteConfig.contains("layer"))
        bulletSprite.layer = spriteConfig["layer"].get<int>();
      else
        bulletSprite.layer = 2;

      // Visibility
      if (spriteConfig.contains("visible"))
        bulletSprite.visible = spriteConfig["visible"].get<bool>();
      else
        bulletSprite.visible = true;

      // Animation
      if (spriteConfig.contains("animated"))
        bulletSprite.animated = spriteConfig["animated"].get<bool>();

      // Center origin
      if (spriteConfig.contains("centerOrigin") && spriteConfig["centerOrigin"].get<bool>())
        bulletSprite.setCenterOrigin();
    } else {
      // Fallback if no config
      bulletSprite.textureId = "r-typesheet1";
      bulletSprite.sourceRect = engine::components::Sprite::Rectangle(230, 100, 18, 20);
      bulletSprite.scaleX = 2.0f;
      bulletSprite.scaleY = 2.0f;
      bulletSprite.layer = 2;
      bulletSprite.visible = true;
    }

    // Check if local player has FIRE_RATE power-up active and apply red color to normal bullets
    // Only apply to normal bullets (type 2), not charged bullets (type 3) or enemy bullets (type 4)
    if (entityType == 2 && _hasLocalPlayer && _world.isValid(_localPlayerEntity)) {
      auto *powerUpEffect = registry.template try_get<engine::components::PowerUpEffect>(_localPlayerEntity);
      if (powerUpEffect && powerUpEffect->type == engine::components::PowerUpEffect::Type::FIRE_RATE) {
        // Apply red color to bullets when fire rate power-up is active
        bulletSprite.setColor(255, 0, 0, 255); // Red color
      }
    }

    registry.template emplace<engine::components::Sprite>(bulletEntity, bulletSprite);

    return;
  }

  // Handle power-ups (entity_type == 5)
  if (entityType == 5) {
    auto it = _networkEntities.find(entityId);
    if (it != _networkEntities.end() && _world.isValid(it->second)) {
      auto *pos =
          registry.template try_get<engine::components::Position>(it->second);
      if (pos) {
        pos->x = x;
        pos->y = y;
      }
      return;
    }

    // Create power-up entity
    auto powerUpEntity = _world.createEntity();
    _networkEntities[entityId] = powerUpEntity;

    registry.template emplace<engine::components::Position>(powerUpEntity, x, y);

    // Parse power-up type from enemyId (sent by server: "health", "speed", or "fireRate")
    engine::components::PowerUp::Type powerUpType = engine::components::PowerUp::Type::HEALTH;
    float powerUpValue = 30.0f;
    float powerUpLifetime = 15.0f;
    float powerUpSpeed = -200.0f;
    float collisionWidth = 90.0f;
    float collisionHeight = 65.0f;
    int collisionLayer = 0;

    // Load power-up config from JSON
    engine::GameConfigLoader configLoader;
    nlohmann::json powerUpConfig;
    if (configLoader.loadFromFile("game_configs/rtype.json")) {
      const auto &config = configLoader.getConfig();
      if (config.powerUps.is_object() && !enemyId.empty()) {
        if (config.powerUps.contains(enemyId)) {
          powerUpConfig = config.powerUps[enemyId];

          // Parse type
          if (enemyId == "health") {
            powerUpType = engine::components::PowerUp::Type::HEALTH;
          } else if (enemyId == "speed") {
            powerUpType = engine::components::PowerUp::Type::SPEED;
          } else if (enemyId == "fireRate") {
            powerUpType = engine::components::PowerUp::Type::FIRE_RATE;
          }

          // Load properties
          if (powerUpConfig.contains("value"))
            powerUpValue = powerUpConfig["value"].get<float>();
          if (powerUpConfig.contains("lifetime"))
            powerUpLifetime = powerUpConfig["lifetime"].get<float>();
          if (powerUpConfig.contains("speed"))
            powerUpSpeed = powerUpConfig["speed"].get<float>();
          if (powerUpConfig.contains("collision")) {
            const auto &collisionConfig = powerUpConfig["collision"];
            if (collisionConfig.contains("width"))
              collisionWidth = collisionConfig["width"].get<float>();
            if (collisionConfig.contains("height"))
              collisionHeight = collisionConfig["height"].get<float>();
            if (collisionConfig.contains("layer"))
              collisionLayer = collisionConfig["layer"].get<int>();
          }
        }
      }
    }

    registry.template emplace<engine::components::Velocity>(powerUpEntity, powerUpSpeed, 0.0f);
    registry.template emplace<engine::components::PowerUp>(powerUpEntity, powerUpType, powerUpValue, powerUpLifetime, 0.0f);
    registry.template emplace<engine::components::Collision>(powerUpEntity, collisionWidth, collisionHeight, collisionLayer);

    // Create sprite from config
    engine::components::Sprite powerUpSprite;
    if (powerUpConfig.is_object() && powerUpConfig.contains("sprite")) {
      const auto &spriteConfig = powerUpConfig["sprite"];

      // Texture
      if (spriteConfig.contains("texture")) {
        powerUpSprite.textureId = spriteConfig["texture"].get<std::string>();
      } else if (spriteConfig.contains("textureId")) {
        powerUpSprite.textureId = spriteConfig["textureId"].get<std::string>();
      } else {
        powerUpSprite.textureId = "boost"; // Fallback
      }

      // Source rectangle
      if (spriteConfig.contains("rect")) {
        const auto &rect = spriteConfig["rect"];
        int rx = rect.contains("x") ? (rect["x"].is_number_integer() ? rect["x"].get<int>() : static_cast<int>(std::round(rect["x"].get<float>()))) : 0;
        int ry = rect.contains("y") ? (rect["y"].is_number_integer() ? rect["y"].get<int>() : static_cast<int>(std::round(rect["y"].get<float>()))) : 0;
        int rw = rect.contains("width") ? (rect["width"].is_number_integer() ? rect["width"].get<int>() : static_cast<int>(std::round(rect["width"].get<float>()))) : 190;
        int rh = rect.contains("height") ? (rect["height"].is_number_integer() ? rect["height"].get<int>() : static_cast<int>(std::round(rect["height"].get<float>()))) : 140;
        powerUpSprite.sourceRect = engine::components::Sprite::Rectangle(rx, ry, rw, rh);
      } else {
        powerUpSprite.sourceRect = engine::components::Sprite::Rectangle(0, 0, 190, 140);
      }

      // Scale
      if (spriteConfig.contains("scaleX"))
        powerUpSprite.scaleX = spriteConfig["scaleX"].get<float>();
      if (spriteConfig.contains("scaleY"))
        powerUpSprite.scaleY = spriteConfig["scaleY"].get<float>();
      if (spriteConfig.contains("scale")) {
        float scale = spriteConfig["scale"].get<float>();
        powerUpSprite.setScale(scale);
      }

      // Layer
      if (spriteConfig.contains("layer"))
        powerUpSprite.layer = spriteConfig["layer"].get<int>();
      else
        powerUpSprite.layer = 1;

      // Visibility
      if (spriteConfig.contains("visible"))
        powerUpSprite.visible = spriteConfig["visible"].get<bool>();
      else
        powerUpSprite.visible = true;

      // Animation
      if (spriteConfig.contains("animated"))
        powerUpSprite.animated = spriteConfig["animated"].get<bool>();
      else
        powerUpSprite.animated = true; // Power-ups are usually animated

      // Center origin
      if (spriteConfig.contains("centerOrigin") && spriteConfig["centerOrigin"].get<bool>())
        powerUpSprite.setCenterOrigin();
    } else {
      // Fallback if no config
      powerUpSprite.textureId = "boost";
      powerUpSprite.sourceRect = engine::components::Sprite::Rectangle(0, 0, 190, 140);
      powerUpSprite.scaleX = 0.6f;
      powerUpSprite.scaleY = 0.6f;
      powerUpSprite.layer = 1;
      powerUpSprite.visible = true;
      powerUpSprite.animated = true;
    }
    registry.template emplace<engine::components::Sprite>(powerUpEntity, powerUpSprite);

    std::cout << "[GameplayState] Spawned power-up: type=" << enemyId << " at (" << x << ", " << y << ")" << std::endl;
    return;
  }
}

void GameplayState::handleEntityDestroy(uint32_t entityId) {
  auto &registry = _world.getRegistry();

  auto it = _networkEntities.find(entityId);
  if (it == _networkEntities.end()) {
    return;
  }

  entt::entity localEntity = it->second;

  if (!registry.valid(localEntity)) {
    _networkEntities.erase(it);
    return;
  }

  auto *pos = registry.try_get<engine::components::Position>(localEntity);
  auto *powerUp = registry.try_get<engine::components::PowerUp>(localEntity);

  constexpr uint32_t ENEMY_ID_OFFSET = 20000;
  constexpr uint32_t BULLET_ID_OFFSET = 10000;
  constexpr uint32_t POWER_UP_ID_OFFSET = 30000;

  if (entityId >= POWER_UP_ID_OFFSET && powerUp) {
    if (_hasLocalPlayer && _world.isValid(_localPlayerEntity)) {
      createPowerUpEffect(powerUp->type);
    }
  } else if (entityId >= ENEMY_ID_OFFSET && pos) {
    createExplosion(pos->x, pos->y, 2.2f);
  } else if (entityId >= BULLET_ID_OFFSET && entityId < ENEMY_ID_OFFSET &&
             pos) {
    createBulletHitEffect(pos->x, pos->y);
  }

  if (_hasLocalPlayer && localEntity == _localPlayerEntity) {
    _isGameOver = true;
    createGameOverButton();
  }

  registry.destroy(localEntity);
  _networkEntities.erase(it);
}

void GameplayState::handleHealthUpdate(uint32_t clientId, int currentHealth,
                                       int maxHealth) {
  if (clientId == _networkManager.getClientId()) {
    _currentHealth = currentHealth;
    _maxHealth = maxHealth;
  }
}

void GameplayState::handleLevelTransition(int nextLevelNumber,
                                          const std::string &levelName,
                                          float duration) {
  _inLevelTransition = true;
  _nextLevelNumber = nextLevelNumber;
  _nextLevelName = levelName;
  _levelTransitionDuration = duration;
  _levelTransitionStartTime = 0.0f;
}

} // namespace client

