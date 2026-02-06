/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay State - UI Implementation
*/

#include "client/GameplayState.hpp"
#include "client/Button.hpp"
#include <iostream>

namespace client {

void GameplayState::createButtons() {
  auto windowSize = _windowManager.getSize();
  float centerX = windowSize.x * 0.5f;
  float bottomY = windowSize.y - 100.0f;

  _buttons.clear();

  // Pause Button (top right)
  auto btnPause = std::make_unique<Button>(
      "PAUSE", _font, 20, sf::Vector2f(windowSize.x - 120, 20),
      sf::Vector2f(100, 40), sf::Color(100, 100, 100),
      sf::Color(150, 150, 150));
  btnPause->setCallback([this]() {
    if (onPause) {
      onPause();
    }
  });
  _buttons.push_back(std::move(btnPause));

  // Quit Button (bottom center)
  auto btnQuit = std::make_unique<Button>(
      "QUIT", _font, 24, sf::Vector2f(centerX - 100, bottomY),
      sf::Vector2f(200, 60), sf::Color(100, 0, 0), sf::Color(150, 0, 0));
  btnQuit->setCallback([this]() {
    if (onQuit) {
      onQuit();
    }
  });
  _buttons.push_back(std::move(btnQuit));
}

void GameplayState::createGameOverButton() {
  auto windowSize = _windowManager.getSize();
  float centerX = windowSize.x * 0.5f;
  float centerY = windowSize.y * 0.5f;

  // Create "RETURN TO LOBBY" button
  _gameOverButton = std::make_unique<Button>(
      "RETURN TO LOBBY", _font, 24, sf::Vector2f(centerX - 150, centerY + 50),
      sf::Vector2f(300, 60), sf::Color(100, 0, 0), sf::Color(150, 0, 0));

  _gameOverButton->setCallback([this]() {
    std::cout << "[GameplayState] Returning to lobby from game over screen..."
              << std::endl;
    if (onQuit) {
      onQuit();
    }
  });

  // Setup Game Over text
  _gameOverText.setFont(_font);
  _gameOverText.setString("GAME OVER");
  _gameOverText.setCharacterSize(72);
  _gameOverText.setFillColor(sf::Color::Red);
  _gameOverText.setStyle(sf::Text::Bold);

  // Center the text
  sf::FloatRect textBounds = _gameOverText.getLocalBounds();
  _gameOverText.setOrigin(textBounds.left + textBounds.width / 2.0f,
                          textBounds.top + textBounds.height / 2.0f);
  _gameOverText.setPosition(centerX, centerY - 50);

  // Setup sub text
  _gameOverSubText.setFont(_font);
  _gameOverSubText.setString("Your ship was destroyed!");
  _gameOverSubText.setCharacterSize(24);
  _gameOverSubText.setFillColor(sf::Color::White);

  // Center the sub text
  sf::FloatRect subTextBounds = _gameOverSubText.getLocalBounds();
  _gameOverSubText.setOrigin(subTextBounds.left + subTextBounds.width / 2.0f,
                             subTextBounds.top + subTextBounds.height / 2.0f);
  _gameOverSubText.setPosition(centerX, centerY + 10);
}

} // namespace client

