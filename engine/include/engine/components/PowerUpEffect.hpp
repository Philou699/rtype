/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** PowerUpEffect component for visual effects
*/

#pragma once

namespace engine::components {

    /**
     * @brief PowerUpEffect component for visual effects on players with active power-ups
     */
    struct PowerUpEffect {
        /**
         * @brief Type of power-up effect
         */
        enum class Type {
            SPEED,      // Speed boost - particles behind ship
            FIRE_RATE   // Fire rate boost - visual effect in front of cannon
        };

        Type type = Type::SPEED;
        
        /**
         * @brief Time remaining before effect disappears (in seconds)
         */
        float lifetime = 5.0f;
        
        /**
         * @brief Particle positions for speed effect (relative to ship)
         */
        struct Particle {
            float x, y;  // Position relative to ship
            float vx, vy; // Velocity
            float life;   // Lifetime (0.0 to 1.0)
        };
        
        // Particles for speed effect (trail behind ship)
        static constexpr int MAX_PARTICLES = 20;
        Particle particles[MAX_PARTICLES];
        int particleCount = 0;
        
        /**
         * @brief Constructor
         */
        PowerUpEffect(Type t = Type::SPEED, float life = 5.0f) 
            : type(t), lifetime(life), particleCount(0) {
            // Initialize particles
            for (int i = 0; i < MAX_PARTICLES; ++i) {
                particles[i].life = 0.0f;
            }
        }
    };

} // namespace engine::components

