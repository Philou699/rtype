/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Explosion System implementation
*/

#include "engine/systems/ExplosionSystem.hpp"
#include "engine/components/Explosion.hpp"
#include <vector>

namespace engine {

    void ExplosionSystem::update(entt::registry& registry, float deltaTime) {
        auto view = registry.view<components::Explosion>();
        
        std::vector<entt::entity> entitiesToDestroy;

        for (auto entity : view) {
            auto& explosion = view.get<components::Explosion>(entity);
            
            // Decrease lifetime
            explosion.lifetime -= deltaTime;
            
            // Mark for destruction if expired
            if (explosion.lifetime <= 0.0f) {
                entitiesToDestroy.push_back(entity);
            }
        }

        // Destroy expired explosions
        for (auto entity : entitiesToDestroy) {
            registry.destroy(entity);
        }
    }

} // namespace engine
