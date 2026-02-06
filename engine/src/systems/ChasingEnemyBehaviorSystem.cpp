/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** ChasingEnemyBehaviorSystem implementation
*/

#include "engine/systems/ChasingEnemyBehaviorSystem.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/ChasingEnemyBehavior.hpp"
#include "engine/components/Player.hpp"
#include <entt/entt.hpp>
#include <cmath>
#include <limits>

using engine::components::Position;
using engine::components::Velocity;
using engine::components::ChasingEnemyBehavior;
using engine::components::Player;

namespace engine {

    ChasingEnemyBehaviorSystem::ChasingEnemyBehaviorSystem() {
    }

    void ChasingEnemyBehaviorSystem::update(entt::registry& registry, float deltaTime) {
        // Get all entities with Position, Velocity, and ChasingEnemyBehavior
        auto view = registry.view<Position, Velocity, ChasingEnemyBehavior>();

        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& vel = view.get<Velocity>(entity);
            auto& behavior = view.get<ChasingEnemyBehavior>(entity);

            // Find nearest player
            const Position* nearestPlayer = findNearestPlayer(registry, pos, behavior.detectionRange);

            if (nearestPlayer) {
                // Calculate direction to player
                auto [dirX, dirY] = calculateDirection(pos, *nearestPlayer);
                
                // Update velocity to chase player
                vel.vx = dirX * behavior.chaseSpeed;
                vel.vy = dirY * behavior.chaseSpeed;
            } else {
                // No player found (or out of range), stop moving
                vel.vx = 0.0f;
                vel.vy = 0.0f;
            }
        }
    }

    const engine::components::Position* ChasingEnemyBehaviorSystem::findNearestPlayer(
        entt::registry& registry,
        const engine::components::Position& enemyPos,
        float maxRange) const {
        
        auto playerView = registry.view<Position, Player>();
        
        const Position* nearest = nullptr;
        float minDistance = std::numeric_limits<float>::max();

        for (auto playerEntity : playerView) {
            const auto& playerPos = playerView.get<Position>(playerEntity);
            
            // Calculate distance
            float dx = playerPos.x - enemyPos.x;
            float dy = playerPos.y - enemyPos.y;
            float distance = std::sqrt(dx * dx + dy * dy);

            // Check if within range (if range is specified)
            if (maxRange > 0.0f && distance > maxRange) {
                continue;
            }

            if (distance < minDistance) {
                minDistance = distance;
                nearest = &playerPos;
            }
        }

        return nearest;
    }

    std::pair<float, float> ChasingEnemyBehaviorSystem::calculateDirection(
        const engine::components::Position& from,
        const engine::components::Position& to) const {
        
        float dx = to.x - from.x;
        float dy = to.y - from.y;
        
        // Calculate distance
        float distance = std::sqrt(dx * dx + dy * dy);
        
        // Normalize (avoid division by zero)
        if (distance > 0.001f) {
            dx /= distance;
            dy /= distance;
        } else {
            // If too close, stop moving
            dx = 0.0f;
            dy = 0.0f;
        }

        return {dx, dy};
    }

} // namespace engine
