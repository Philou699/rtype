/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Collision component definition
*/

#pragma once

namespace engine::components {

/**
 * @brief Collision component for AABB collision detection
 */
struct Collision {
  float width;
  float height;
  int layer;
  /**
   * @brief Construct a new Collision component
   *
   * @param w Width of the hitbox
   * @param h Height of the hitbox
   * @param collisionLayer Layer for collision filtering (default: 0)
   */
  Collision(float w = 0.0f, float h = 0.0f, int collisionLayer = 0);
};

}
