/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Pong Gameplay State Implementation
*/

#include "client/PongGameplayState.hpp"
#include "engine/components/Ball.hpp"
#include "engine/components/Paddle.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Sprite.hpp"
#include "engine/components/Velocity.hpp"
#include <SFML/Window/Keyboard.hpp>
#include <iostream>

namespace client {

PongGameplayState::PongGameplayState(Renderer &renderer,
                                     WindowManager &windowManager,
                                     NetworkManager &networkManager,
                                     engine::World &world)
    : _renderer(renderer), _windowManager(windowManager),
      _networkManager(networkManager), _world(world) {

  _font.loadFromFile("assets/fonts/font.ttf");

  // Setup score text
  _scoreText.setFont(_font);
  _scoreText.setCharacterSize(48);
  _scoreText.setFillColor(sf::Color::White);
  _scoreText.setString("0 - 0");

  // Initialize SFML shapes for direct drawing
  _paddle1Shape.setSize(sf::Vector2f(20.0f, 120.0f));
  _paddle1Shape.setFillColor(sf::Color::White);
  _paddle2Shape.setSize(sf::Vector2f(20.0f, 120.0f));
  _paddle2Shape.setFillColor(sf::Color::White);
  _ballShape.setSize(sf::Vector2f(20.0f, 20.0f));
  _ballShape.setFillColor(sf::Color::Yellow);

  // Setup game over text
  _gameOverText.setFont(_font);
  _gameOverText.setCharacterSize(64);
  _gameOverText.setFillColor(sf::Color::Red);
  _gameOverText.setString("GAME OVER");
}

PongGameplayState::~PongGameplayState() = default;

void PongGameplayState::enter(entt::registry &registry) {
  std::cout << "[PongGameplayState] Entering gameplay state" << std::endl;

  // Clear registry
  std::cout << "[PongGameplayState] Clearing registry" << std::endl;
  registry.clear();
  _networkIdToEntity.clear();
  std::cout << "[PongGameplayState] Registry cleared" << std::endl;

  // Create background
  std::cout << "[PongGameplayState] Creating background" << std::endl;
  createBackground(registry);
  std::cout << "[PongGameplayState] Background created" << std::endl;

  // Setup network callbacks
  std::cout << "[PongGameplayState] Setting up network callbacks" << std::endl;
  _networkManager.onEntityUpdate = [this](uint32_t entityId, float x, float y,
                                          float vx, float vy, uint8_t state) {
    handleEntityUpdate(entityId, x, y, vx, vy, state);
  };
  
  // Setup callback for when opponent leaves
  _networkManager.onPlayerLeft = [this](uint32_t clientId) {
    std::cout << "[PongGameplayState] Player " << clientId << " left the game" << std::endl;
    // If any player leaves, quit the game
    if (onQuit) {
      onQuit();
    }
  };
  
  // Setup callback for Pong game end
  _networkManager.onPongGameEnd = [this](uint32_t winnerId, uint8_t yourScore, uint8_t opponentScore) {
    std::cout << "[PongGameplayState] Game ended! Winner: " << winnerId 
              << " Your score: " << (int)yourScore << " Opponent: " << (int)opponentScore << std::endl;
    _gameOver = true;
    _isWinner = (winnerId == _myPlayerId);
    _gameOverTimer = 0.0f;
    _leftScore = yourScore;
    _rightScore = opponentScore;
    
    if (_isWinner) {
      _gameOverText.setString("WINNER!");
      _gameOverText.setFillColor(sf::Color::Green);
    } else {
      _gameOverText.setString("LOSER!");
      _gameOverText.setFillColor(sf::Color::Red);
    }
  };
  
  // Setup callback for score updates
  _networkManager.onPongScoreUpdate = [this](uint8_t score1, uint8_t score2) {
    _leftScore = score1;
    _rightScore = score2;
  };
  
  std::cout << "[PongGameplayState] Network callbacks set" << std::endl;

  // Create buttons
  std::cout << "[PongGameplayState] Creating buttons" << std::endl;
  createButtons();
  std::cout << "[PongGameplayState] Buttons created" << std::endl;

  // Show game entities
  std::cout << "[PongGameplayState] Showing game entities" << std::endl;
  showGameEntities();
  std::cout << "[PongGameplayState] Game entities shown" << std::endl;

  // Get my player ID
  std::cout << "[PongGameplayState] Getting player ID" << std::endl;
  _myPlayerId = _networkManager.getClientId();
  std::cout << "[PongGameplayState] My player ID: " << _myPlayerId << std::endl;

  _paused = false;
  _gameOver = false;
  _isWinner = false;
  _gameOverTimer = 0.0f;
  _leftScore = 0;
  _rightScore = 0;
  std::cout << "[PongGameplayState] Gameplay state entered successfully" << std::endl;
}

void PongGameplayState::exit(entt::registry &registry) {
  std::cout << "[PongGameplayState] Exiting gameplay state" << std::endl;
  
  // Clear network callbacks to prevent crashes
  _networkManager.onEntityUpdate = nullptr;
  _networkManager.onPlayerLeft = nullptr;
  _networkManager.onPongGameEnd = nullptr;
  _networkManager.onPongScoreUpdate = nullptr;
  
  hideGameEntities();
  _buttons.clear();
  _networkIdToEntity.clear();
}

void PongGameplayState::update(entt::registry &registry, float deltaTime) {
  std::cout << "[PongGameplayState] update() called, deltaTime=" << deltaTime << std::endl;
  
  if (!_paused && !_gameOver) {
    std::cout << "[PongGameplayState] Game is running, handling input" << std::endl;
    // Handle player input
    handleInput(deltaTime);
    std::cout << "[PongGameplayState] Input handled" << std::endl;

    // Update buttons
    std::cout << "[PongGameplayState] Updating " << _buttons.size() << " buttons" << std::endl;
    for (size_t i = 0; i < _buttons.size(); ++i) {
      std::cout << "[PongGameplayState] Updating button " << i << std::endl;
      _buttons[i]->update(_windowManager.getWindow(), deltaTime);
    }
    std::cout << "[PongGameplayState] Buttons updated" << std::endl;
  }

  // Update score display
  std::cout << "[PongGameplayState] Updating score display" << std::endl;
  auto windowSize = _windowManager.getSize();
  _scoreText.setString(std::to_string(_leftScore) + " - " +
                       std::to_string(_rightScore));
  sf::FloatRect scoreRect = _scoreText.getLocalBounds();
  _scoreText.setOrigin(scoreRect.width / 2.0f, scoreRect.height / 2.0f);
  _scoreText.setPosition(windowSize.x / 2.0f, 50.0f);
  std::cout << "[PongGameplayState] Score display updated" << std::endl;

  if (_gameOver) {
    std::cout << "[PongGameplayState] Game is over, updating game over text" << std::endl;
    
    // Update timer and quit after 3 seconds
    _gameOverTimer += deltaTime;
    if (_gameOverTimer >= GAME_OVER_DISPLAY_TIME) {
      std::cout << "[PongGameplayState] Game over timer expired, quitting..." << std::endl;
      if (onQuit) {
        onQuit();
      }
      return;
    }
    
    // Update game over text position
    sf::FloatRect gameOverRect = _gameOverText.getLocalBounds();
    _gameOverText.setOrigin(gameOverRect.width / 2.0f,
                            gameOverRect.height / 2.0f);
    _gameOverText.setPosition(windowSize.x / 2.0f, windowSize.y / 2.0f);
  }
  std::cout << "[PongGameplayState] update() completed" << std::endl;
}

engine::GameStateType PongGameplayState::getType() const {
  return engine::GameStateType::GAME;
}

void PongGameplayState::createButtons() {
  auto windowSize = _windowManager.getSize();
  _buttons.clear();

  // Quit button in top-right corner
  auto btnQuit = std::make_unique<Button>(
      "QUITTER", _font, 18, sf::Vector2f(windowSize.x - 120, 20),
      sf::Vector2f(100, 40), sf::Color(100, 0, 0), sf::Color(150, 0, 0));
  btnQuit->setCallback([this]() {
    if (onQuit) {
      onQuit();
    }
  });
  _buttons.push_back(std::move(btnQuit));
}

void PongGameplayState::showGameEntities() {
  auto &registry = _world.getRegistry();
  auto spriteView = registry.view<engine::components::Sprite>();

  for (auto entity : spriteView) {
    auto &sprite = spriteView.get<engine::components::Sprite>(entity);
    sprite.visible = true;
  }

  _gameEntitiesVisible = true;
}

void PongGameplayState::hideGameEntities() {
  auto &registry = _world.getRegistry();
  auto spriteView = registry.view<engine::components::Sprite>();

  for (auto entity : spriteView) {
    auto &sprite = spriteView.get<engine::components::Sprite>(entity);
    sprite.visible = false;
  }

  _gameEntitiesVisible = false;
}

void PongGameplayState::handleInput(float deltaTime) {
  // Build input flags for Pong
  uint8_t inputFlags = 0;

  // Pong controls: Up/Down for paddle movement
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::W)) {
    inputFlags |= 0x01; // Move up
  }
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::S)) {
    inputFlags |= 0x02; // Move down
  }

  // Always send input to server (even if 0, to stop paddle movement)
  _networkManager.sendInput(inputFlags);
}

