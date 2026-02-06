/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Server - R-Type Gameplay Logic Implementation
*/

#include "ServerGameplay.hpp"
#include "ServerCommon.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/Collision.hpp"
#include "engine/components/Sprite.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/BossBehavior.hpp"
#include "engine/components/Player.hpp"
#include "engine/systems/PowerUpSystem.hpp"
#include <iostream>
#include <cstring>

using namespace rtype;
using namespace rtype::protocol;

PlayerConfig loadPlayerConfig(const engine::GameConfigLoader &configLoader) {
  PlayerConfig config;

  const auto &gameConfig = configLoader.getConfig();
  for (const auto &entityConfig : gameConfig.entities) {
    if (entityConfig.type == "player" &&
        entityConfig.components.contains("player")) {
      const auto &playerConfig = entityConfig.components["player"];
      if (playerConfig.contains("speed")) {
        config.speed = playerConfig["speed"].get<float>();
      }
      if (playerConfig.contains("health")) {
        config.health = playerConfig["health"].get<int>();
      }
      if (playerConfig.contains("maxHealth")) {
        config.maxHealth = playerConfig["maxHealth"].get<int>();
      } else {
        config.maxHealth = config.health;
      }
      break;
    }
  }

  return config;
}

engine::Entity createBullet(engine::World &world, engine::Entity ownerEntity,
                            const engine::components::Position &ownerPos,
                            const nlohmann::json &bulletConfig) {
  auto bulletEntity = world.createEntity();
  auto &registry = world.getRegistry();

  // Get owner ID
  uint32_t ownerId = static_cast<uint32_t>(entt::to_integral(ownerEntity));

  // Get bullet properties from config with defaults
  float bulletSpeed = bulletConfig.contains("speed")
                          ? bulletConfig["speed"].get<float>()
                          : 500.0f;
  float bulletLifetime = bulletConfig.contains("lifetime")
                             ? bulletConfig["lifetime"].get<float>()
                             : 5.0f;
  int bulletDamage =
      bulletConfig.contains("damage") ? bulletConfig["damage"].get<int>() : 10;

  // Get offset from config
  float offsetX = bulletConfig.contains("offsetX")
                      ? bulletConfig["offsetX"].get<float>()
                      : 50.0f;
  float offsetY = bulletConfig.contains("offsetY")
                      ? bulletConfig["offsetY"].get<float>()
                      : 0.0f;

  // Position: in front of the player
  float bulletX = ownerPos.x + offsetX;
  float bulletY = ownerPos.y + offsetY;

  registry.emplace<engine::components::Position>(bulletEntity, bulletX, bulletY);
  registry.emplace<engine::components::Velocity>(bulletEntity, bulletSpeed, 0.0f);
  registry.emplace<engine::components::Bullet>(
      bulletEntity, bulletDamage, bulletLifetime, ownerId, bulletSpeed, true);

  // Add collision component from config
  if (bulletConfig.contains("collision")) {
    const auto &collisionConfig = bulletConfig["collision"];
    float width = collisionConfig.contains("width")
                      ? collisionConfig["width"].get<float>()
                      : 10.0f;
    float height = collisionConfig.contains("height")
                       ? collisionConfig["height"].get<float>()
                       : 10.0f;
    int layer = collisionConfig.contains("layer")
                    ? collisionConfig["layer"].get<int>()
                    : 2;
    registry.emplace<engine::components::Collision>(bulletEntity, width, height, layer);
  } else {
    registry.emplace<engine::components::Collision>(bulletEntity, 10.0f, 10.0f, 2);
  }

  // Add sprite component from config
  engine::components::Sprite bulletSprite;
  if (bulletConfig.contains("sprite")) {
    const auto &spriteConfig = bulletConfig["sprite"];

    if (spriteConfig.contains("texture")) {
      bulletSprite.textureId = spriteConfig["texture"].get<std::string>();
    } else if (spriteConfig.contains("textureId")) {
      bulletSprite.textureId = spriteConfig["textureId"].get<std::string>();
    } else {
      bulletSprite.textureId = "bullet";
    }

    if (spriteConfig.contains("rect")) {
      const auto &rect = spriteConfig["rect"];
      int x = rect.contains("x") ? rect["x"].get<int>() : 0;
      int y = rect.contains("y") ? rect["y"].get<int>() : 0;
      int width = rect.contains("width") ? rect["width"].get<int>() : 10;
      int height = rect.contains("height") ? rect["height"].get<int>() : 10;
      bulletSprite.sourceRect = engine::components::Sprite::Rectangle(x, y, width, height);
    } else {
      bulletSprite.sourceRect = engine::components::Sprite::Rectangle(0, 0, 10, 10);
    }

    if (spriteConfig.contains("scaleX")) {
      bulletSprite.scaleX = spriteConfig["scaleX"].get<float>();
    }
    if (spriteConfig.contains("scaleY")) {
      bulletSprite.scaleY = spriteConfig["scaleY"].get<float>();
    }
    if (spriteConfig.contains("scale")) {
      float scale = spriteConfig["scale"].get<float>();
      bulletSprite.setScale(scale);
    }

    if (spriteConfig.contains("layer")) {
      bulletSprite.layer = spriteConfig["layer"].get<int>();
    }

    if (spriteConfig.contains("visible")) {
      bulletSprite.visible = spriteConfig["visible"].get<bool>();
    } else {
      bulletSprite.visible = true;
    }

    if (spriteConfig.contains("centerOrigin") &&
        spriteConfig["centerOrigin"].get<bool>()) {
      bulletSprite.setCenterOrigin();
    }
  } else {
    bulletSprite.textureId = "bullet";
    bulletSprite.sourceRect = engine::components::Sprite::Rectangle(0, 0, 10, 10);
    bulletSprite.scaleX = 1.0f;
    bulletSprite.scaleY = 1.0f;
    bulletSprite.visible = true;
  }
  registry.emplace<engine::components::Sprite>(bulletEntity, bulletSprite);

  return bulletEntity;
}

