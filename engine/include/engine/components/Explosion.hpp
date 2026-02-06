/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Explosion component for visual effects
*/

#pragma once

namespace engine::components {

    /**
     * @brief Explosion component for temporary visual effects
     * 
     * This component is attached to entities representing explosions.
     * Explosions have a limited lifetime and are automatically destroyed
     * when their animation completes.
     */
    struct Explosion {
        /**
         * @brief Type of explosion (affects sprite and sound)
         */
        enum class Type {
            SMALL,      // Small explosion for regular enemies (small_explosion.jpg)
            BIG,        // Big explosion for bosses (big_explosion.jpg)
            BULLET_HIT  // Bullet impact effect (small_explosion.jpg, first frame)
        };

        Type type = Type::SMALL;

        /**
         * @brief Time remaining before explosion disappears (in seconds)
         */
        float lifetime = 0.3f;

        /**
         * @brief Whether the explosion sound has been played
         */
        bool soundPlayed = false;

        /**
         * @brief Constructor
         */
        Explosion(Type t = Type::SMALL, float life = 0.3f) 
            : type(t), lifetime(life), soundPlayed(false) {}
    };

} // namespace engine::components
