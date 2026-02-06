/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Enemy component
*/

#pragma once

#include <string>

namespace engine::components {
struct Enemy {
  float speed = 100.0f;
  int health = 10;
  int damage = 10;
  float shootTimer = 0.0f;
  float shootInterval = 2.0f;
  int score = 0;
  std::string templateId;

  Enemy() = default;
  Enemy(float enemySpeed, int enemyHealth = 10, int enemyDamage = 10)
      : speed(enemySpeed), health(enemyHealth), damage(enemyDamage) {}
};
} // namespace engine::components
