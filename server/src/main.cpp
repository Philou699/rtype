#include "ClientManager.hpp"
#include "GameLoop.hpp"
#include "LobbyManager.hpp"
#include "MessageQueue.hpp"
#include "Protocol.hpp"
#include "ServerCommon.hpp"
#include "ServerGameplay.hpp"
#include "UdpServer.hpp"
#include "count_point.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/GameFactory.hpp"
#include "engine/World.hpp"
#include "engine/components/AdvancedEnemyBehavior.hpp"
#include "engine/components/Ball.hpp"
#include "engine/components/BossBehavior.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/ChasingEnemyBehavior.hpp"
#include "engine/components/Collision.hpp"
#include "engine/components/Gameplay.hpp"
#include "engine/components/Paddle.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Sprite.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/systems/AdvancedEnemyBehaviorSystem.hpp"
#include "engine/systems/BulletSystem.hpp"
#include "engine/systems/ChasingEnemyBehaviorSystem.hpp"
#include "engine/systems/CollisionSystem.hpp"
#include "engine/systems/EnemyBoundarySystem.hpp"
#include "engine/systems/EnemyShootingSystem.hpp"
#include "engine/systems/MovementSystem.hpp"
#include "engine/systems/PowerUpSystem.hpp"
#include "engine/systems/WeaponSystem.hpp"
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <functional>
#include <iostream>
#include <map>
#include <thread>
#include <unordered_set>

using namespace rtype;
using namespace rtype::protocol;



