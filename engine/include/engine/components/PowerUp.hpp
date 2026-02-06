/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** PowerUp Component
*/

#pragma once

#include <cstdint>

namespace engine {
namespace components {

/**
 * @brief PowerUp component - Represents a collectible power-up
 */
struct PowerUp {
    enum class Type : uint8_t {
        HEALTH = 0,   // Health recovery
        SPEED = 1,    // Speed boost
        FIRE_RATE = 2 // Fire rate boost
    };

    Type type;
    float value;        // Amount of boost (health points, speed multiplier, etc.)
    float lifetime;     // Time before disappearing (in seconds)
    float elapsedTime;  // Time since spawn

    PowerUp(Type t = Type::HEALTH, float v = 50.0f, float lt = 10.0f, float et = 0.0f)
        : type(t), value(v), lifetime(lt), elapsedTime(et) {}
};

} // namespace components
} // namespace engine
