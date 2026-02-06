/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** WeaponSystem implementation
*/

#include "engine/systems/WeaponSystem.hpp"
#include "engine/components/Player.hpp"
#include <entt/entt.hpp>
#include <map>

namespace engine {

    // Simple cooldown tracking structure
    struct WeaponCooldown {
        float remaining = 0.0f;
        float cooldownTime = 0.2f; // 0.2 seconds = 5 shots per second
    };

    // Global cooldown map (simple implementation)
    // In a more complex system, this could be a component
    static std::map<entt::entity, WeaponCooldown> weaponCooldowns;

    WeaponSystem::WeaponSystem() {
        _fireRate = 5.0f;
        _cooldown = 1.0f / _fireRate;
    }

    void WeaponSystem::update(entt::registry& registry, float deltaTime) {
        // Update all weapon cooldowns
        // Collect entities to remove first to avoid iterator invalidation
        std::vector<entt::entity> toRemove;
        for (auto& [entity, cooldown] : weaponCooldowns) {
            if (registry.valid(entity)) {
                if (cooldown.remaining > 0.0f) {
                    // Apply fire rate multiplier from player component
                    float effectiveDeltaTime = deltaTime;
                    auto* player = registry.try_get<components::Player>(entity);
                    if (player && player->fireRateMultiplier > 0.0f) {
                        // Lower multiplier = faster cooldown
                        effectiveDeltaTime = deltaTime / player->fireRateMultiplier;
                    }
                    
                    cooldown.remaining -= effectiveDeltaTime;
                    if (cooldown.remaining < 0.0f) {
                        cooldown.remaining = 0.0f;
                    }
                }
            } else {
                // Entity was destroyed, mark for removal
                toRemove.push_back(entity);
            }
        }
        // Remove invalid entities
        for (auto entity : toRemove) {
            weaponCooldowns.erase(entity);
        }
    }

    bool WeaponSystem::canShoot(entt::registry& registry, entt::entity playerEntity) const {
        if (!registry.valid(playerEntity)) {
            return false;
        }

        auto it = weaponCooldowns.find(playerEntity);
        if (it == weaponCooldowns.end()) {
            return true; // No cooldown set, can shoot
        }

        return it->second.remaining <= 0.0f;
    }

    void WeaponSystem::resetCooldown(entt::registry& registry, entt::entity playerEntity) {
        if (!registry.valid(playerEntity)) {
            return;
        }

        auto& cooldown = weaponCooldowns[playerEntity];
        cooldown.remaining = cooldown.cooldownTime;
    }

}