void handleEntityDestructions(engine::CollisionSystem &collisionSystem,
                              engine::World &world, UdpServer &server,
                              const ClientManager &client_mgr,
                              uint32_t &sequence, bool &bossKilled,
                              CountPoint &scoreSystem) {
  auto entitiesToDestroy = collisionSystem.getAndClearEntitiesToDestroy();

  if (entitiesToDestroy.empty()) {
    return;
  }

  auto &registry = world.getRegistry();

  for (auto entity : entitiesToDestroy) {
    if (!registry.valid(entity)) {
      continue;
    }

    uint32_t networkId = 0;

    if (registry.any_of<engine::components::Bullet>(entity)) {
      networkId = 10000 + static_cast<uint32_t>(entt::to_integral(entity));
      std::cout << "[EntityDestruction] Destroying bullet: entityId=" << networkId << std::endl;
    } else if (registry.any_of<engine::components::Enemy>(entity)) {
      networkId = 20000 + static_cast<uint32_t>(entt::to_integral(entity));

      bool isBoss = registry.any_of<engine::components::BossBehavior>(entity);
      if (isBoss) {
        std::cout << "[EntityDestruction] BOSS KILLED! entityId=" << networkId << std::endl;
        bossKilled = true;
      } else {
        std::cout << "[EntityDestruction] Destroying enemy: entityId=" << networkId << std::endl;
      }

      auto *enemyComp = registry.try_get<engine::components::Enemy>(entity);
      if (enemyComp) {
        scoreSystem.addScore(enemyComp->score);
        std::cout << "[Score] Added " << enemyComp->score
                  << " points. Total: " << scoreSystem.getScore() << std::endl;

        Packet score_packet(MessageType::SCORE_UPDATE, sequence++);
        ScoreUpdateMessage scoreMsg;
        scoreMsg.score = scoreSystem.getScore();
        score_packet.setPayload(scoreMsg);
        broadcastPacket(server, score_packet, client_mgr, 0); // R-Type mode only
      }
    } else if (registry.any_of<engine::components::Player>(entity)) {
      std::cout << "[EntityDestruction] Player destroyed via collision!" << std::endl;

      auto clients = client_mgr.getAllClients();
      for (const auto &client : clients) {
        if (client.entity_id == entity) {
          std::cout << "[EntityDestruction] Notifying client " << client.id
                    << " of their death" << std::endl;
          networkId = client.id;
          break;
        }
      }
    }

    if (networkId > 0) {
      Packet destroy_packet(MessageType::DESTROY_ENTITY, sequence++);
      DestroyEntityMessage destroy;
      destroy.entity_id = networkId;
      destroy_packet.setPayload(destroy);
      broadcastPacket(server, destroy_packet, client_mgr);
      std::cout << "[Protocol] Broadcasted DESTROY_ENTITY for entity " << networkId << std::endl;
    }

    world.destroyEntity(entity);
  }
}

