/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Server - Entity Synchronization Implementation
*/

#include "ClientManager.hpp"
#include "Protocol.hpp"
#include "UdpServer.hpp"
#include "engine/World.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/Player.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include <iostream>
#include <unordered_set>
#include <mutex>
#include <chrono>
#include <deque>
#include <map>

using namespace rtype;
using namespace rtype::protocol;

#include "ServerCommon.hpp"
#include <cstring>

void synchronizeEntities(UdpServer &server, const ClientManager &client_mgr,
                         engine::World &world, uint32_t &sequence) {
  auto &registry = world.getRegistry();

  // Synchronize players
  auto clients = client_mgr.getAllClients();
  for (const auto &client : clients) {
    if (!world.isValid(client.entity_id)) {
      continue;
    }

    auto *pos =
        registry.try_get<engine::components::Position>(client.entity_id);
    auto *vel =
        registry.try_get<engine::components::Velocity>(client.entity_id);

    if (pos && vel) {
      // Store position snapshot for lag compensation
      {
        std::lock_guard<std::mutex> lock(positionHistoryMutex);
        auto &history = playerPositionHistory[client.id];
        auto now = std::chrono::steady_clock::now();

        history.push_back({pos->x, pos->y, vel->vx, vel->vy, now});

        while (!history.empty() &&
               (now - history.front().timestamp) > MAX_HISTORY_DURATION) {
          history.pop_front();
        }
      }

      Packet update_packet(MessageType::UPDATE_ENTITY, sequence++);
      UpdateEntityMessage update;
      update.entity_id = client.id;
      update.pos_x = pos->x;
      update.pos_y = pos->y;
      update.vel_x = vel->vx;
      update.vel_y = vel->vy;
      update.state = 1;
      update_packet.setPayload(update);

      broadcastPacket(server, update_packet, client_mgr, client.game_mode);

      auto *player =
          registry.try_get<engine::components::Player>(client.entity_id);
      if (player) {
        static std::map<uint32_t, int> lastSentHealth;
        auto it = lastSentHealth.find(client.id);
        if (it == lastSentHealth.end() || it->second != player->health) {
          Packet health_packet(MessageType::HEALTH_UPDATE, sequence++);
          HealthUpdateMessage health;
          health.client_id = client.id;
          health.current_health = player->health;
          health.max_health = player->maxHealth;
          health_packet.setPayload(health);

          broadcastPacket(server, health_packet, client_mgr, client.game_mode);
          lastSentHealth[client.id] = player->health;
        }
      }
    }
  }

  // Synchronize bullets
  constexpr uint32_t BULLET_ID_OFFSET = 10000;
  static std::unordered_set<entt::entity> spawnedBullets;

  auto bulletView =
      registry.view<engine::components::Bullet, engine::components::Position,
                    engine::components::Velocity>();
  for (auto bulletEntity : bulletView) {
    auto *pos = registry.try_get<engine::components::Position>(bulletEntity);
    auto *vel = registry.try_get<engine::components::Velocity>(bulletEntity);

    if (!pos || !vel) {
      continue;
    }

    uint32_t bulletId = BULLET_ID_OFFSET +
                        static_cast<uint32_t>(entt::to_integral(bulletEntity));

    if (spawnedBullets.find(bulletEntity) == spawnedBullets.end()) {
      Packet spawn_packet(MessageType::SPAWN_ENTITY, sequence++);
      SpawnEntityMessage spawn;
      spawn.entity_id = bulletId;
      spawn.entity_type = 4;
      spawn.pos_x = pos->x;
      spawn.pos_y = pos->y;
      std::memset(spawn.enemy_id, 0, sizeof(spawn.enemy_id));
      spawn_packet.setPayload(spawn);

      broadcastPacket(server, spawn_packet, client_mgr, 0);
      spawnedBullets.insert(bulletEntity);
    }

    Packet update_packet(MessageType::UPDATE_ENTITY, sequence++);
    UpdateEntityMessage update;
    update.entity_id = bulletId;
    update.pos_x = pos->x;
    update.pos_y = pos->y;
    update.vel_x = vel->vx;
    update.vel_y = vel->vy;
    update.state = 1;
    update_packet.setPayload(update);

    broadcastPacket(server, update_packet, client_mgr, 0);
  }

  auto it = spawnedBullets.begin();
  while (it != spawnedBullets.end()) {
    if (!registry.valid(*it)) {
      it = spawnedBullets.erase(it);
    } else {
      ++it;
    }
  }

  // Synchronize enemies
  constexpr uint32_t ENEMY_ID_OFFSET = 20000;
  auto enemyView =
      registry.view<engine::components::Enemy, engine::components::Position,
                    engine::components::Velocity>();
  for (auto enemyEntity : enemyView) {
    auto *pos = registry.try_get<engine::components::Position>(enemyEntity);
    auto *vel = registry.try_get<engine::components::Velocity>(enemyEntity);

    if (!pos || !vel) {
      continue;
    }

    Packet update_packet(MessageType::UPDATE_ENTITY, sequence++);
    UpdateEntityMessage update;
    update.entity_id =
        ENEMY_ID_OFFSET + static_cast<uint32_t>(entt::to_integral(enemyEntity));
    update.pos_x = pos->x;
    update.pos_y = pos->y;
    update.vel_x = vel->vx;
    update.vel_y = vel->vy;
    update.state = 1;
    update_packet.setPayload(update);

    broadcastPacket(server, update_packet, client_mgr, 0);
  }
}

engine::components::Position getPlayerPositionAtTime(uint32_t client_id,
                                                     float lagMs) {
  std::lock_guard<std::mutex> lock(positionHistoryMutex);

  auto it = playerPositionHistory.find(client_id);
  if (it == playerPositionHistory.end() || it->second.empty()) {
    return {0.0f, 0.0f}; // Invalid position
  }

  auto now = std::chrono::steady_clock::now();
  auto targetTime = now - std::chrono::milliseconds(static_cast<int>(lagMs));

  // Find closest snapshot
  const auto &history = it->second;
  for (auto it_snap = history.rbegin(); it_snap != history.rend(); ++it_snap) {
    if (it_snap->timestamp <= targetTime) {
      return {it_snap->x, it_snap->y};
    }
  }

  return {history.front().x, history.front().y};
}

