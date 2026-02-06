/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** EnemyShootingSystem - Handles enemy shooting behavior
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/Player.hpp"
#include "engine/components/BossBehavior.hpp"
#include <nlohmann/json.hpp>
#include <cmath>

namespace engine {

    /**
     * @brief System that handles enemy shooting behavior
     * 
     * This system:
     * - Updates enemy shoot timers
     * - Makes enemies shoot at the nearest player when their timer expires
     * - Creates bullets that travel towards the player
     */
    class EnemyShootingSystem : public ISystem {
    public:
        EnemyShootingSystem();
        ~EnemyShootingSystem() override = default;

        /**
         * @brief Update all enemies and handle shooting
         * @param registry The ECS registry
         * @param deltaTime Time elapsed since last frame (in seconds)
         */
        void update(entt::registry& registry, float deltaTime) override;

        /**
         * @brief Set bullet configuration (from JSON)
         * @param bulletConfig JSON configuration for bullets
         */
        void setBulletConfig(const nlohmann::json& bulletConfig);

    private:
        /**
         * @brief Find the nearest player to an enemy
         * @param registry The ECS registry
         * @param enemyPos Enemy position
         * @return Position of nearest player, or nullptr if no players found
         */
        const engine::components::Position* findNearestPlayer(
            entt::registry& registry, 
            const engine::components::Position& enemyPos) const;

        /**
         * @brief Calculate direction vector from enemy to target
         * @param from Enemy position
         * @param to Target position
         * @return Normalized direction vector (dx, dy)
         */
        std::pair<float, float> calculateDirection(
            const engine::components::Position& from,
            const engine::components::Position& to) const;

        /**
         * @brief Create a bullet that travels towards a target
         * @param registry The ECS registry
         * @param enemyEntity Enemy entity that is shooting
         * @param enemyPos Enemy position
         * @param direction Direction vector (normalized)
         * @param bulletSpeed Speed of the bullet
         */
        void createEnemyBullet(
            entt::registry& registry,
            entt::entity enemyEntity,
            const engine::components::Position& enemyPos,
            const std::pair<float, float>& direction,
            float bulletSpeed);

        /**
         * @brief Handle boss-specific attack patterns
         * @param registry The ECS registry
         * @param enemyEntity Boss entity
         * @param enemyPos Boss position
         * @param baseDirection Base direction to player
         * @param bulletSpeed Speed of bullets
         * @param bossBehavior Boss behavior component
         * @param deltaTime Time elapsed since last frame
         */
        void handleBossAttack(
            entt::registry& registry,
            entt::entity enemyEntity,
            const engine::components::Position& enemyPos,
            const std::pair<float, float>& baseDirection,
            float bulletSpeed,
            engine::components::BossBehavior& bossBehavior,
            float deltaTime);

        /**
         * @brief Create spread shot pattern (fan of bullets)
         */
        void createSpreadShot(
            entt::registry& registry,
            entt::entity enemyEntity,
            const engine::components::Position& enemyPos,
            const std::pair<float, float>& baseDirection,
            float bulletSpeed,
            const engine::components::BossBehavior& bossBehavior);

        /**
         * @brief Create triple shot pattern (three bullets in line)
         */
        void createTripleShot(
            entt::registry& registry,
            entt::entity enemyEntity,
            const engine::components::Position& enemyPos,
            const std::pair<float, float>& baseDirection,
            float bulletSpeed,
            const engine::components::BossBehavior& bossBehavior);

        /**
         * @brief Create spiral shot pattern
         */
        void createSpiralShot(
            entt::registry& registry,
            entt::entity enemyEntity,
            const engine::components::Position& enemyPos,
            float bulletSpeed,
            engine::components::BossBehavior& bossBehavior);

        /**
         * @brief Create wave shot pattern
         */
        void createWaveShot(
            entt::registry& registry,
            entt::entity enemyEntity,
            const engine::components::Position& enemyPos,
            const std::pair<float, float>& baseDirection,
            float bulletSpeed,
            engine::components::BossBehavior& bossBehavior);

        /**
         * @brief Rotate a direction vector by an angle (in degrees)
         */
        std::pair<float, float> rotateDirection(
            const std::pair<float, float>& direction,
            float angleDegrees) const;

        nlohmann::json _bulletConfig;
    };

} // namespace engine
