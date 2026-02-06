/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Bullet component for projectiles
*/

#pragma once

#include <cstdint>

namespace engine::components {

    /**
     * @brief Bullet component for projectile entities
     * 
     * Contains information about a projectile: damage, lifetime, owner, etc.
     */
    struct Bullet {
        /**
         * @brief Damage dealt by this bullet
         */
        int damage = 10;

        /**
         * @brief Remaining lifetime in seconds
         */
        float lifetime = 5.0f;

        /**
         * @brief Maximum lifetime in seconds
         */
        float maxLifetime = 5.0f;

        /**
         * @brief Entity ID of the owner (player who shot this bullet)
         */
        uint32_t ownerId = 0;

        /**
         * @brief Speed of the bullet (pixels per second)
         */
        float speed = 500.0f;

        /**
         * @brief Whether this bullet was shot by a player (true) or enemy (false)
         */
        bool isPlayerBullet = true;

        /**
         * @brief Default constructor
         */
        Bullet() = default;

        /**
         * @brief Constructor with parameters
         * @param damage_ Damage value
         * @param lifetime_ Lifetime in seconds
         * @param ownerId_ Owner entity ID
         * @param speed_ Bullet speed
         * @param isPlayerBullet_ Whether shot by player
         */
        Bullet(int damage_, float lifetime_, uint32_t ownerId_, float speed_, bool isPlayerBullet_ = true)
            : damage(damage_), lifetime(lifetime_), maxLifetime(lifetime_), 
              ownerId(ownerId_), speed(speed_), isPlayerBullet(isPlayerBullet_) {}
    };

}
