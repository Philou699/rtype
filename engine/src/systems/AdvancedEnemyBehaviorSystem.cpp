/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** AdvancedEnemyBehaviorSystem implementation
*/

#include "engine/systems/AdvancedEnemyBehaviorSystem.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/AdvancedEnemyBehavior.hpp"
#include <entt/entt.hpp>
#include <cmath>
#include <cstdlib>
#include <ctime>

using engine::components::Position;
using engine::components::Velocity;
using engine::components::AdvancedEnemyBehavior;

namespace engine {

    AdvancedEnemyBehaviorSystem::AdvancedEnemyBehaviorSystem() {
        // Initialize random seed if not already done
        static bool seeded = false;
        if (!seeded) {
            std::srand(static_cast<unsigned int>(std::time(nullptr)));
            seeded = true;
        }
    }

    void AdvancedEnemyBehaviorSystem::update(entt::registry& registry, float deltaTime) {
        // Get all entities with Position, Velocity, and AdvancedEnemyBehavior
        auto view = registry.view<Position, Velocity, AdvancedEnemyBehavior>();

        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& vel = view.get<Velocity>(entity);
            auto& behavior = view.get<AdvancedEnemyBehavior>(entity);

            // Update time since last direction change
            behavior.timeSinceDirectionChange += deltaTime;

            // Check if it's time to change direction
            if (behavior.timeSinceDirectionChange >= behavior.directionChangeInterval) {
                // Change direction by a random amount within the variation range
                float variation = (static_cast<float>(std::rand()) / RAND_MAX - 0.5f) * 2.0f * behavior.directionVariation;
                behavior.currentDirection += variation;
                behavior.currentDirection = normalizeAngle(behavior.currentDirection);
                
                // Reset timer
                behavior.timeSinceDirectionChange = 0.0f;
            }

            // Check screen boundaries and bounce if needed
            bool bounced = false;
            if (pos.x <= 0.0f || pos.x >= behavior.screenWidth) {
                // Bounce horizontally (reflect angle)
                behavior.currentDirection = 180.0f - behavior.currentDirection;
                behavior.currentDirection = normalizeAngle(behavior.currentDirection);
                bounced = true;
            }
            if (pos.y <= 0.0f || pos.y >= behavior.screenHeight) {
                // Bounce vertically (reflect angle)
                behavior.currentDirection = 360.0f - behavior.currentDirection;
                behavior.currentDirection = normalizeAngle(behavior.currentDirection);
                bounced = true;
            }

            // If we bounced, reset the timer to allow immediate direction change
            if (bounced) {
                behavior.timeSinceDirectionChange = behavior.directionChangeInterval * 0.8f;
            }

            // Update velocity based on current direction
            auto [vx, vy] = angleToVelocity(behavior.currentDirection, behavior.baseSpeed);
            vel.vx = vx;
            vel.vy = vy;
        }
    }

    std::pair<float, float> AdvancedEnemyBehaviorSystem::angleToVelocity(float angle, float speed) {
        // Convert angle from degrees to radians
        constexpr float PI = 3.14159265358979323846f;
        float angleRad = angle * PI / 180.0f;
        
        // Calculate velocity components
        float vx = std::cos(angleRad) * speed;
        float vy = std::sin(angleRad) * speed;
        
        return {vx, vy};
    }

    float AdvancedEnemyBehaviorSystem::normalizeAngle(float angle) {
        // Normalize angle to 0-360 range
        while (angle < 0.0f) {
            angle += 360.0f;
        }
        while (angle >= 360.0f) {
            angle -= 360.0f;
        }
        return angle;
    }

} // namespace engine