int main() {
  std::srand(std::time(nullptr));
  try {
    // Setup signal handlers
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    std::cout << "========================================" << std::endl;
    std::cout << "  R-Type Server - Phases 1, 2 & 3" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;

    // Configuration
    constexpr unsigned short PORT = 4242;
    constexpr int TICK_RATE = 60;
    constexpr int TIMEOUT_SECONDS = 60;
    constexpr const char *CONFIG_FILE = "game_configs/rtype.json";

    // Load game configuration
    engine::GameConfigLoader configLoader;
    if (!configLoader.loadFromFile(CONFIG_FILE)) {
      std::cerr << "[Main] Failed to load game config from " << CONFIG_FILE
                << std::endl;
      std::cerr << "[Main] Using default bullet configuration" << std::endl;
    }
    const auto &config = configLoader.getConfig();
    nlohmann::json bulletConfig =
        config.bullet.is_object() ? config.bullet : nlohmann::json::object();

    // Score system
    CountPoint scoreSystem;

    // Create components
    MessageQueue message_queue;
    UdpServer server(PORT);
    GameLoop game_loop(TICK_RATE);
    ClientManager client_mgr(TIMEOUT_SECONDS);
    LobbyManager lobby_mgr;
    engine::World world;
    uint32_t packet_sequence = 0;

    // Register game systems (order matters!)
    // AdvancedEnemyBehaviorSystem and ChasingEnemyBehaviorSystem must run
    // BEFORE MovementSystem to update velocity
    world.registerSystem(
        std::make_unique<engine::AdvancedEnemyBehaviorSystem>());
    world.registerSystem(
        std::make_unique<engine::ChasingEnemyBehaviorSystem>());
    world.registerSystem(std::make_unique<engine::MovementSystem>());
    world.registerSystem(std::make_unique<engine::BulletSystem>());
    world.registerSystem(std::make_unique<engine::EnemyBoundarySystem>());

    // Create collision system (we need a reference for handling entity
    // destructions)
    auto collisionSystem = std::make_unique<engine::CollisionSystem>();
    engine::CollisionSystem *collisionSystemPtr = collisionSystem.get();
    world.registerSystem(std::move(collisionSystem));

    // Create weapon system (we need a reference for handleInput)
    // Store the pointer before moving to ensure it remains valid
    auto weaponSystem = std::make_unique<engine::WeaponSystem>();
    engine::WeaponSystem *weaponSystemPtr = weaponSystem.get();
    world.registerSystem(std::move(weaponSystem));
    // Note: weaponSystemPtr remains valid because World stores unique_ptr
    // and the object lifetime is managed by World

    // Create enemy shooting system and configure it
    auto enemyShootingSystem = std::make_unique<engine::EnemyShootingSystem>();
    enemyShootingSystem->setBulletConfig(bulletConfig);
    world.registerSystem(std::move(enemyShootingSystem));

    // Create power-up system and keep pointer
    auto powerUpSystem = std::make_unique<engine::PowerUpSystem>();
    engine::PowerUpSystem *powerUpSystemPtr = powerUpSystem.get();
    world.registerSystem(std::move(powerUpSystem));

    // Setup power-up collection callback
    powerUpSystemPtr->onPowerUpCollected =
        [&](entt::entity playerEntity, engine::components::PowerUp::Type type,
            float value) {
          auto &registry = world.getRegistry();
          auto *player =
              registry.try_get<engine::components::Player>(playerEntity);

          if (!player)
            return;

          // Find client ID for this player entity
          uint32_t clientId = 0;
          auto clients = client_mgr.getAllClients();
          for (const auto &client : clients) {
            if (client.entity_id == playerEntity) {
              clientId = client.id;
              break;
            }
          }

          // Apply power-up effect
          switch (type) {
          case engine::components::PowerUp::Type::HEALTH:
            // Restore health
            player->health = std::min(player->health + static_cast<int>(value),
                                      player->maxHealth);
            std::cout << "[PowerUp] Client " << clientId
                      << " collected HEALTH power-up. Health: "
                      << player->health << "/" << player->maxHealth
                      << std::endl;

            // Send health update to all clients
            {
              Packet health_packet(MessageType::HEALTH_UPDATE,
                                   packet_sequence++);
              HealthUpdateMessage health;
              health.client_id = clientId;
              health.current_health = player->health;
              health.max_health = player->maxHealth;
              health_packet.setPayload(health);
              broadcastPacket(server, health_packet, client_mgr);
            }
            break;

          case engine::components::PowerUp::Type::SPEED:
            // Increase speed temporarily for 5 seconds
            if (player->speedBoostTimer <= 0.0f) {
              // First boost, store base speed
              player->baseSpeed = player->speed;
            }
            player->speed = player->baseSpeed + value;
            player->speedBoostTimer = 5.0f; // 5 seconds
            std::cout << "[PowerUp] Client " << clientId
                      << " collected SPEED power-up. Speed: " << player->speed
                      << " for 5 seconds (base: " << player->baseSpeed << ")"
                      << std::endl;
            break;

          case engine::components::PowerUp::Type::FIRE_RATE:
            // Reduce fire rate multiplier temporarily for 5 seconds (lower =
            // faster shooting)
            if (player->fireRateBoostTimer <= 0.0f) {
              // First boost, store base fire rate
              player->baseFireRateMultiplier = player->fireRateMultiplier;
            }
            player->fireRateMultiplier = player->baseFireRateMultiplier * value;
            player->fireRateBoostTimer = 5.0f; // 5 seconds
            std::cout << "[PowerUp] Client " << clientId
                      << " collected FIRE_RATE power-up. FireRateMultiplier: "
                      << player->fireRateMultiplier << " for 5 seconds (base: "
                      << player->baseFireRateMultiplier << ")" << std::endl;
            break;
          }
        };

    // Create GameFactory
    engine::GameFactory gameFactory(world);

    // Create map of enemy templates by ID for quick lookup
    std::map<std::string, engine::GameConfig::EntityConfig> enemyTemplates;
    for (const auto &entityConfig : config.entities) {
      if (entityConfig.type == "enemy") {
        enemyTemplates[entityConfig.id] = entityConfig;
      }
    }

    if (enemyTemplates.empty()) {
      std::cerr << "[Main] Warning: No enemy configuration found in JSON"
                << std::endl;
    } else {
      std::cout << "[Main] Found " << enemyTemplates.size()
                << " enemy template(s) in JSON" << std::endl;
    }

    // Level management
    int currentLevel = -1;
    float levelStartTime = 0.0f;
    float totalGameTime = 0.0f;
    std::vector<std::pair<float, engine::GameConfig::EnemySpawnConfig>>
        pendingSpawns;

    // Power-up management
    float powerUpSpawnTimer = 0.0f;
    const float POWER_UP_SPAWN_INTERVAL_MIN = 10.0f; // Min time between spawns
    const float POWER_UP_SPAWN_INTERVAL_MAX = 15.0f; // Max time between spawns
    float nextPowerUpSpawnTime =
        POWER_UP_SPAWN_INTERVAL_MIN +
        static_cast<float>(std::rand() %
                           static_cast<int>(POWER_UP_SPAWN_INTERVAL_MAX -
                                            POWER_UP_SPAWN_INTERVAL_MIN));

    if (!config.levels.empty()) {
      currentLevel = 0;
      std::cout << "[Main] Found " << config.levels.size()
                << " level(s) in config" << std::endl;
      std::cout << "[Main] Level " << config.levels[0].levelNumber
                << " will start: " << config.levels[0].name << std::endl;
      std::cout << "[Main] Level has " << config.levels[0].enemies.size()
                << " enemies to spawn" << std::endl;

      // Debug: Print all enemy spawn configs
      for (size_t i = 0; i < config.levels[0].enemies.size(); ++i) {
        const auto &enemy = config.levels[0].enemies[i];
        std::cout << "[Main]   Enemy " << (i + 1)
                  << ": enemyId=" << enemy.enemyId
                  << ", delay=" << enemy.spawnDelay << ", pos=("
                  << enemy.positionX << ", " << enemy.positionY << ")"
                  << std::endl;
      }
    } else {
      std::cerr << "[Main] ERROR: No levels configured in JSON!" << std::endl;
      std::cerr << "[Main] Make sure the JSON file contains a 'levels' array"
                << std::endl;
    }

    // Configure server
    server.setMessageQueue(&message_queue);
    server.start();

    // Start network thread
    std::thread net_thread(networkThread, std::ref(server));
    std::cout << "[Main] Server listening on port " << PORT << std::endl;
    std::cout << "[Main] Game loop running at " << TICK_RATE << " ticks/sec"
              << std::endl;
    std::cout << "[Main] Client timeout: " << TIMEOUT_SECONDS << " seconds"
              << std::endl;
    std::cout << "[Main] Press Ctrl+C to stop" << std::endl;
    std::cout << std::endl;

    // Helper function to spawn an enemy
    auto spawnEnemy = [&](const engine::GameConfig::EntityConfig &enemyTemplate,
                          float x, float y) {
      auto &registry = world.getRegistry();
      auto enemyEntity = gameFactory.createEntity(enemyTemplate);

      // Override position if needed
      auto *pos = registry.try_get<engine::components::Position>(enemyEntity);
      if (pos) {
        pos->x = x;
        pos->y = y;
      } else {
        registry.emplace<engine::components::Position>(enemyEntity, x, y);
      }

      // Add AdvancedEnemyBehavior component for advanced enemies
      if (enemyTemplate.id == "enemy_advanced_1") {
        auto *vel = registry.try_get<engine::components::Velocity>(enemyEntity);
        float baseSpeed =
            vel ? std::sqrt(vel->vx * vel->vx + vel->vy * vel->vy) : 150.0f;
        if (baseSpeed == 0.0f)
          baseSpeed = 150.0f; // Default speed if velocity is zero

        registry.emplace<engine::components::AdvancedEnemyBehavior>(
            enemyEntity, baseSpeed, 2.0f, 60.0f);
        std::cout << "[Server] Added AdvancedEnemyBehavior to enemy_advanced_1 "
                     "with baseSpeed="
                  << baseSpeed << std::endl;
      }

      // Add ChasingEnemyBehavior component for chasing enemies
      if (enemyTemplate.id == "enemy_chasing_1") {
        float chaseSpeed = 250.0f;   // Default
        float detectionRange = 0.0f; // Default (unlimited)

        // Load from config if available
        if (enemyTemplate.components.contains("chasingEnemyBehavior")) {
          const auto &chasingConfig =
              enemyTemplate.components["chasingEnemyBehavior"];
          if (chasingConfig.contains("chaseSpeed")) {
            chaseSpeed = chasingConfig["chaseSpeed"].get<float>();
          }
          if (chasingConfig.contains("detectionRange")) {
            detectionRange = chasingConfig["detectionRange"].get<float>();
          }
        }

        registry.emplace<engine::components::ChasingEnemyBehavior>(
            enemyEntity, chaseSpeed, detectionRange);
        std::cout << "[Server] Added ChasingEnemyBehavior to enemy_chasing_1 "
                     "with chaseSpeed="
                  << chaseSpeed << ", detectionRange=" << detectionRange
                  << std::endl;
      }

      // Add BossBehavior component for boss enemies
      if (enemyTemplate.id == "boss_1") {
        // Check if boss configuration exists in JSON
        engine::components::BossBehavior bossBehavior;

        // Try to load boss configuration from entity config
        if (enemyTemplate.components.contains("bossBehavior")) {
          const auto &bossConfig = enemyTemplate.components["bossBehavior"];

          // Load attack pattern
          if (bossConfig.contains("attackPattern")) {
            std::string patternStr =
                bossConfig["attackPattern"].get<std::string>();
            if (patternStr == "spread") {
              bossBehavior.attackPattern =
                  engine::components::BossAttackPattern::SPREAD;
            } else if (patternStr == "triple") {
              bossBehavior.attackPattern =
                  engine::components::BossAttackPattern::TRIPLE;
            } else if (patternStr == "spiral") {
              bossBehavior.attackPattern =
                  engine::components::BossAttackPattern::SPIRAL;
            } else if (patternStr == "wave") {
              bossBehavior.attackPattern =
                  engine::components::BossAttackPattern::WAVE;
            } else if (patternStr == "rapid_fire") {
              bossBehavior.attackPattern =
                  engine::components::BossAttackPattern::RAPID_FIRE;
            }
          }

          // Load spread shot config
          if (bossConfig.contains("spreadBulletCount")) {
            bossBehavior.spreadBulletCount =
                bossConfig["spreadBulletCount"].get<int>();
          }
          if (bossConfig.contains("spreadAngle")) {
            bossBehavior.spreadAngle = bossConfig["spreadAngle"].get<float>();
          }

          // Load triple shot config
          if (bossConfig.contains("tripleSpacing")) {
            bossBehavior.tripleSpacing =
                bossConfig["tripleSpacing"].get<float>();
          }

          // Load spiral shot config
          if (bossConfig.contains("spiralAngleIncrement")) {
            bossBehavior.spiralAngleIncrement =
                bossConfig["spiralAngleIncrement"].get<float>();
          }

          // Load wave shot config
          if (bossConfig.contains("waveAmplitude")) {
            bossBehavior.waveAmplitude =
                bossConfig["waveAmplitude"].get<float>();
          }
          if (bossConfig.contains("waveFrequency")) {
            bossBehavior.waveFrequency =
                bossConfig["waveFrequency"].get<float>();
          }

          // Load rapid fire config
          if (bossConfig.contains("rapidFireCount")) {
            bossBehavior.rapidFireCount =
                bossConfig["rapidFireCount"].get<int>();
          }
          if (bossConfig.contains("rapidFireDelay")) {
            bossBehavior.rapidFireDelay =
                bossConfig["rapidFireDelay"].get<float>();
          }
        } else {
          // Default to spread shot if no config provided
          bossBehavior.attackPattern =
              engine::components::BossAttackPattern::SPREAD;
        }

        registry.emplace<engine::components::BossBehavior>(enemyEntity,
                                                           bossBehavior);
        std::cout << "[Server] Added BossBehavior to boss_1 with pattern="
                  << static_cast<int>(bossBehavior.attackPattern) << std::endl;
      }

      // Broadcast Spawn
      Packet spawn_packet(MessageType::SPAWN_ENTITY, packet_sequence++);
      SpawnEntityMessage spawn;
      spawn.entity_id =
          20000 + static_cast<uint32_t>(entt::to_integral(enemyEntity));
      spawn.entity_type = 1; // 1 = Enemy
      spawn.pos_x = x;
      spawn.pos_y = y;
      // Copy enemy template ID to message
      std::strncpy(spawn.enemy_id, enemyTemplate.id.c_str(),
                   sizeof(spawn.enemy_id) - 1);
      spawn.enemy_id[sizeof(spawn.enemy_id) - 1] = '\0';
      spawn_packet.setPayload(spawn);

      auto clients = client_mgr.getAllClients();
      std::cout << "[Server] [LEVEL SYSTEM] Broadcasting spawn to "
                << clients.size() << " client(s): entityId=" << spawn.entity_id
                << ", pos=(" << spawn.pos_x << ", " << spawn.pos_y << ")"
                << std::endl;
      broadcastPacket(server, spawn_packet, client_mgr);

      std::cout << "[Server] [LEVEL SYSTEM] Spawned enemy " << spawn.entity_id
                << " (" << enemyTemplate.id << ") at (" << x << ", " << y
                << ") via level system" << std::endl;
    };

    // Helper function to spawn a power-up
    auto spawnPowerUp = [&](int powerUpType, float x, float y) {
      auto &registry = world.getRegistry();

      // Create power-up entity
      auto powerUpEntity = world.createEntity();

      // Get power-up config from JSON
      std::string powerUpKey;
      switch (powerUpType) {
      case 0:
        powerUpKey = "powerUps.health";
        break;
      case 1:
        powerUpKey = "powerUps.speed";
        break;
      case 2:
        powerUpKey = "powerUps.fireRate";
        break;
      default:
        powerUpKey = "powerUps.health";
        break;
      }

      // Load config
      float value = 0.0f;
      float lifetime = 15.0f;
      float speed = -200.0f;

      std::string typeKey =
          (powerUpType == 0 ? "health"
                            : (powerUpType == 1 ? "speed" : "fireRate"));

      if (!config.powerUps.is_null() && config.powerUps.contains(typeKey)) {
        const auto &powerUpConfig = config.powerUps[typeKey];
        if (powerUpConfig.contains("value"))
          value = powerUpConfig["value"].get<float>();
        if (powerUpConfig.contains("lifetime"))
          lifetime = powerUpConfig["lifetime"].get<float>();
        if (powerUpConfig.contains("speed"))
          speed = powerUpConfig["speed"].get<float>();
      }

      // Add components
      registry.emplace<engine::components::Position>(powerUpEntity, x, y);
      registry.emplace<engine::components::Velocity>(powerUpEntity, speed,
                                                     0.0f);
      registry.emplace<engine::components::PowerUp>(
          powerUpEntity,
          static_cast<engine::components::PowerUp::Type>(powerUpType), value,
          lifetime, 0.0f);
      registry.emplace<engine::components::Collision>(powerUpEntity, 50.0f,
                                                      50.0f, 0);

      // Send spawn message to clients
      Packet spawn_packet(MessageType::SPAWN_ENTITY, packet_sequence++);
      SpawnEntityMessage spawn;
      spawn.entity_id =
          30000 + static_cast<uint32_t>(entt::to_integral(powerUpEntity));
      spawn.entity_type = 5; // Power-up entity type
      spawn.pos_x = x;
      spawn.pos_y = y;

      // Store power-up type in enemy_id field for client to identify which
      // power-up
      std::string powerUpName =
          (powerUpType == 0 ? "health"
                            : (powerUpType == 1 ? "speed" : "fireRate"));
      std::strncpy(spawn.enemy_id, powerUpName.c_str(),
                   sizeof(spawn.enemy_id) - 1);
      spawn.enemy_id[sizeof(spawn.enemy_id) - 1] = '\0';

      spawn_packet.setPayload(spawn);
      broadcastPacket(server, spawn_packet, client_mgr);

      std::cout << "[Server] Spawned power-up type " << powerUpType << " at ("
                << x << ", " << y << ")" << std::endl;
    };

    // Level state variables
    int lastLevel = -1;
    bool levelStarted = false;
    bool bossKilled = false;        // Track if boss was killed in current level
    bool inLevelTransition = false; // Track if we're in a level transition
    float levelTransitionStartTime = 0.0f; // When transition started
    constexpr float LEVEL_TRANSITION_DURATION =
        3.0f; // Duration of transition in seconds

    // Callback to reset game state when START_GAME is triggered
    auto onStartGame = [&]() {
      std::cout << "[Main] Game starting! Resetting level state..."
                << std::endl;
      currentLevel = 0;
      levelStarted = false;
      bossKilled = false;
      levelStartTime = totalGameTime;
      pendingSpawns.clear();

      auto &registry = world.getRegistry();

      // Clear all remaining enemies before restart
      std::vector<entt::entity> enemiesToDestroy;
      auto enemyView = registry.view<engine::components::Enemy>();
      for (auto entity : enemyView) {
        enemiesToDestroy.push_back(entity);
      }
      for (auto entity : enemiesToDestroy) {
        Packet destroy_packet(MessageType::DESTROY_ENTITY, packet_sequence++);
        DestroyEntityMessage destroy;
        destroy.entity_id =
            20000 + static_cast<uint32_t>(entt::to_integral(entity));
        destroy_packet.setPayload(destroy);
        broadcastPacket(server, destroy_packet, client_mgr);
        world.destroyEntity(entity);
      }
      std::cout << "[Main] Cleared " << enemiesToDestroy.size() << " enemies"
                << std::endl;

      // Clear ALL bullets (player bullets and enemy bullets) before restart
      std::vector<entt::entity> bulletsToDestroy;
      auto bulletView = registry.view<engine::components::Bullet>();
      for (auto entity : bulletView) {
        bulletsToDestroy.push_back(entity);
      }
      for (auto entity : bulletsToDestroy) {
        Packet destroy_packet(MessageType::DESTROY_ENTITY, packet_sequence++);
        DestroyEntityMessage destroy;
        destroy.entity_id =
            10000 + static_cast<uint32_t>(entt::to_integral(entity));
        destroy_packet.setPayload(destroy);
        broadcastPacket(server, destroy_packet, client_mgr);
        world.destroyEntity(entity);
      }
      std::cout << "[Main] Cleared " << bulletsToDestroy.size() << " bullets"
                << std::endl;

      // Reset score system for new game
      scoreSystem.resetScore();
      Packet score_packet(MessageType::SCORE_UPDATE, packet_sequence++);
      ScoreUpdateMessage scoreMsg;
      scoreMsg.score = 0;
      score_packet.setPayload(scoreMsg);
      broadcastPacket(server, score_packet, client_mgr, 0); // R-Type mode only
      std::cout << "[Main] Reset score to 0 and notified clients" << std::endl;

      // Load player config from JSON (reload to get fresh values)
      float playerSpeed = 200.0f;
      int playerHealth = 100;
      int playerMaxHealth = 100;

      const auto &config = configLoader.getConfig();
      for (const auto &entityConfig : config.entities) {
        if (entityConfig.type == "player" &&
            entityConfig.components.contains("player")) {
          const auto &playerConfig = entityConfig.components["player"];
          if (playerConfig.contains("speed")) {
            playerSpeed = playerConfig["speed"].get<float>();
          }
          if (playerConfig.contains("health")) {
            playerHealth = playerConfig["health"].get<int>();
          }
          if (playerConfig.contains("maxHealth")) {
            playerMaxHealth = playerConfig["maxHealth"].get<int>();
          } else {
            playerMaxHealth = playerHealth;
          }
          break;
        }
      }

      std::cout << "[Main] Player config: speed=" << playerSpeed
                << ", health=" << playerHealth << std::endl;

      // Respawn players
      // Load player config from JSON
      PlayerConfig playerConfig = loadPlayerConfig(configLoader);

      auto clients = client_mgr.getAllClients();
      for (const auto &client : clients) {
        if (world.isValid(client.entity_id)) {
          // Send destroy message for old player entity
          Packet destroy_packet(MessageType::DESTROY_ENTITY, packet_sequence++);
          DestroyEntityMessage destroy;
          destroy.entity_id = client.id; // Player entities use client ID
          destroy_packet.setPayload(destroy);
          broadcastPacket(server, destroy_packet, client_mgr);

          world.destroyEntity(client.entity_id);
          std::cout << "[Main] Destroyed old player entity for client "
                    << client.id << std::endl;
        }
      }

      // Respawn players with config values
      for (const auto &client : clients) {
        // Create entity with config values
        auto entity = world.createEntity();
        world.getRegistry().emplace<engine::components::Position>(
            entity, 100.0f, 100.0f);
        world.getRegistry().emplace<engine::components::Velocity>(entity, 0.0f,
                                                                  0.0f);
        world.getRegistry().emplace<engine::components::Player>(
            entity, playerConfig.speed, playerConfig.health);
        world.getRegistry().emplace<engine::components::Collision>(
            entity, 50.0f, 50.0f, 1);

        client_mgr.setEntityId(client.id, entity);

        // Broadcast spawn to all clients
        Packet spawn_packet(MessageType::SPAWN_ENTITY, packet_sequence++);
        SpawnEntityMessage spawn;
        spawn.entity_id = client.id;
        spawn.entity_type = 0;
        spawn.pos_x = 100.0f;
        spawn.pos_y = 100.0f;
        std::strncpy(spawn.enemy_id, "player", sizeof(spawn.enemy_id) - 1);
        spawn_packet.setPayload(spawn);

        broadcastPacket(server, spawn_packet, client_mgr);

        // Send health update to client
        Packet health_packet(MessageType::HEALTH_UPDATE, packet_sequence++);
        HealthUpdateMessage health;
        health.client_id = client.id;
        health.current_health = playerHealth;
        health.max_health = playerMaxHealth;
        health_packet.setPayload(health);
        broadcastPacket(server, health_packet, client_mgr);

        std::cout << "[Main] Respawned player for client " << client.id
                  << " with health " << playerHealth << "/" << playerMaxHealth
                  << std::endl;
      }
    };

    // Setup game loop
    game_loop.setUpdateCallback([&](float deltaTime) {
      // Process all messages in the queue
      while (auto msg = message_queue.tryPop()) {
        processMessage(*msg, server, client_mgr, lobby_mgr, packet_sequence, world,
                       *weaponSystemPtr, bulletConfig,
                       [&onStartGame, &world, &client_mgr, &server, &packet_sequence](uint8_t mode) {
                         if (mode == 0) {
                           onStartGame();
                         } else if (mode == 1) {
                           // Pong mode
                           initPongGame(world, client_mgr, server, packet_sequence);
                         }
                       },
                       configLoader);
      }

      world.update(deltaTime);

      // Update Pong game logic
      updatePongGame(deltaTime, world, server, client_mgr, packet_sequence);

      // Gérer les destructions d'entités détectées par le CollisionSystem
      // et envoyer les messages DESTROY_ENTITY aux clients
      handleEntityDestructions(*collisionSystemPtr, world, server, client_mgr,
                               packet_sequence, bossKilled, scoreSystem);

      // Update total game time
      totalGameTime += deltaTime;

      // Power-up spawning logic
      if (currentLevel >= 0 && !inLevelTransition &&
          client_mgr.getClientCount() > 0) {
        powerUpSpawnTimer += deltaTime;

        if (powerUpSpawnTimer >= nextPowerUpSpawnTime) {
          // Spawn a random power-up
          int powerUpType = std::rand() % 3; // 0=health, 1=speed, 2=fireRate
          float spawnX = 1920.0f;            // Right edge of screen
          float spawnY =
              100.0f + static_cast<float>(std::rand() %
                                          880); // Random Y between 100 and 980

          spawnPowerUp(powerUpType, spawnX, spawnY);

          // Reset timer and set next spawn time
          powerUpSpawnTimer = 0.0f;
          nextPowerUpSpawnTime =
              POWER_UP_SPAWN_INTERVAL_MIN +
              static_cast<float>(std::rand() %
                                 static_cast<int>(POWER_UP_SPAWN_INTERVAL_MAX -
                                                  POWER_UP_SPAWN_INTERVAL_MIN));
        }
      }

      // Power-up collection and cleanup
      {
        auto &registry = world.getRegistry();

        // Update player boost timers (speed and fire rate)
        powerUpSystemPtr->updatePlayerBoostTimers(registry, deltaTime);

        // Check for collected power-ups
        auto collectedPowerUps = powerUpSystemPtr->checkCollections(registry);
        for (auto powerUpEntity : collectedPowerUps) {
          // Send destroy message to all clients
          Packet destroy_packet(MessageType::DESTROY_ENTITY, packet_sequence++);
          DestroyEntityMessage destroy;
          destroy.entity_id =
              30000 + static_cast<uint32_t>(entt::to_integral(powerUpEntity));
          destroy_packet.setPayload(destroy);
          broadcastPacket(server, destroy_packet, client_mgr);

          // Destroy power-up entity
          world.destroyEntity(powerUpEntity);
        }

        // Remove expired power-ups
        auto expiredPowerUps = powerUpSystemPtr->removeExpired(registry);
        for (auto powerUpEntity : expiredPowerUps) {
          // Send destroy message to all clients
          Packet destroy_packet(MessageType::DESTROY_ENTITY, packet_sequence++);
          DestroyEntityMessage destroy;
          destroy.entity_id =
              30000 + static_cast<uint32_t>(entt::to_integral(powerUpEntity));
          destroy_packet.setPayload(destroy);
          broadcastPacket(server, destroy_packet, client_mgr);

          // Destroy power-up entity
          world.destroyEntity(powerUpEntity);
        }
      }

      // Debug: Log first few ticks
      static int tickCount = 0;
      if (tickCount < 5) {
        std::cout << "[GameLoop] Tick " << tickCount
                  << ": deltaTime=" << deltaTime
                  << ", totalGameTime=" << totalGameTime
                  << ", currentLevel=" << currentLevel << std::endl;
        tickCount++;
      }

      // Level and enemy spawning management
      // Only spawn enemies if at least one client is connected
      size_t connectedClients = client_mgr.getClientCount();

      // Check if we're in a level transition (must be checked BEFORE the main
      // block)
      if (inLevelTransition) {
        float currentTime = totalGameTime;
        float transitionElapsed = currentTime - levelTransitionStartTime;
        if (transitionElapsed >= LEVEL_TRANSITION_DURATION) {
          // Transition complete, start next level
          inLevelTransition = false;
          levelStarted = false; // Reset flag for next level
          if (currentLevel < static_cast<int>(config.levels.size())) {
            const auto &nextLevel = config.levels[currentLevel];
            std::cout << "[Level] Transition complete, starting Level "
                      << nextLevel.levelNumber << ": " << nextLevel.name
                      << std::endl;
            // Force re-initialization by setting lastLevel to -1
            // This will make the main block re-initialize the level properly
            lastLevel = -1;
            levelStarted = false;
            // Don't set levelStartTime here - let the main block do it
            // This ensures levelStartTime is set correctly when the level
            // actually starts
          } else {
            std::cout << "[Level] All levels completed!" << std::endl;
            currentLevel = -1; // No more levels
          }
        }
        // Skip enemy spawning during transition
      } else if (currentLevel >= 0 &&
                 currentLevel < static_cast<int>(config.levels.size()) &&
                 connectedClients > 0) {
        const auto &level = config.levels[currentLevel];
        float currentTime = totalGameTime;

        // Debug: log when we enter this block after transition
        static int lastLoggedLevel = -1;
        if (lastLoggedLevel != currentLevel) {
          std::cout << "[Level] DEBUG: Entering main spawn block for level "
                    << currentLevel << " (lastLevel=" << lastLevel
                    << ", levelStarted=" << levelStarted << ")" << std::endl;
          lastLoggedLevel = currentLevel;
        }

        // Initialize level spawns on first frame or when first client connects
        // Reset level if it changed or if we haven't started yet
        if (lastLevel != currentLevel || !levelStarted) {
          lastLevel = currentLevel;
          levelStartTime = currentTime;
          pendingSpawns.clear();

          // Prepare all spawns for this level
          std::cout << "[Level] Preparing " << level.enemies.size()
                    << " enemy spawns for level " << level.levelNumber
                    << std::endl;
          for (size_t i = 0; i < level.enemies.size(); ++i) {
            const auto &enemySpawn = level.enemies[i];
            pendingSpawns.push_back({enemySpawn.spawnDelay, enemySpawn});
            std::cout << "[Level]   Added spawn #" << (i + 1)
                      << ": enemyId=" << enemySpawn.enemyId
                      << ", delay=" << enemySpawn.spawnDelay << ", pos=("
                      << enemySpawn.positionX << ", " << enemySpawn.positionY
                      << ")" << std::endl;
            std::cout << "[Level]     Stored in pendingSpawns: delay="
                      << pendingSpawns.back().first << ", pos=("
                      << pendingSpawns.back().second.positionX << ", "
                      << pendingSpawns.back().second.positionY << ")"
                      << std::endl;
          }

          std::cout << "[Level] Level " << level.levelNumber
                    << " started: " << level.name << " (with "
                    << connectedClients << " client(s))" << std::endl;
          std::cout << "[Level] Prepared " << pendingSpawns.size()
                    << " enemy spawns" << std::endl;
          levelStarted =
              true; // Mark level as started to prevent re-initialization
        }

        // Spawn enemies based on their spawn delays
        float elapsedTime = currentTime - levelStartTime;
        auto it = pendingSpawns.begin();
        while (it != pendingSpawns.end()) {
          if (elapsedTime >= it->first) {
            const auto &spawnConfig = it->second;

            std::cout << "[Level] Attempting to spawn enemy: enemyId="
                      << spawnConfig.enemyId << ", elapsedTime=" << elapsedTime
                      << ", requiredDelay=" << it->first << std::endl;
            std::cout << "[Level]   spawnConfig.positionX="
                      << spawnConfig.positionX
                      << ", spawnConfig.positionY=" << spawnConfig.positionY
                      << std::endl;

            // Find enemy template
            auto templateIt = enemyTemplates.find(spawnConfig.enemyId);
            if (templateIt != enemyTemplates.end()) {
              // Determine position
              float spawnX = spawnConfig.positionX >= 0.0f
                                 ? spawnConfig.positionX
                                 : 1800.0f; // Default to right side

              float spawnY;
              if (spawnConfig.randomSpawn) {
                // Generate random Y position on the right side of screen
                // Screen height is 1080, spawn between 100 and 980 to avoid
                // edges
                spawnY = static_cast<float>(std::rand() % 880 +
                                            100); // Random between 100 and 980
                std::cout << "[Level] Random spawn enabled - generated spawnY="
                          << spawnY << std::endl;
              } else {
                spawnY = spawnConfig.positionY >= 0.0f
                             ? spawnConfig.positionY
                             : 540.0f; // Default to center
              }

              std::cout << "[Level]   Calculated spawnX=" << spawnX
                        << ", spawnY=" << spawnY << std::endl;
              std::cout << "[Level] Spawning enemy at (" << spawnX << ", "
                        << spawnY
                        << ") - spawnConfig.positionX=" << spawnConfig.positionX
                        << ", spawnConfig.positionY=" << spawnConfig.positionY
                        << ", randomSpawn=" << spawnConfig.randomSpawn
                        << std::endl;
              spawnEnemy(templateIt->second, spawnX, spawnY);
            } else {
              std::cerr << "[Level] ERROR: Enemy template '"
                        << spawnConfig.enemyId << "' not found in templates!"
                        << std::endl;
              std::cerr << "[Level] Available templates: ";
              for (const auto &[id, _] : enemyTemplates) {
                std::cerr << id << " ";
              }
              std::cerr << std::endl;
            }

            it = pendingSpawns.erase(it);
          } else {
            ++it;
          }
        }

        // Debug: Log pending spawns periodically
        static float lastDebugTime = 0.0f;
        if (currentTime - lastDebugTime > 1.0f) {
          std::cout << "[Level] Debug: currentTime=" << currentTime
                    << ", levelStartTime=" << levelStartTime
                    << ", elapsedTime=" << (currentTime - levelStartTime)
                    << ", pendingSpawns=" << pendingSpawns.size() << std::endl;
          lastDebugTime = currentTime;
        }

        // Check if boss was killed (triggers level transition)
        if (bossKilled && !inLevelTransition) {
          std::cout << "[Level] Boss killed! Starting level transition..."
                    << std::endl;

          // Reset boss killed flag
          bossKilled = false;

          // Clear all remaining enemies and bullets
          auto &registry = world.getRegistry();

          // Clear all enemies
          auto enemyView = registry.view<engine::components::Enemy>();
          for (auto entity : enemyView) {
            Packet destroy_packet(MessageType::DESTROY_ENTITY,
                                  packet_sequence++);
            DestroyEntityMessage destroy;
            destroy.entity_id =
                20000 + static_cast<uint32_t>(entt::to_integral(entity));
            destroy_packet.setPayload(destroy);
            broadcastPacket(server, destroy_packet, client_mgr);
            world.destroyEntity(entity);
          }

          // Clear all bullets
          auto bulletView = registry.view<engine::components::Bullet>();
          for (auto entity : bulletView) {
            Packet destroy_packet(MessageType::DESTROY_ENTITY,
                                  packet_sequence++);
            DestroyEntityMessage destroy;
            destroy.entity_id =
                10000 + static_cast<uint32_t>(entt::to_integral(entity));
            destroy_packet.setPayload(destroy);
            broadcastPacket(server, destroy_packet, client_mgr);
            world.destroyEntity(entity);
          }

          // Reset all players' health
          auto clients = client_mgr.getAllClients();
          for (const auto &client : clients) {
            if (world.isValid(client.entity_id)) {
              auto *player = registry.try_get<engine::components::Player>(
                  client.entity_id);
              if (player) {
                // Reset health to max health
                player->health = player->maxHealth;
                std::cout << "[Level] Reset health for client " << client.id
                          << ": " << player->health << "/" << player->maxHealth
                          << std::endl;

                // Send health update to all clients
                Packet health_packet(MessageType::HEALTH_UPDATE,
                                     packet_sequence++);
                HealthUpdateMessage health;
                health.client_id = client.id;
                health.current_health = player->health;
                health.max_health = player->maxHealth;
                health_packet.setPayload(health);
                broadcastPacket(server, health_packet, client_mgr);
              }

              // Reset player position to starting position
              auto *pos = registry.try_get<engine::components::Position>(
                  client.entity_id);
              if (pos) {
                pos->x = 100.0f;
                pos->y = 100.0f;
              }

              // Reset velocity
              auto *vel = registry.try_get<engine::components::Velocity>(
                  client.entity_id);
              if (vel) {
                vel->vx = 0.0f;
                vel->vy = 0.0f;
              }
            }
          }

          // Prepare next level info
          int nextLevelNum = currentLevel + 1;
          std::string nextLevelName = "Game Complete";

          if (nextLevelNum < static_cast<int>(config.levels.size())) {
            const auto &nextLevel = config.levels[nextLevelNum];
            nextLevelName = nextLevel.name;
          }

          // Send level transition message to all clients
          Packet transition_packet(MessageType::LEVEL_TRANSITION,
                                   packet_sequence++);
          LevelTransitionMessage transition;
          transition.next_level_number =
              (nextLevelNum < static_cast<int>(config.levels.size()))
                  ? nextLevelNum + 1
                  : -1; // +1 because level numbers start at 1
          std::strncpy(transition.level_name, nextLevelName.c_str(),
                       sizeof(transition.level_name) - 1);
          transition.level_name[sizeof(transition.level_name) - 1] = '\0';
          transition.transition_duration = LEVEL_TRANSITION_DURATION;
          transition_packet.setPayload(transition);
          broadcastPacket(server, transition_packet, client_mgr);

          std::cout << "[Level] Sent LEVEL_TRANSITION message: Next level = "
                    << transition.next_level_number << " ("
                    << transition.level_name << ")" << std::endl;

          // Start transition
          inLevelTransition = true;
          levelTransitionStartTime = currentTime;
          currentLevel = nextLevelNum;
        }

        // Check if level is complete (all enemies spawned and destroyed)
        // This is a fallback if boss detection doesn't work
        // Skip if we're already in transition
        if (!inLevelTransition) {
          auto &registry = world.getRegistry();
          auto enemyView = registry.view<engine::components::Enemy>();
          bool allEnemiesSpawned = pendingSpawns.empty();
          bool allEnemiesDestroyed = enemyView.empty();

          if (allEnemiesSpawned && allEnemiesDestroyed &&
              currentTime - levelStartTime >
                  1.0f) { // Wait 1 second after last spawn
            std::cout << "[Level] Level " << level.levelNumber << " completed!"
                      << std::endl;

            // Reset all players' health
            auto clients = client_mgr.getAllClients();
            for (const auto &client : clients) {
              if (world.isValid(client.entity_id)) {
                auto *player = registry.try_get<engine::components::Player>(
                    client.entity_id);
                if (player) {
                  player->health = player->maxHealth;

                  // Send health update
                  Packet health_packet(MessageType::HEALTH_UPDATE,
                                       packet_sequence++);
                  HealthUpdateMessage health;
                  health.client_id = client.id;
                  health.current_health = player->health;
                  health.max_health = player->maxHealth;
                  health_packet.setPayload(health);
                  broadcastPacket(server, health_packet, client_mgr);
                }

                // Reset position
                auto *pos = registry.try_get<engine::components::Position>(
                    client.entity_id);
                if (pos) {
                  pos->x = 100.0f;
                  pos->y = 100.0f;
                }

                // Reset velocity
                auto *vel = registry.try_get<engine::components::Velocity>(
                    client.entity_id);
                if (vel) {
                  vel->vx = 0.0f;
                  vel->vy = 0.0f;
                }
              }
            }

            // Prepare next level info
            int nextLevelNum = currentLevel + 1;
            std::string nextLevelName = "Game Complete";

            if (nextLevelNum < static_cast<int>(config.levels.size())) {
              const auto &nextLevel = config.levels[nextLevelNum];
              nextLevelName = nextLevel.name;
            }

            // Send level transition message to all clients
            Packet transition_packet(MessageType::LEVEL_TRANSITION,
                                     packet_sequence++);
            LevelTransitionMessage transition;
            transition.next_level_number =
                (nextLevelNum < static_cast<int>(config.levels.size()))
                    ? nextLevelNum + 1
                    : -1; // +1 because level numbers start at 1
            std::strncpy(transition.level_name, nextLevelName.c_str(),
                         sizeof(transition.level_name) - 1);
            transition.level_name[sizeof(transition.level_name) - 1] = '\0';
            transition.transition_duration = LEVEL_TRANSITION_DURATION;
            transition_packet.setPayload(transition);
            broadcastPacket(server, transition_packet, client_mgr);

            std::cout << "[Level] Sent LEVEL_TRANSITION message: Next level = "
                      << transition.next_level_number << " ("
                      << transition.level_name << ")" << std::endl;

            // Start transition
            inLevelTransition = true;
            levelTransitionStartTime = currentTime;
            currentLevel = nextLevelNum;
          }
        }
      } else if (currentLevel >= 0 && connectedClients == 0) {
        // Reset level when all clients disconnect
        if (levelStarted) {
          std::cout
              << "[Level] All clients disconnected, resetting level system"
              << std::endl;
          levelStartTime = 0.0f;
          pendingSpawns.clear();
          levelStarted = false;
          currentLevel = -1; // Reset to initial state
        }
      } else if (currentLevel >= 0 && connectedClients > 0) {
        // Check if all players are dead (Game Over condition)
        auto &registry = world.getRegistry();
        auto playerView = registry.view<engine::components::Player>();
        if (playerView.empty()) {
          std::cout << "[Level] All players dead! Resetting game..."
                    << std::endl;

          // Reset level system
          levelStartTime = 0.0f;
          pendingSpawns.clear();
          levelStarted = false;
          currentLevel = -1; // Reset to initial state (waiting for READY)

          // Clear all enemies
          auto enemyView = registry.view<engine::components::Enemy>();
          for (auto entity : enemyView) {
            // Send DESTROY_ENTITY for enemies
            Packet destroy_packet(MessageType::DESTROY_ENTITY,
                                  packet_sequence++);
            DestroyEntityMessage destroy;
            destroy.entity_id =
                20000 + static_cast<uint32_t>(entt::to_integral(entity));
            destroy_packet.setPayload(destroy);
            broadcastPacket(server, destroy_packet, client_mgr);

            world.destroyEntity(entity);
          }

          // Clear all bullets
          auto bulletView = registry.view<engine::components::Bullet>();
          for (auto entity : bulletView) {
            // Send DESTROY_ENTITY for bullets
            Packet destroy_packet(MessageType::DESTROY_ENTITY,
                                  packet_sequence++);
            DestroyEntityMessage destroy;
            destroy.entity_id =
                10000 + static_cast<uint32_t>(entt::to_integral(entity));
            destroy_packet.setPayload(destroy);
            broadcastPacket(server, destroy_packet, client_mgr);

            world.destroyEntity(entity);
          }

          // Reset score system when game over
          scoreSystem.resetScore();
          Packet score_packet(MessageType::SCORE_UPDATE, packet_sequence++);
          ScoreUpdateMessage scoreMsg;
          scoreMsg.score = 0;
          score_packet.setPayload(scoreMsg);
          broadcastPacket(server, score_packet, client_mgr, 0); // R-Type mode only
          std::cout << "[Level] Reset score to 0 after game over" << std::endl;

          // Reset client ready states and notify clients
          auto clients = client_mgr.getAllClients();
          for (const auto &client : clients) {
            client_mgr.setReady(client.id, false);

            // Notify client that their ready state has been reset
            Packet ready_packet(MessageType::READY, packet_sequence++);
            ReadyMessage ready_msg;
            ready_msg.client_id = client.id;
            ready_msg.ready = 0; // Not ready
            ready_packet.setPayload(ready_msg);
            broadcastPacket(server, ready_packet, client_mgr);
          }

          std::cout << "[Level] Game reset complete. Waiting for players to be "
                       "READY again."
                    << std::endl;
        }
      }

      // Check for timeouts every second (60 ticks)
      if (game_loop.getTickCount() % 60 == 0) {
        auto timed_out = client_mgr.checkTimeouts();

        // Notify other clients about disconnections
        for (const auto &client : timed_out) {
          if (world.isValid(client.entity_id)) {
            world.destroyEntity(client.entity_id);
          }

          Packet left_packet(MessageType::PLAYER_LEFT, packet_sequence++);
          PlayerLeftMessage left;
          left.client_id = client.id;
          left_packet.setPayload(left);

          broadcastPacket(server, left_packet, client_mgr);
        }
      }

      // Synchronize entities every 2 ticks (30 FPS sync rate - good balance
      // between smoothness and network traffic)
      if (game_loop.getTickCount() % 2 == 0) {
        synchronizeEntities(server, client_mgr, world, packet_sequence);
        syncPongEntities(server, client_mgr, world, packet_sequence);
      }
      // Print stats every 5 seconds (300 ticks)
      if (game_loop.getTickCount() % 300 == 0 && game_loop.getTickCount() > 0) {
        auto netStats = server.getStats();
        std::cout << "[Stats] Tick: " << game_loop.getTickCount()
                  << " | Clients: " << client_mgr.getClientCount()
                  << " | Queue: " << message_queue.size() << std::endl;
        std::cout << "[Network] Sent: " << netStats.bytesPerSecondSent
                  << " bytes/s, " << netStats.packetsPerSecondSent
                  << " pkt/s | "
                  << "Received: " << netStats.bytesPerSecondReceived
                  << " bytes/s, " << netStats.packetsPerSecondReceived
                  << " pkt/s" << std::endl;
        server.resetStats();
      }
    });

    // Start game loop
    game_loop.start();
    // Main loop
    while (running) {
      game_loop.tick();
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    // Cleanup
    std::cout << std::endl;
    std::cout << "[Main] Shutting down..." << std::endl;

    game_loop.stop();
    server.stop();

    if (net_thread.joinable()) {
      net_thread.join();
    }

    std::cout << "[Main] Server stopped cleanly" << std::endl;
    std::cout << "[Main] Total ticks: " << game_loop.getTickCount()
              << std::endl;
    std::cout << "[Main] Final client count: " << client_mgr.getClientCount()
              << std::endl;
  } catch (const std::exception &e) {
    std::cerr << "[Main] Exception: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}
