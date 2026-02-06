/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** AdvancedEnemyBehaviorSystem - Updates advanced enemy movement patterns
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/AdvancedEnemyBehavior.hpp"
#include <cmath>
#include <cstdlib>
#include <ctime>

namespace engine {

    /**
     * @brief System that updates advanced enemy behavior (diagonal movement with direction changes)
     * 
     * This system processes enemies with AdvancedEnemyBehavior component and:
     * - Updates their velocity to create diagonal movement
     * - Changes direction periodically
     * - Handles screen boundary bouncing
     */
    class AdvancedEnemyBehaviorSystem : public ISystem {
    public:
        AdvancedEnemyBehaviorSystem();
        ~AdvancedEnemyBehaviorSystem() override = default;

        /**
         * @brief Update all advanced enemies
         * @param registry The ECS registry
         * @param deltaTime Time elapsed since last frame (in seconds)
         */
        void update(entt::registry& registry, float deltaTime) override;

    private:
        /**
         * @brief Convert angle in degrees to velocity vector
         * @param angle Angle in degrees (0 = right, 90 = down, 180 = left, 270 = up)
         * @param speed Speed magnitude
         * @return Pair of (vx, vy)
         */
        std::pair<float, float> angleToVelocity(float angle, float speed);
        
        /**
         * @brief Normalize angle to 0-360 range
         */
        float normalizeAngle(float angle);
    };

} // namespace engine