void PongGameplayState::handleEntityUpdate(uint32_t entityId, float x, float y,
                                           float vx, float vy, uint8_t state) {
  std::cout << "[PongGameplay] handleEntityUpdate called! entityId=" << entityId 
            << " pos=(" << x << "," << y << ") vel=(" << vx << "," << vy << ") state=" << (int)state << std::endl;
  
  // Pong entity IDs (must match server)
  constexpr uint32_t PONG_ENTITY_OFFSET = 50000;
  constexpr uint32_t PONG_PADDLE1_ID = PONG_ENTITY_OFFSET + 1;
  constexpr uint32_t PONG_PADDLE2_ID = PONG_ENTITY_OFFSET + 2;
  constexpr uint32_t PONG_BALL_ID = PONG_ENTITY_OFFSET + 3;

  // Update SFML shapes directly (thread-safe position update)
  if (entityId == PONG_PADDLE1_ID) {
    _paddle1X = x;
    _paddle1Y = y;
    _paddle1Visible = true;
  } else if (entityId == PONG_PADDLE2_ID) {
    _paddle2X = x;
    _paddle2Y = y;
    _paddle2Visible = true;
  } else if (entityId == PONG_BALL_ID) {
    _ballX = x;
    _ballY = y;
    _ballVisible = true;
    // Parse score from state
    int score1 = (state >> 4) & 0x0F;
    int score2 = state & 0x0F;
    if (score1 != _leftScore || score2 != _rightScore) {
      _leftScore = score1;
      _rightScore = score2;
      std::cout << "[PongGameplay] Score updated: " << _leftScore << " - " << _rightScore << std::endl;
    }
  }

  // Also update ECS entities (keep for compatibility)
  auto &registry = _world.getRegistry();

  // Find or create entity
  engine::Entity entity;
  if (_networkIdToEntity.count(entityId) > 0) {
    entity = _networkIdToEntity[entityId];
  } else {
    // Create new entity for this network ID
    entity = _world.createEntity();
    _networkIdToEntity[entityId] = entity;

    // Add basic components (will be updated below)
    registry.emplace<engine::components::Position>(entity, x, y);
    registry.emplace<engine::components::Velocity>(entity, vx, vy);

    // Add sprite based on entity type
    auto &sprite = registry.emplace<engine::components::Sprite>(entity);
    sprite.textureId = "__fallback__";
    sprite.visible = _gameEntitiesVisible;
    sprite.layer = 1;
    
    // Set sprite size based on entity type
    if (entityId == PONG_PADDLE1_ID || entityId == PONG_PADDLE2_ID) {
      // Paddle: 20x120 pixels
      sprite.sourceRect = {0, 0, 20, 120};
      sprite.setColor(255, 255, 255, 255); // White paddle
    } else if (entityId == PONG_BALL_ID) {
      // Ball: 20x20 pixels
      sprite.sourceRect = {0, 0, 20, 20};
      sprite.setColor(255, 255, 0, 255); // Yellow ball
    } else {
      // Default: 20x20
      sprite.sourceRect = {0, 0, 20, 20};
    }
    
    std::cout << "[PongGameplay] Created entity " << entityId << " at (" << x << ", " << y << ")" << std::endl;
  }

  // Update position and velocity
  auto *pos = registry.try_get<engine::components::Position>(entity);
  auto *vel = registry.try_get<engine::components::Velocity>(entity);

  if (pos) {
    pos->x = x;
    pos->y = y;
  }
  if (vel) {
    vel->vx = vx;
    vel->vy = vy;
  }

  // Parse score from state (scores packed in state byte)
  if (entityId == PONG_BALL_ID) {
    int score1 = (state >> 4) & 0x0F;
    int score2 = state & 0x0F;
    if (score1 != _leftScore || score2 != _rightScore) {
      _leftScore = score1;
      _rightScore = score2;
      std::cout << "[PongGameplay] Score updated: " << _leftScore << " - " << _rightScore << std::endl;
    }
  }
}

