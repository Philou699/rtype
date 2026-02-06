/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** BulletSystem implementation
*/

#include "engine/systems/BulletSystem.hpp"
#include "engine/components/Velocity.hpp"
#include <entt/entt.hpp>

namespace engine {

    BulletSystem::BulletSystem() {
        // Default screen size
        _screenWidth = 1920.0f;
        _screenHeight = 1080.0f;
    }

    void BulletSystem::update(entt::registry& registry, float deltaTime) {
        auto view = registry.view<Bullet, Position, engine::components::Velocity>();

        std::vector<entt::entity> toDestroy;

        for (auto entity : view) {
            auto& bullet = view.get<Bullet>(entity);
            auto& pos = view.get<Position>(entity);

            // Update lifetime
            bullet.lifetime -= deltaTime;

            // Check if bullet should be destroyed
            if (bullet.lifetime <= 0.0f || isOutOfBounds(pos)) {
                toDestroy.push_back(entity);
            }
        }

        // Destroy expired/out-of-bounds bullets
        for (auto entity : toDestroy) {
            registry.destroy(entity);
        }
    }

    bool BulletSystem::isOutOfBounds(const Position& pos) const {
        // Destroy bullets immediately when they go off-screen
        // No margin needed - destroy as soon as they cross the boundary
        return pos.x < 0.0f || pos.x > _screenWidth ||
               pos.y < 0.0f || pos.y > _screenHeight;
    }

}
