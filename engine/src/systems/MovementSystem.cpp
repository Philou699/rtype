/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** MovementSystem implementation
*/

#include "engine/systems/MovementSystem.hpp"
#include "engine/components/Gameplay.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/Enemy.hpp"
#include <entt/entt.hpp>

using engine::components::Position;
using engine::components::Velocity;
using engine::components::Background;
using engine::components::Bullet;
using engine::components::Enemy;

namespace engine {

    MovementSystem::MovementSystem()
    {
    }

    void MovementSystem::update(entt::registry& registry, float deltaTime)
    {
        // Get all entities with both Position and Velocity components
        // Exclude entities with Background component (they are handled separately)
        auto view = registry.view<Position, Velocity>(entt::exclude<Background>);

        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& vel = view.get<Velocity>(entity);

            // Update position based on velocity and deltaTime
            pos.x += vel.vx * deltaTime;
            pos.y += vel.vy * deltaTime;

            // Apply screen boundaries only for entities that should be constrained
            // Bullets should be able to leave the screen and will be destroyed by BulletSystem
            // Enemies should be able to leave horizontally and will be destroyed by EnemyBoundarySystem
            // Only apply boundaries to players and other entities that should stay on screen
            if (!registry.all_of<Bullet>(entity) && !registry.all_of<Enemy>(entity)) {
                applyBoundaries(pos);
            }
        }
    }

    void MovementSystem::applyBoundaries(Position& pos, float screenWidth, float screenHeight)
    {
        // Wrap-around: if entity goes off screen, wrap to the other side
        // if (pos.x < 0.0f) {
        //     pos.x = screenWidth;
        // } else if (pos.x > screenWidth) {
        //     pos.x = 0.0f;
        // }

        // if (pos.y < 0.0f) {
        //     pos.y = screenHeight;
        // } else if (pos.y > screenHeight) {
        //     pos.y = 0.0f;
        // }
        if (pos.x <= 0.0f){
            pos.x = 0.0f;
        } else if (pos.x >= screenWidth) {
            pos.x = screenWidth;
        }
        if (pos.y <= 0.0f){
            pos.y = 0.0f;
        } else if (pos.y >= screenHeight) {
            pos.y = screenHeight;
        }
    }

} // namespace engine
