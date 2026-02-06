/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Entity type alias
*/

#pragma once

#include <entt/entt.hpp>

namespace engine {
/**
 * @brief Entity type alias for EnTT entities
 *
 * An Entity is simply a unique identifier (typically an integer)
 * that represents a game object in the ECS system.
 */

    using Entity = entt::entity;
}

