/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** PowerUp System Implementation
*/

#include "engine/systems/PowerUpSystem.hpp"
#include <iostream>

namespace engine {

void PowerUpSystem::update(entt::registry &registry, float deltaTime) {
    auto view = registry.view<components::PowerUp>();

    for (auto entity : view) {
        auto &powerUp = view.get<components::PowerUp>(entity);
        powerUp.elapsedTime += deltaTime;
    }
}

std::vector<entt::entity> PowerUpSystem::checkCollections(entt::registry &registry) {
    std::vector<entt::entity> collectedPowerUps;

    auto powerUpView = registry.view<components::PowerUp, components::Position, components::Collision>();
    auto playerView = registry.view<components::Player, components::Position, components::Collision>();

    for (auto powerUpEntity : powerUpView) {
        auto &powerUp = powerUpView.get<components::PowerUp>(powerUpEntity);
        auto &powerUpPos = powerUpView.get<components::Position>(powerUpEntity);
        auto &powerUpCol = powerUpView.get<components::Collision>(powerUpEntity);

        for (auto playerEntity : playerView) {
            auto &playerPos = playerView.get<components::Position>(playerEntity);
            auto &playerCol = playerView.get<components::Collision>(playerEntity);

            // Check collision between power-up and player
            if (isColliding(powerUpPos, powerUpCol, playerPos, playerCol)) {
                // Trigger callback
                if (onPowerUpCollected) {
                    onPowerUpCollected(playerEntity, powerUp.type, powerUp.value);
                }

                collectedPowerUps.push_back(powerUpEntity);
                break; // Power-up collected, no need to check other players
            }
        }
    }

    return collectedPowerUps;
}

std::vector<entt::entity> PowerUpSystem::removeExpired(entt::registry &registry) {
    std::vector<entt::entity> expiredPowerUps;

    auto view = registry.view<components::PowerUp, components::Position>();

    for (auto entity : view) {
        auto &powerUp = view.get<components::PowerUp>(entity);
        auto &pos = view.get<components::Position>(entity);

        // Remove if lifetime exceeded or moved off screen (left side)
        if (powerUp.elapsedTime >= powerUp.lifetime || pos.x < -100.0f) {
            expiredPowerUps.push_back(entity);
        }
    }

    return expiredPowerUps;
}

bool PowerUpSystem::isColliding(const components::Position &pos1,
                                const components::Collision &col1,
                                const components::Position &pos2,
                                const components::Collision &col2) {
    // Simple AABB collision detection
    float left1 = pos1.x - col1.width / 2.0f;
    float right1 = pos1.x + col1.width / 2.0f;
    float top1 = pos1.y - col1.height / 2.0f;
    float bottom1 = pos1.y + col1.height / 2.0f;

    float left2 = pos2.x - col2.width / 2.0f;
    float right2 = pos2.x + col2.width / 2.0f;
    float top2 = pos2.y - col2.height / 2.0f;
    float bottom2 = pos2.y + col2.height / 2.0f;

    return !(right1 < left2 || left1 > right2 || bottom1 < top2 || top1 > bottom2);
}

void PowerUpSystem::updatePlayerBoostTimers(entt::registry &registry, float deltaTime) {
    auto view = registry.view<components::Player>();

    for (auto entity : view) {
        auto &player = view.get<components::Player>(entity);
        
        // Update speed boost timer
        if (player.speedBoostTimer > 0.0f) {
            player.speedBoostTimer -= deltaTime;
            if (player.speedBoostTimer <= 0.0f) {
                // Boost expired, reset to base speed
                player.speed = player.baseSpeed;
                player.speedBoostTimer = 0.0f;
                std::cout << "[PowerUpSystem] Speed boost expired, reset to base speed: " << player.baseSpeed << std::endl;
            }
        }
        
        // Update fire rate boost timer
        if (player.fireRateBoostTimer > 0.0f) {
            player.fireRateBoostTimer -= deltaTime;
            if (player.fireRateBoostTimer <= 0.0f) {
                // Boost expired, reset to base fire rate
                player.fireRateMultiplier = player.baseFireRateMultiplier;
                player.fireRateBoostTimer = 0.0f;
                std::cout << "[PowerUpSystem] Fire rate boost expired, reset to base multiplier: " << player.baseFireRateMultiplier << std::endl;
            }
        }
    }
}

} // namespace engine
