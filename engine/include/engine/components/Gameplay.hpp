/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay components - Background, Player, Enemy, Menu elements
*/

#pragma once

#include "engine/components/Enemy.hpp"
#include "engine/components/Player.hpp"
#include <SFML/Graphics.hpp>
#include <string>

namespace engine::components {

struct Background {
  float scrollSpeed = 50.0f;
  bool isRepeating = true;
  float resetPositionX = -100.0f; // When to reset position for infinite scroll
  float startPositionX = 800.0f;  // Where to reset to

  Background() = default;
  Background(float speed, bool repeating = true);
};

struct Projectile {
  uint32_t ownerId = 0; // Client ID of the player who shot
  float damage = 10.0f;
  float speed = 500.0f;

  Projectile() = default;
  Projectile(uint32_t owner, float projectileDamage = 10.0f,
             float projectileSpeed = 500.0f);
};

struct MenuEntity {
  enum Type {
    TITLE,
    START_BUTTON,
    OPTIONS_BUTTON,
    EXIT_BUTTON,
    BACKGROUND_STAR
  } type = BACKGROUND_STAR;

  bool isSelected = false;
  bool isHovered = false;

  MenuEntity() = default;
  MenuEntity(Type entityType);
};

struct MenuButton {
  sf::Vector2f size{200.0f, 50.0f};
  sf::Color normalColor{70, 130, 180, 255};   // Steel blue
  sf::Color hoveredColor{100, 149, 237, 255}; // Cornflower blue
  sf::Color selectedColor{255, 215, 0, 255};  // Gold
  float animationTime = 0.0f;
  float maxAnimationTime = 0.3f;

  MenuButton() = default;
  MenuButton(const sf::Vector2f &buttonSize);
};

struct MenuText {
  std::string content;
  sf::Color textColor{255, 255, 255, 255};        // White
  sf::Color hoveredTextColor{255, 255, 255, 255}; // White
  sf::Color selectedTextColor{0, 0, 0, 255};      // Black
  int fontSize = 24;
  bool isCentered = true;

  MenuText() = default;
  MenuText(const std::string &text, int size = 24);
};

struct Text {
  std::string content;
  std::string fontId = "__fallback_font__";
  sf::Color color{255, 255, 255, 255}; // White
  int fontSize = 24;
  bool centered = true;
  int layer = 1; // Render layer (higher = on top)

  Text() = default;
  Text(const std::string &text, int size = 24);
  Text(const std::string &text, const std::string &font, int size = 24);
};

} // namespace engine::components
