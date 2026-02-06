/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** MovementSystem - Updates entity positions based on velocity
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"

namespace engine {

    using components::Position;
    using components::Velocity;

    /**
     * @brief MovementSystem - Updates entity positions based on velocity
     *
     * This system processes all entities with both Position and Velocity
     * components and updates their positions according to their velocities
     * and the elapsed time.
     *
     * Required components: Position, Velocity
     */
    class MovementSystem : public ISystem {
    public:
        MovementSystem();
        ~MovementSystem() override = default;

        /**
         * @brief Update all entities with Position and Velocity components
         * @param registry The ECS registry
         * @param deltaTime Time elapsed since last frame (in seconds)
         */
        void update(entt::registry& registry, float deltaTime) override;

    private:
        /**
         * @brief Apply screen boundaries (wrap-around or clamp)
         * @param pos Position to constrain
         * @param screenWidth Screen width
         * @param screenHeight Screen height
         */
        void applyBoundaries(Position& pos, float screenWidth = 1920.0f, float screenHeight = 1080.0f);
    };

} // namespace engine
