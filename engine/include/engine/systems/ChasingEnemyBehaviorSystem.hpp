/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** ChasingEnemyBehaviorSystem - Updates chasing enemy movement to pursue players
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/ChasingEnemyBehavior.hpp"
#include "engine/components/Player.hpp"
#include <cmath>
#include <limits>

namespace engine {

    /**
     * @brief System that updates chasing enemy behavior (pursues nearest player)
     * 
     * This system processes enemies with ChasingEnemyBehavior component and:
     * - Finds the nearest player
     * - Updates their velocity to chase the player
     * - Handles detection range if specified
     */
    class ChasingEnemyBehaviorSystem : public ISystem {
    public:
        ChasingEnemyBehaviorSystem();
        ~ChasingEnemyBehaviorSystem() override = default;

        /**
         * @brief Update all chasing enemies
         * @param registry The ECS registry
         * @param deltaTime Time elapsed since last frame (in seconds)
         */
        void update(entt::registry& registry, float deltaTime) override;

    private:
        /**
         * @brief Find the nearest player to the enemy
         * @param registry The ECS registry
         * @param enemyPos Position of the enemy
         * @param maxRange Maximum detection range (0 = unlimited)
         * @return Pointer to nearest player position, or nullptr if none found
         */
        const engine::components::Position* findNearestPlayer(entt::registry& registry, 
                                          const engine::components::Position& enemyPos, 
                                          float maxRange = 0.0f) const;
        
        /**
         * @brief Calculate direction vector from enemy to target
         * @param from Enemy position
         * @param to Target position
         * @return Pair of (vx, vy) normalized direction
         */
        std::pair<float, float> calculateDirection(const engine::components::Position& from, 
                                                   const engine::components::Position& to) const;
    };

} // namespace engine
