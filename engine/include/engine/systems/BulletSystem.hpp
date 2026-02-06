/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** BulletSystem - Manages bullet lifetime and destruction
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/Position.hpp"

namespace engine {

    using components::Bullet;
    using components::Position;

    /**
     * @brief BulletSystem - Manages bullet lifetime and destruction
     *
     * This system processes all entities with Bullet components:
     * - Updates bullet lifetime
     * - Destroys bullets that are out of bounds or expired
     * - Manages bullet movement direction
     *
     * Required components: Bullet, Position, Velocity
     */
    class BulletSystem : public ISystem {
    public:
        BulletSystem();
        ~BulletSystem() override = default;

        /**
         * @brief Update all bullets
         * @param registry The ECS registry
         * @param deltaTime Time elapsed since last frame (in seconds)
         */
        void update(entt::registry& registry, float deltaTime) override;

    private:
        /**
         * @brief Screen boundaries for bullet destruction
         */
        float _screenWidth = 1920.0f;
        float _screenHeight = 1080.0f;

        /**
         * @brief Check if a bullet is out of bounds
         * @param pos Position to check
         * @return true if bullet should be destroyed
         */
        bool isOutOfBounds(const Position& pos) const;
    };

}
