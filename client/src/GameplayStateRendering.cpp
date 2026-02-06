/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay State - Rendering Implementation
*/

#include "client/GameplayState.hpp"
#include <iostream>

namespace client {

void GameplayState::drawButtons(sf::RenderWindow &window) {
  // If game over, draw the game over screen instead
  if (_isGameOver) {
    drawGameOverScreen(window);
    return;
  }

  for (auto &button : _buttons) {
    button->draw(window);
  }

  // Draw health bar
  drawHealthBar(window);

  // Note: Power-up effects are rendered in the world view, not here

  // Draw latency if F3 is enabled
  if (_showLatency) {
    drawLatency();
  }

  // Draw level transition if active
  if (_inLevelTransition) {
    drawLevelTransition(window);
  }

  // Draw score
  drawScore(window);
}

void GameplayState::drawScore(sf::RenderWindow &window) {
  // Debug print (only once every 60 frames to avoid spam)
  static int frameCount = 0;
  if (++frameCount % 60 == 0) {
    std::cout << "[GameplayState] Drawing score: " << _score << std::endl;
  }

  sf::Text scoreText;
  scoreText.setFont(_font);
  scoreText.setString("Score: " + std::to_string(_score));
  scoreText.setCharacterSize(30);
  scoreText.setFillColor(sf::Color::White);
  scoreText.setPosition(840, 35);
  scoreText.setOutlineColor(sf::Color::Black);
  scoreText.setOutlineThickness(2);

  window.draw(scoreText);
}

void GameplayState::drawLatency() {
  if (!_networkManager.isConnected()) {
    return;
  }

  int latency = _networkManager.getLatency();
  if (latency < 0) {
    return; // Latency not available yet
  }

  // Get window reference
  sf::RenderWindow &window = _windowManager.getWindow();

  // Save current view and set default view for UI overlay
  sf::View defaultView = window.getDefaultView();
  window.setView(defaultView);

  // Create text to display latency (RTT = Round Trip Time)
  std::string latencyText =
      "Latence serveur: " + std::to_string(latency) + " ms (RTT)";

  // Create SFML text object
  sf::Text text;
  text.setFont(_font);
  text.setString(latencyText);
  text.setCharacterSize(24);

  // Choose color based on latency (green < 50ms, yellow < 100ms, red >= 100ms)
  // Note: Sur localhost ou réseau local, la latence sera naturellement très
  // basse (1-5ms)
  if (latency >= 100) {
    text.setFillColor(sf::Color::Red);
  } else if (latency >= 50) {
    text.setFillColor(sf::Color::Yellow);
  } else {
    text.setFillColor(sf::Color::Green);
  }

  // Position in top-left corner with some padding
  text.setPosition(20.0f, 20.0f);

  // Draw text
  window.draw(text);

  // Restore previous view (will be restored by renderer anyway, but good
  // practice)
}

void GameplayState::drawHealthBar(sf::RenderWindow &window) {
  // Simple health bar implementation
  float barWidth = 400.0f;
  float barHeight = 40.0f;
  float padding = 20.0f;

  // Background (grey)
  sf::RectangleShape background(sf::Vector2f(barWidth, barHeight));
  background.setPosition(padding, padding);
  background.setFillColor(sf::Color(50, 50, 50));
  background.setOutlineColor(sf::Color::White);
  background.setOutlineThickness(2.0f);

  // Foreground (green/red)
  float healthPercentage = 0.0f;
  if (_maxHealth > 0) {
    healthPercentage =
        static_cast<float>(_currentHealth) / static_cast<float>(_maxHealth);
  }
  if (healthPercentage < 0.0f)
    healthPercentage = 0.0f;
  if (healthPercentage > 1.0f)
    healthPercentage = 1.0f;

  sf::RectangleShape foreground(
      sf::Vector2f(barWidth * healthPercentage, barHeight));
  foreground.setPosition(padding, padding);

  foreground.setFillColor(sf::Color::Red);

  // Save current view
  sf::View currentView = window.getView();
  // Set default view for UI
  window.setView(window.getDefaultView());

  window.draw(background);
  window.draw(foreground);

  // Text
  sf::Text text;
  text.setFont(_font);
  text.setString(std::to_string(_currentHealth) + "/" +
                 std::to_string(_maxHealth));
  text.setCharacterSize(32);
  text.setFillColor(sf::Color::White);
  text.setPosition(padding + barWidth + 10.0f, padding);
  window.draw(text);

  // Restore view
  window.setView(currentView);
}

void GameplayState::drawLevelTransition(sf::RenderWindow &window) {
  // Save current view
  sf::View currentView = window.getView();
  window.setView(window.getDefaultView());

  // Semi-transparent overlay
  sf::RectangleShape overlay(
      sf::Vector2f(static_cast<float>(window.getSize().x),
                   static_cast<float>(window.getSize().y)));
  overlay.setFillColor(sf::Color(0, 0, 0, 200)); // Black with transparency
  overlay.setPosition(0, 0);
  window.draw(overlay);

  // Title text
  sf::Text titleText;
  titleText.setFont(_font);
  if (_nextLevelNumber > 0) {
    titleText.setString("LEVEL " + std::to_string(_nextLevelNumber - 1) +
                        " COMPLETE!");
  } else {
    titleText.setString("GAME COMPLETE!");
  }
  titleText.setCharacterSize(72);
  titleText.setFillColor(sf::Color::Yellow);
  titleText.setStyle(sf::Text::Bold);

  // Center the title
  sf::FloatRect titleBounds = titleText.getLocalBounds();
  titleText.setOrigin(titleBounds.left + titleBounds.width / 2.0f,
                      titleBounds.top + titleBounds.height / 2.0f);
  titleText.setPosition(static_cast<float>(window.getSize().x) / 2.0f,
                        static_cast<float>(window.getSize().y) / 2.0f - 100.0f);
  window.draw(titleText);

  // Next level name
  if (_nextLevelNumber > 0) {
    sf::Text levelNameText;
    levelNameText.setFont(_font);
    levelNameText.setString("Next: " + _nextLevelName);
    levelNameText.setCharacterSize(48);
    levelNameText.setFillColor(sf::Color::White);

    // Center the level name
    sf::FloatRect nameBounds = levelNameText.getLocalBounds();
    levelNameText.setOrigin(nameBounds.left + nameBounds.width / 2.0f,
                            nameBounds.top + nameBounds.height / 2.0f);
    levelNameText.setPosition(static_cast<float>(window.getSize().x) / 2.0f,
                              static_cast<float>(window.getSize().y) / 2.0f +
                                  50.0f);
    window.draw(levelNameText);
  }

  // Restore view
  window.setView(currentView);
}

void GameplayState::drawGameOverScreen(sf::RenderWindow &window) {
  // Save current view
  sf::View currentView = window.getView();
  // Set default view for UI
  window.setView(window.getDefaultView());

  // Draw semi-transparent overlay
  auto windowSize = _windowManager.getSize();
  sf::RectangleShape overlay(sf::Vector2f(static_cast<float>(windowSize.x),
                                          static_cast<float>(windowSize.y)));
  overlay.setFillColor(sf::Color(0, 0, 0, 180));
  window.draw(overlay);

  // Draw game over text
  window.draw(_gameOverText);
  window.draw(_gameOverSubText);

  // Draw return button
  if (_gameOverButton) {
    _gameOverButton->draw(window);
  }

  // Restore view
  window.setView(currentView);
}

} // namespace client

