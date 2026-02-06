/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay State - Core Implementation
*/

#include "client/GameplayState.hpp"
#include "client/AudioManager.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/components/Explosion.hpp"
#include "engine/components/Gameplay.hpp"
#include <iostream>

namespace client {

GameplayState::GameplayState(Renderer &renderer, WindowManager &windowManager,
                             NetworkManager &networkManager,
                             engine::World &world)
    : _renderer(renderer), _windowManager(windowManager),
      _networkManager(networkManager), _world(world),
      _explosionSystem(std::make_unique<engine::ExplosionSystem>()) {

  _font.loadFromFile("assets/fonts/font.ttf");

  // Initialize audio and load sounds
  AudioManager &audioManager = AudioManager::getInstance();
  audioManager.initialize();
  audioManager.setSoundVolume(
      40.0f); // Volume modéré pour ne pas masquer la musique
  audioManager.loadSound("pew", "assets/sound/pew.wav");
  audioManager.loadSound("pixel_explosion", "assets/sound/pixel-explosion.mp3");
  audioManager.loadSound("destroy", "assets/sound/destroy.wav");
  audioManager.loadSound("boom", "assets/sound/boom.mp3");

  // Setup network entity update callback
  _networkManager.onEntityUpdate = [this](uint32_t entityId, float x, float y,
                                          float vx, float vy, uint8_t state) {
    this->handleEntityUpdate(entityId, x, y, vx, vy, state);
  };

  // Setup network entity spawn callback
  _networkManager.onEntitySpawn = [this](uint32_t entityId, uint8_t entityType,
                                         float x, float y,
                                         const std::string &enemyId) {
    this->handleEntitySpawn(entityId, entityType, x, y, enemyId);
  };

  // Setup network entity destroy callback
  _networkManager.onEntityDestroy = [this](uint32_t entityId) {
    this->handleEntityDestroy(entityId);
  };

  // Setup network health update callback
  _networkManager.onHealthUpdate = [this](uint32_t clientId, int currentHealth,
                                          int maxHealth) {
    this->handleHealthUpdate(clientId, currentHealth, maxHealth);
  };

  // Setup network level transition callback
  _networkManager.onLevelTransition = [this](int nextLevelNumber,
                                             const std::string &levelName,
                                             float duration) {
    this->handleLevelTransition(nextLevelNumber, levelName, duration);
  };

  // Setup score update callback
  _networkManager.onScoreUpdate = [this](uint32_t score) {
    this->_score = score;
  };

  // Load bullet config and enemy templates FIRST, before processing any spawns
  engine::GameConfigLoader configLoader;
  if (configLoader.loadFromFile("game_configs/rtype.json")) {
    // Load bullet configurations
    _bulletConfig = configLoader.getConfig().bullet;
    _chargedBulletConfig = configLoader.getConfig().chargedBullet;
    _enemyBulletConfig = configLoader.getConfig().enemyBullet;

    std::cout
        << "[GameplayState] Loaded bullet configs (normal, charged, enemy)"
        << std::endl;

    // Load all enemy config templates into a map
    for (const auto &entityConfig : configLoader.getConfig().entities) {
      if (entityConfig.type == "enemy") {
        _enemyConfigTemplates[entityConfig.id] = entityConfig;
        // Log texture info for debugging
        std::string textureId = "unknown";
        if (entityConfig.components.contains("sprite") &&
            entityConfig.components["sprite"].contains("texture")) {
          textureId =
              entityConfig.components["sprite"]["texture"].get<std::string>();
        }
        std::cout << "[GameplayState] Loaded enemy template: "
                  << entityConfig.id << " with texture: " << textureId
                  << std::endl;
      } else if (entityConfig.type == "player") {
        _playerConfig = entityConfig;
        _playerConfigLoaded = true;
        // Load player speed from config
        if (entityConfig.components.contains("player") &&
            entityConfig.components["player"].contains("speed")) {
          _playerSpeed =
              entityConfig.components["player"]["speed"].get<float>();
          std::cout << "[GameplayState] Loaded player speed: " << _playerSpeed
                    << std::endl;
        }
        std::cout << "[GameplayState] Loaded player template: "
                  << entityConfig.id << std::endl;
      }
    }
    std::cout << "[GameplayState] Loaded " << _enemyConfigTemplates.size()
              << " enemy template(s)" << std::endl;
  } else {
    std::cerr << "[GameplayState] ERROR: Failed to load game config!"
              << std::endl;
  }

  // NOW process any pending spawns AFTER templates are loaded
  // Templates are now available, so they will be found correctly
  _networkManager.processPendingSpawns();
}

GameplayState::~GameplayState() {
  // Clear the callbacks to prevent crashes during destruction
  _networkManager.onEntityUpdate = nullptr;
  _networkManager.onEntitySpawn = nullptr;
  _networkManager.onEntityDestroy = nullptr;
  _networkManager.onHealthUpdate = nullptr;
  _networkManager.onLevelTransition = nullptr;
  _networkManager.onScoreUpdate = nullptr;
}

void GameplayState::enter(entt::registry &registry) {
  registry.clear();

  // CRITICAL: Destroy all network entities in the world BEFORE clearing the map
  // This prevents duplicate entities when the server sends spawn messages
  auto &worldRegistry = _world.getRegistry();

  // Destroy all network entities (players, enemies, bullets)
  std::vector<entt::entity> entitiesToDestroy;
  for (const auto &[entityId, localEntity] : _networkEntities) {
    if (_world.isValid(localEntity)) {
      entitiesToDestroy.push_back(localEntity);
    }
  }

  for (auto entity : entitiesToDestroy) {
    worldRegistry.destroy(entity);
  }

  std::cout << "[GameplayState] Destroyed " << entitiesToDestroy.size()
            << " network entities from previous session" << std::endl;

  // Also destroy any remaining explosions
  auto explosionView = worldRegistry.view<engine::components::Explosion>();
  std::vector<entt::entity> explosionsToDestroy;
  for (auto entity : explosionView) {
    explosionsToDestroy.push_back(entity);
  }
  for (auto entity : explosionsToDestroy) {
    worldRegistry.destroy(entity);
  }

  if (!explosionsToDestroy.empty()) {
    std::cout << "[GameplayState] Destroyed " << explosionsToDestroy.size()
              << " explosion entities" << std::endl;
  }

  // Clear all cached data from previous game session
  _networkEntities.clear();
  _interpolationData.clear();
  _hasLocalPlayer = false;
  _localPlayerEntity = entt::null;
  _currentHealth = 100;
  _maxHealth = 100;
  _isGameOver = false;
  _gameOverButton.reset();

  std::cout << "[GameplayState] Cleared all cached data for new game session"
            << std::endl;

  // Clear any pending spawns from previous session to avoid duplicates
  _networkManager.clearPendingSpawns();

  createButtons();

  // Load existing player colors from NetworkManager ONLY if not already set
  if (_playerColors.empty()) {
    _playerColors = _networkManager.getPlayerColors();
    std::cout << "[GameplayState] Loaded " << _playerColors.size()
              << " player colors from NetworkManager" << std::endl;
  } else {
    std::cout << "[GameplayState] Using " << _playerColors.size()
              << " player colors already set (from lobby transfer)"
              << std::endl;
  }

  for (const auto &[clientId, colorIndex] : _playerColors) {
    std::cout << "  - Player " << clientId << ": color " << (int)colorIndex
              << std::endl;
  }

  // Setup color update callback to track player colors
  _networkManager.onColorUpdate = [this](uint32_t clientId, uint8_t colorIndex,
                                         bool success) {
    if (success) {
      _playerColors[clientId] = colorIndex;
      std::cout << "[GameplayState] Player " << clientId << " has color "
                << (int)colorIndex << std::endl;
    }
  };

  // Create background stars from config
  createBackgroundFromConfig(registry);

  // Show game entities when entering gameplay state
  showGameEntities();
}

void GameplayState::exit(entt::registry &registry) {
  _buttons.clear();

  // Clear color update callback
  _networkManager.onColorUpdate = nullptr;

  // CRITICAL: Destroy all network entities when leaving gameplay
  // This ensures clean state when returning to lobby
  auto &worldRegistry = _world.getRegistry();

  // Destroy all network entities (players, enemies, bullets)
  std::vector<entt::entity> entitiesToDestroy;
  for (const auto &[entityId, localEntity] : _networkEntities) {
    if (_world.isValid(localEntity)) {
      entitiesToDestroy.push_back(localEntity);
    }
  }

  for (auto entity : entitiesToDestroy) {
    worldRegistry.destroy(entity);
  }

  std::cout << "[GameplayState] Destroyed " << entitiesToDestroy.size()
            << " network entities on exit" << std::endl;

  // Also destroy any remaining explosions
  auto explosionView = worldRegistry.view<engine::components::Explosion>();
  std::vector<entt::entity> explosionsToDestroy;
  for (auto entity : explosionView) {
    explosionsToDestroy.push_back(entity);
  }
  for (auto entity : explosionsToDestroy) {
    worldRegistry.destroy(entity);
  }

  // Clear network entity map
  _networkEntities.clear();
  _interpolationData.clear();

  // Hide game entities when leaving gameplay state
  hideGameEntities();
}

void GameplayState::update(entt::registry &registry, float deltaTime) {
  // Update level transition timer
  if (_inLevelTransition) {
    _levelTransitionStartTime += deltaTime;
    // Auto-hide transition after duration (fallback, should be reset by enemy
    // spawn)
    if (_levelTransitionStartTime >= _levelTransitionDuration) {
      _inLevelTransition = false;
      std::cout << "[GameplayState] Level transition auto-ended after duration"
                << std::endl;
    }
  }

  // If game over, only update the game over button
  if (_isGameOver) {
    if (_gameOverButton) {
      _gameOverButton->update(_windowManager.getWindow(), deltaTime);
    }
    return;
  }

  // Handle input for player movement (includes client-side prediction)
  handleInput(deltaTime);

  // Interpolate all network entities (except local player which uses
  // reconciliation)
  interpolateEntities(deltaTime);

  // Update power-up visual effects
  auto &worldRegistry = _world.getRegistry();
  updatePowerUpEffects(worldRegistry, deltaTime);

  // Apply client-side prediction for local player
  if (_hasLocalPlayer && _world.isValid(_localPlayerEntity)) {
    auto *vel = worldRegistry.template try_get<engine::components::Velocity>(
        _localPlayerEntity);
    if (vel) {
      // Le mouvement est déjà appliqué par le MovementSystem du World
      // On applique juste les limites d'écran
      auto *pos = worldRegistry.template try_get<engine::components::Position>(
          _localPlayerEntity);
      if (pos) {
        auto windowSize = _windowManager.getSize();
        float screenWidth = static_cast<float>(windowSize.x);
        float screenHeight = static_cast<float>(windowSize.y);

        // Clamp position to screen bounds
        if (pos->x < 0.0f)
          pos->x = 0.0f;
        if (pos->x > screenWidth)
          pos->x = screenWidth;
        if (pos->y < 0.0f)
          pos->y = 0.0f;
        if (pos->y > screenHeight)
          pos->y = screenHeight;
      }
    }
  }

  // Update background scrolling manually (bypass MovementSystem boundaries)
  // Use World's registry, not the state registry (background is in World)
  auto backgroundView =
      worldRegistry
          .view<engine::components::Position, engine::components::Background,
                engine::components::Velocity>();

  static int debugCount = 0;
  int backgroundCount = 0;

  for (auto entity : backgroundView) {
    backgroundCount++;
    auto &position = backgroundView.get<engine::components::Position>(entity);
    const auto &background =
        backgroundView.get<engine::components::Background>(entity);
    auto &velocity = backgroundView.get<engine::components::Velocity>(entity);

    float oldX = position.x;

    // Move background based on velocity (scrollSpeed is in velocity.vx)
    position.x += velocity.vx * deltaTime;

    if (debugCount < 5) {
      std::cout << "[GameplayState] Background #" << backgroundCount
                << " update: oldX=" << oldX << ", newX=" << position.x
                << ", velocity.vx=" << velocity.vx
                << ", deltaTime=" << deltaTime << std::endl;
    }

    // Check if background has reached the stop position
    // resetPositionX is used as the stop position (background stops scrolling
    // here)
    if (position.x <= background.resetPositionX) {
      // Stop scrolling: clamp position to stop position and set velocity to 0
      position.x = background.resetPositionX;
      velocity.vx = 0.0f;
      if (debugCount < 5) {
        std::cout << "[GameplayState] Background reached stop position at "
                  << position.x << ", scrolling stopped" << std::endl;
      }
    }
  }

  if (backgroundCount > 0 && debugCount < 5) {
    std::cout << "[GameplayState] Found " << backgroundCount
              << " background entity(ies)" << std::endl;
    debugCount++;
  } else if (backgroundCount == 0 && debugCount < 5) {
    std::cout << "[GameplayState] WARNING: No background entities found!"
              << std::endl;
    debugCount++;
  }

  // Update explosions
  _explosionSystem->update(worldRegistry, deltaTime);

  // Update buttons
  for (auto &button : _buttons) {
    button->update(_windowManager.getWindow(), deltaTime);
  }
}

engine::GameStateType GameplayState::getType() const {
  return engine::GameStateType::GAME;
}

void GameplayState::showGameEntities() {
  if (_gameEntitiesVisible) {
    return; // Already visible
  }

  auto &registry = _world.getRegistry();
  auto spriteView = registry.view<engine::components::Sprite>();

  // Set all sprites to visible
  for (auto entity : spriteView) {
    auto &sprite = spriteView.get<engine::components::Sprite>(entity);
    sprite.visible = true;
  }

  _gameEntitiesVisible = true;
  std::cout << "Game entities are now visible" << std::endl;
}

void GameplayState::hideGameEntities() {
  if (!_gameEntitiesVisible) {
    return; // Already hidden
  }

  auto &registry = _world.getRegistry();
  auto spriteView = registry.view<engine::components::Sprite>();

  // Set all sprites to invisible
  for (auto entity : spriteView) {
    auto &sprite = spriteView.get<engine::components::Sprite>(entity);
    sprite.visible = false;
  }

  _gameEntitiesVisible = false;
  std::cout << "Game entities are now hidden" << std::endl;
}

} // namespace client
