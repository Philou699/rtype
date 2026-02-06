/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Ball component for Pong game
*/

#pragma once

namespace engine::components {

/**
 * @brief Ball component for Pong game
 *
 * This component represents a ball that bounces between paddles
 */
struct Ball {
  float speed;        // Current speed of the ball
  bool active;        // Whether the ball is currently in play
};

} // namespace engine::components
