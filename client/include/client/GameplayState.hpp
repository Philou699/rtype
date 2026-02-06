/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay State - Main game state where entities are displayed
*/

#pragma once

#include "client/Button.hpp"
#include "client/NetworkManager.hpp"
#include "client/Renderer.hpp"
#include "client/WindowManager.hpp"
#include "engine/Entity.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/GameState.hpp"
#include "engine/World.hpp"
#include "engine/components/PowerUp.hpp"
#include "engine/components/PowerUpEffect.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/systems/ExplosionSystem.hpp"
#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>
#include <vector>

namespace client {

class GameplayState : public engine::GameState {
public:
  GameplayState(Renderer &renderer, WindowManager &windowManager,
                NetworkManager &networkManager, engine::World &world);
  ~GameplayState() override;

  void enter(entt::registry &registry) override;
  void exit(entt::registry &registry) override;
  void update(entt::registry &registry, float deltaTime) override;
  engine::GameStateType getType() const override;

  void drawButtons(sf::RenderWindow &window);
  void drawLatency();
  void renderPowerUpEffects(); // Render power-up effects in world view

  // Callbacks
  std::function<void()> onPause;
  std::function<void()> onQuit;

  /**
   * @brief Set player colors (called during transition from lobby)
   * @param colors Map of clientId -> colorIndex
   */
  void setPlayerColors(const std::map<uint32_t, uint8_t> &colors) {
    _playerColors = colors;
    std::cout << "[GameplayState] setPlayerColors called with " << colors.size()
              << " colors" << std::endl;
  }

private:
  void createButtons();
  void showGameEntities();
  void hideGameEntities();
  void handleInput(float deltaTime = 0.016f);
  void handleEntityUpdate(uint32_t entityId, float x, float y, float vx,
                          float vy, uint8_t state);
  void handleEntitySpawn(uint32_t entityId, uint8_t entityType, float x,
                         float y, const std::string &enemyId = "");
  void handleEntityDestroy(uint32_t entityId);
  void interpolateEntities(float deltaTime);

  // Client-side prediction methods
  void applyLocalPrediction(uint8_t inputFlags, float deltaTime);
  void reconcileWithServer(uint32_t entityId, float serverX, float serverY,
                           float serverVx, float serverVy);
  void applyInputToPlayer(uint8_t inputFlags,
                          engine::components::Velocity &vel);

  // Explosion effects
  void createExplosion(float x, float y, float scale = 1.0f);
  void createBulletHitEffect(float x, float y);

  // Power-up visual effects
  void createPowerUpEffect(engine::components::PowerUp::Type type);
  void updatePowerUpEffects(entt::registry &registry, float deltaTime);
  void renderPowerUpEffects(entt::registry &registry); // Internal method

  // Background management
  void createBackgroundFromConfig(entt::registry &registry);
  void updateScrollingBackground(entt::registry &registry, float deltaTime);

  // Game Over screen
  void drawGameOverScreen(sf::RenderWindow &window);
  void createGameOverButton();

private:
  Renderer &_renderer;
  WindowManager &_windowManager;
  NetworkManager &_networkManager;
  engine::World &_world;

  sf::Font _font;
  std::vector<std::unique_ptr<Button>> _buttons;
  bool _gameEntitiesVisible = false;
  float _backgroundScrollSpeed = 80.0f; // Same speed as OptionsState

  // Input state tracking
  bool _previousShootState = false;
  bool _showLatency = false;
  bool _previousF3State = false;
  float _lastChargedShotTime = -10.0f; // Last time charged shot was used
  float _chargedShotCooldown = 5.0f;   // 5 seconds cooldown

  // Client-side prediction
  struct InputState {
    uint8_t inputFlags;
    float timestamp; // Timestamp local de l'input
  };

  std::vector<InputState>
      _inputHistory; // Historique des inputs pour réconciliation
  uint32_t _lastProcessedInputSequence = 0;
  engine::Entity _localPlayerEntity = entt::null; // Entité du joueur local
  bool _hasLocalPlayer = false;
  float _playerSpeed = 200.0f; // Vitesse chargée depuis le JSON

  // Health tracking
  int _currentHealth = 100;
  int _maxHealth = 100;
  void handleHealthUpdate(uint32_t clientId, int currentHealth, int maxHealth);
  void drawHealthBar(sf::RenderWindow &window);

  // Score tracking
  uint32_t _score = 0;
  void drawScore(sf::RenderWindow &window);

  // Network entity synchronization
  std::map<uint32_t, engine::Entity> _networkEntities;

  // Entity interpolation data
  struct InterpolationData {
    float prevX, prevY;
    float nextX, nextY;
    float prevVx, prevVy;
    float nextVx, nextVy;
    float timestamp;         // Time when next position was received
    float interpolationTime; // Time elapsed since last update
    static constexpr float INTERPOLATION_DELAY =
        0.05f; // 50ms delay for more responsive movement (reduced from 100ms)
  };
  std::map<uint32_t, InterpolationData> _interpolationData;

  // Player colors (clientId -> colorIndex)
  std::map<uint32_t, uint8_t> _playerColors;

  // Bullet configurations from JSON
  nlohmann::json _bulletConfig;        // Normal bullet
  nlohmann::json _chargedBulletConfig; // Charged bullet
  nlohmann::json _enemyBulletConfig;   // Enemy bullet

  // Player configuration from JSON
  engine::GameConfig::EntityConfig _playerConfig;
  bool _playerConfigLoaded = false;
  // Map of enemy templates by ID (e.g., "enemy_basic_1", "enemy_strong_1")
  std::map<std::string, engine::GameConfig::EntityConfig> _enemyConfigTemplates;

  // Explosion system
  std::unique_ptr<engine::ExplosionSystem> _explosionSystem;

  // Level transition
  bool _inLevelTransition = false;
  float _levelTransitionStartTime = 0.0f;
  float _levelTransitionDuration = 3.0f;
  int _nextLevelNumber = -1;
  std::string _nextLevelName = "";
  void handleLevelTransition(int nextLevelNumber, const std::string &levelName,
                             float duration);
  void drawLevelTransition(sf::RenderWindow &window);
  // Game Over state
  bool _isGameOver = false;
  std::unique_ptr<Button> _gameOverButton;
  sf::Text _gameOverText;
  sf::Text _gameOverSubText;
};

} // namespace client
