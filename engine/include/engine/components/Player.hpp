/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Player component
*/

#pragma once

namespace engine::components {
struct Player {
  float speed = 200.0f;
  int health = 100;
  int maxHealth = 100;
  float fireRateMultiplier = 1.0f; // 1.0 = normal, 0.5 = twice as fast, 2.0 = half speed
  
  // Base values for temporary boosts
  float baseSpeed = 200.0f;
  float baseFireRateMultiplier = 1.0f;
  
  // Boost timers (0 = no boost active)
  float speedBoostTimer = 0.0f;
  float fireRateBoostTimer = 0.0f;

  Player() = default;
  Player(float playerSpeed, int playerHealth = 100)
      : speed(playerSpeed), health(playerHealth), maxHealth(playerHealth), 
        fireRateMultiplier(1.0f), baseSpeed(playerSpeed), baseFireRateMultiplier(1.0f),
        speedBoostTimer(0.0f), fireRateBoostTimer(0.0f) {}
};
} // namespace engine::components
