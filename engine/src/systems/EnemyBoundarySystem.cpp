/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** EnemyBoundarySystem implementation
*/

#include "engine/systems/EnemyBoundarySystem.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/Position.hpp"
#include <entt/entt.hpp>
#include <iostream>
#include <vector>

namespace engine {

    EnemyBoundarySystem::EnemyBoundarySystem() {
        // Default screen size
        _screenWidth = 1920.0f;
        _screenHeight = 1080.0f;
    }

    void EnemyBoundarySystem::update(entt::registry& registry, float deltaTime) {
        auto view = registry.view<Enemy, Position>();

        std::vector<entt::entity> toDestroy;

        for (auto entity : view) {
            const auto& pos = view.get<Position>(entity);

            // Check if enemy is out of bounds horizontally
            if (isOutOfBoundsHorizontally(pos)) {
                toDestroy.push_back(entity);
            }
        }

        // Destroy enemies that went off-screen
        for (auto entity : toDestroy) {
            if (registry.valid(entity)) {
                // Get position before destroying
                auto* pos = registry.try_get<Position>(entity);
                float x = pos ? pos->x : 0.0f;

                registry.destroy(entity);
                std::cout << "[EnemyBoundarySystem] Destroyed enemy that went off-screen at x="
                          << x << std::endl;
            }
        }
    }

    bool EnemyBoundarySystem::isOutOfBoundsHorizontally(const Position& pos) const {
        // Destroy enemies immediately when they go off-screen horizontally
        // Only check left and right boundaries, not top/bottom
        const float margin = 100.0f; // Small margin to account for enemy size
        return pos.x < -margin || pos.x > _screenWidth + margin;
    }

} // namespace engine
