/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Pong Gameplay State - Main game state for Pong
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
#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include <map>
#include <memory>

namespace client {

class PongGameplayState : public engine::GameState {
public:
  PongGameplayState(Renderer &renderer, WindowManager &windowManager,
                NetworkManager &networkManager, engine::World &world);
  ~PongGameplayState() override;

  void enter(entt::registry &registry) override;
  void exit(entt::registry &registry) override;
  void update(entt::registry &registry, float deltaTime) override;
  engine::GameStateType getType() const override;

  void drawButtons(sf::RenderWindow &window);
  void drawScore();

  // Callbacks
  std::function<void()> onPause;
  std::function<void()> onQuit;

private:
  void createButtons();
  void showGameEntities();
  void hideGameEntities();
  void handleInput(float deltaTime = 0.016f);
  void handleEntityUpdate(uint32_t entityId, float x, float y, float vx,
                          float vy, uint8_t state);

  // Background management
  void createBackground(entt::registry &registry);

private:
  Renderer &_renderer;
  WindowManager &_windowManager;
  NetworkManager &_networkManager;
  engine::World &_world;

  sf::Font _font;
  std::vector<std::unique_ptr<Button>> _buttons;
  bool _gameEntitiesVisible = false;

  // Score display
  sf::Text _scoreText;
  int _leftScore = 0;
  int _rightScore = 0;

  // Game over
  bool _gameOver = false;
  sf::Text _gameOverText;
  bool _isWinner = false;
  float _gameOverTimer = 0.0f;
  static constexpr float GAME_OVER_DISPLAY_TIME = 3.0f;

  // Pause menu
  bool _paused = false;

  // Entity mapping
  std::map<uint32_t, engine::Entity> _networkIdToEntity;

  // Player assignment
  uint32_t _myPlayerId = 0;

  // SFML shapes for direct drawing (Pong entities)
  sf::RectangleShape _paddle1Shape;
  sf::RectangleShape _paddle2Shape;
  sf::RectangleShape _ballShape;

  // Position and visibility for Pong entities
  float _paddle1X = 0.0f;
  float _paddle1Y = 0.0f;
  bool _paddle1Visible = false;

  float _paddle2X = 0.0f;
  float _paddle2Y = 0.0f;
  bool _paddle2Visible = false;

  float _ballX = 0.0f;
  float _ballY = 0.0f;
  bool _ballVisible = false;
};

} // namespace client
