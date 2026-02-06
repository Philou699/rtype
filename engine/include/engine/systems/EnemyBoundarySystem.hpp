/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** EnemyBoundarySystem - Destroys enemies that go off-screen horizontally
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/Position.hpp"

namespace engine {

    using components::Enemy;
    using components::Position;

    /**
     * @brief EnemyBoundarySystem - Destroys enemies that go off-screen horizontally
     *
     * This system processes all entities with Enemy components and destroys
     * them if they go off-screen on the left or right side of the screen.
     *
     * Required components: Enemy, Position
     */
    class EnemyBoundarySystem : public ISystem {
    public:
        EnemyBoundarySystem();
        ~EnemyBoundarySystem() override = default;

        /**
         * @brief Update all enemies and destroy those off-screen horizontally
         * @param registry The ECS registry
         * @param deltaTime Time elapsed since last frame (in seconds)
         */
        void update(entt::registry& registry, float deltaTime) override;

    private:
        /**
         * @brief Screen boundaries for enemy destruction
         */
        float _screenWidth = 1920.0f;
        float _screenHeight = 1080.0f;

        /**
         * @brief Check if an enemy is out of bounds horizontally
         * @param pos Position to check
         * @return true if enemy should be destroyed
         */
        bool isOutOfBoundsHorizontally(const Position& pos) const;
    };

} // namespace engine
