/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** WeaponSystem - Manages weapon cooldown and shooting
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Player.hpp"

namespace engine {

    using components::Position;
    using components::Player;

    /**
     * @brief WeaponSystem - Manages weapon cooldown and shooting
     *
     * This system manages weapon cooldown for players.
     * The actual bullet creation is handled by the server when it receives
     * a SHOOT input flag.
     *
     * Required components: Player
     */
    class WeaponSystem : public ISystem {
    public:
        WeaponSystem();
        ~WeaponSystem() override = default;

        /**
         * @brief Update weapon cooldowns
         * @param registry The ECS registry
         * @param deltaTime Time elapsed since last frame (in seconds)
         */
        void update(entt::registry& registry, float deltaTime) override;

        /**
         * @brief Check if a player can shoot (cooldown expired)
         * @param registry The ECS registry
         * @param playerEntity Player entity to check
         * @return true if player can shoot
         */
        bool canShoot(entt::registry& registry, entt::entity playerEntity) const;

        /**
         * @brief Reset weapon cooldown after shooting
         * @param registry The ECS registry
         * @param playerEntity Player entity
         */
        void resetCooldown(entt::registry& registry, entt::entity playerEntity);

    private:
        /**
         * @brief Default fire rate (shots per second)
         */
        float _fireRate = 5.0f; // 5 shots per second

        /**
         * @brief Cooldown between shots (in seconds)
         */
        float _cooldown = 1.0f / _fireRate;
    };

}
