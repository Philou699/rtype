/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** PowerUp System - Handles power-up movement and collection
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/components/Collision.hpp"
#include "engine/components/Player.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/PowerUp.hpp"
#include "engine/components/Velocity.hpp"
#include <entt/entt.hpp>
#include <functional>
#include <vector>

namespace engine {

/**
 * @brief System that manages power-up behavior
 */
class PowerUpSystem : public ISystem {
public:
    PowerUpSystem() = default;
    ~PowerUpSystem() override = default;

    /**
     * @brief Update system (required by ISystem interface)
     * @param registry EnTT registry
     * @param deltaTime Time since last frame
     */
    void update(entt::registry &registry, float deltaTime) override;

    /**
     * @brief Check and handle power-up collection by players
     * @param registry EnTT registry
     * @return Vector of collected power-up entities
     */
    std::vector<entt::entity> checkCollections(entt::registry &registry);

    /**
     * @brief Remove expired power-ups
     * @param registry EnTT registry
     * @return Vector of expired power-up entities
     */
    std::vector<entt::entity> removeExpired(entt::registry &registry);
    
    /**
     * @brief Update player boost timers and reset bonuses when expired
     * @param registry EnTT registry
     * @param deltaTime Time since last frame
     */
    void updatePlayerBoostTimers(entt::registry &registry, float deltaTime);

    /**
     * @brief Callback when a power-up is collected
     * Signature: (playerEntity, powerUpType, powerUpValue)
     */
    std::function<void(entt::entity, components::PowerUp::Type, float)> onPowerUpCollected;

private:
    /**
     * @brief Check if two entities are colliding
     */
    bool isColliding(const components::Position &pos1,
                     const components::Collision &col1,
                     const components::Position &pos2,
                     const components::Collision &col2);
};

} // namespace engine
