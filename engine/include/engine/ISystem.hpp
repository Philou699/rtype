/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** System base interface
*/

#pragma once

#include <entt/entt.hpp>

namespace engine {

    /**
     * @brief System base interface
     *
     * All systems must inherit from this interface and implement
     * the update() method to process entities in the registry.
     */
    class ISystem {
    public:
        virtual ~ISystem() = default;

        /**
         * @brief Update the system
         * @param registry The ECS registry containing all entities
         * @param deltaTime Time elapsed since last frame (in seconds)
         */
        virtual void update(entt::registry& registry, float deltaTime) = 0;
    };

} // namespace engine

