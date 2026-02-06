/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Collision component implementation
*/

#include "engine/components/Collision.hpp"

namespace engine::components {

Collision::Collision(float w, float h, int collisionLayer)
    : width(w), height(h), layer(collisionLayer) {}

} // namespace engine::components
