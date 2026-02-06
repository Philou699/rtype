/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** AdvancedEnemyBehavior component - For enemies with diagonal movement and direction changes
*/

#pragma once

namespace engine::components {

/**
 * @brief Component for advanced enemy behavior (diagonal movement with direction changes)
 */
struct AdvancedEnemyBehavior {
    /**
     * @brief Current movement direction (in degrees, 0 = right, 90 = down, 180 = left, 270 = up)
     * For diagonal movement, we'll use angles like 225 (down-left), 315 (up-left), etc.
     */
    float currentDirection = 225.0f; // Start with down-left diagonal
    
    /**
     * @brief Base speed for the enemy
     */
    float baseSpeed = 150.0f;
    
    /**
     * @brief Time since last direction change (in seconds)
     */
    float timeSinceDirectionChange = 0.0f;
    
    /**
     * @brief Interval between direction changes (in seconds)
     */
    float directionChangeInterval = 2.0f;
    
    /**
     * @brief Angle variation range (in degrees)
     * The direction will change by a random amount within this range
     */
    float directionVariation = 60.0f;
    
    /**
     * @brief Screen boundaries for bouncing
     */
    float screenWidth = 1920.0f;
    float screenHeight = 1080.0f;
    
    AdvancedEnemyBehavior() = default;
    
    AdvancedEnemyBehavior(float baseSpeed_, float directionChangeInterval_ = 2.0f, 
                         float directionVariation_ = 60.0f)
        : baseSpeed(baseSpeed_)
        , directionChangeInterval(directionChangeInterval_)
        , directionVariation(directionVariation_)
    {}
};

} // namespace engine::components
