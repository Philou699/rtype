/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Server - R-Type Gameplay Logic Header
*/

#pragma once

#include "ClientManager.hpp"
#include "Protocol.hpp"
#include "UdpServer.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/GameFactory.hpp"
#include "engine/World.hpp"
#include "engine/systems/CollisionSystem.hpp"
#include "count_point.hpp"
#include <map>
#include <vector>

using namespace rtype;
using namespace rtype::protocol;

// Structure pour la configuration du joueur
struct PlayerConfig {
  float speed = 200.0f;
  int health = 100;
  int maxHealth = 100;
};

// Fonctions utilitaires
PlayerConfig loadPlayerConfig(const engine::GameConfigLoader &configLoader);
engine::Entity createBullet(engine::World &world, engine::Entity ownerEntity,
                            const engine::components::Position &ownerPos,
                            const nlohmann::json &bulletConfig);

// Fonctions de gestion des entités
void handleEntityDestructions(engine::CollisionSystem &collisionSystem,
                              engine::World &world, UdpServer &server,
                              const ClientManager &client_mgr,
                              uint32_t &sequence, bool &bossKilled,
                              CountPoint &scoreSystem);

// Structure pour gérer l'état du gameplay R-Type
struct GameplayState {
  int currentLevel = -1;
  float levelStartTime = 0.0f;
  float totalGameTime = 0.0f;
  std::vector<std::pair<float, engine::GameConfig::EnemySpawnConfig>> pendingSpawns;

  // Power-up management
  float powerUpSpawnTimer = 0.0f;
  float nextPowerUpSpawnTime = 0.0f;

  // Level state
  int lastLevel = -1;
  bool levelStarted = false;
  bool bossKilled = false;
  bool inLevelTransition = false;
  float levelTransitionStartTime = 0.0f;

  constexpr static float POWER_UP_SPAWN_INTERVAL_MIN = 10.0f;
  constexpr static float POWER_UP_SPAWN_INTERVAL_MAX = 15.0f;
  constexpr static float LEVEL_TRANSITION_DURATION = 3.0f;
};

// Fonctions de gameplay (à extraire progressivement de main.cpp)
// Forward declaration
namespace engine {
  namespace systems {
    class PowerUpSystem;
  }
}

void updateGameplayLogic(float deltaTime, GameplayState &state,
                        engine::World &world, ClientManager &client_mgr,
                        UdpServer &server, uint32_t &packet_sequence,
                        const engine::GameConfigLoader &configLoader,
                        engine::GameFactory &gameFactory,
                        const std::map<std::string, engine::GameConfig::EntityConfig> &enemyTemplates,
                        engine::systems::PowerUpSystem *powerUpSystemPtr);

void spawnEnemy(const engine::GameConfig::EntityConfig &enemyTemplate,
                float x, float y, engine::World &world,
                engine::GameFactory &gameFactory, UdpServer &server,
                ClientManager &client_mgr, uint32_t &packet_sequence);

void spawnPowerUp(int powerUpType, float x, float y, engine::World &world,
                  UdpServer &server, ClientManager &client_mgr,
                  uint32_t &packet_sequence,
                  const engine::GameConfigLoader &configLoader);

void resetGameState(GameplayState &state, engine::World &world,
                    ClientManager &client_mgr, UdpServer &server,
                    uint32_t &packet_sequence,
                    const engine::GameConfigLoader &configLoader);

