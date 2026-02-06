/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Explosion System for managing explosion effects
*/

#pragma once

#include <entt/entt.hpp>

namespace engine {

    /**
     * @brief System to manage explosion visual effects
     * 
     * This system handles:
     * - Updating explosion lifetimes
     * - Destroying expired explosions
     * - Playing explosion sounds (once per explosion)
     */
    class ExplosionSystem {
    public:
        ExplosionSystem() = default;
        ~ExplosionSystem() = default;

        /**
         * @brief Update all explosions
         * 
         * @param registry ECS registry
         * @param deltaTime Time elapsed since last frame
         */
        void update(entt::registry& registry, float deltaTime);
    };

} // namespace engine
