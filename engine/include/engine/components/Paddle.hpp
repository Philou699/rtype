/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Paddle component for Pong game
*/

#pragma once

#include <cstdint>

namespace engine::components {

/**
 * @brief Paddle component for Pong game
 *
 * This component represents a paddle that can be controlled by a player
 */
struct Paddle {
  float speed;        // Movement speed of the paddle
  uint32_t playerId;  // ID of the player controlling this paddle (0 or 1)
  int score;          // Score of this player
};

} // namespace engine::components