void PongGameplayState::createBackground(entt::registry &registry) {
  auto windowSize = _windowManager.getSize();

  // Create a simple background
  auto bg = registry.create();
  registry.emplace<engine::components::Position>(bg, 0.0f, 0.0f);

  auto &bgSprite = registry.emplace<engine::components::Sprite>(bg);
  bgSprite.textureId = "__fallback__";
  bgSprite.sourceRect = {0, 0, static_cast<int>(windowSize.x),
                         static_cast<int>(windowSize.y)};
  bgSprite.setColor(0, 0, 0, 255); // Black background
  bgSprite.layer = -1;
  bgSprite.visible = true;

  // Create center line
  float lineWidth = 4.0f;
  float segmentHeight = 20.0f;
  float gapHeight = 15.0f;
  float totalSegment = segmentHeight + gapHeight;
  int numSegments = static_cast<int>(windowSize.y / totalSegment) + 1;

  for (int i = 0; i < numSegments; ++i) {
    auto line = registry.create();
    float yPos = i * totalSegment;
    registry.emplace<engine::components::Position>(
        line, windowSize.x / 2.0f - lineWidth / 2.0f, yPos);

    auto &lineSprite = registry.emplace<engine::components::Sprite>(line);
    lineSprite.textureId = "__fallback__";
    lineSprite.sourceRect = {0, 0, static_cast<int>(lineWidth),
                             static_cast<int>(segmentHeight)};
    lineSprite.setColor(255, 255, 255, 255); // White
    lineSprite.layer = 0;
    lineSprite.visible = true;
  }
}

void PongGameplayState::drawButtons(sf::RenderWindow &window) {
  std::cout << "[PongGameplayState] drawButtons() called, drawing " << _buttons.size() << " buttons" << std::endl;
  for (size_t i = 0; i < _buttons.size(); ++i) {
    std::cout << "[PongGameplayState] Drawing button " << i << std::endl;
    _buttons[i]->draw(window);
  }
  std::cout << "[PongGameplayState] drawButtons() completed" << std::endl;
}

void PongGameplayState::drawScore() {
  // Draw Pong entities (paddles and ball) directly
  auto& window = _windowManager.getWindow();
  
  if (_paddle1Visible) {
    _paddle1Shape.setPosition(_paddle1X, _paddle1Y);
    window.draw(_paddle1Shape);
  }
  
  if (_paddle2Visible) {
    _paddle2Shape.setPosition(_paddle2X, _paddle2Y);
    window.draw(_paddle2Shape);
  }
  
  if (_ballVisible) {
    _ballShape.setPosition(_ballX, _ballY);
    window.draw(_ballShape);
  }
  
  // Draw score
  window.draw(_scoreText);

  if (_gameOver) {
    window.draw(_gameOverText);
  }
}

} // namespace client
