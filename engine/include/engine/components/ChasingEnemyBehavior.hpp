/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** ChasingEnemyBehavior component - For enemies that chase players
*/

#pragma once

namespace engine::components {

/**
 * @brief Component for chasing enemy behavior (pursues nearest player)
 */
struct ChasingEnemyBehavior {
    /**
     * @brief Base speed for the enemy when chasing
     */
    float chaseSpeed = 200.0f;
    
    /**
     * @brief Maximum distance to detect players (0 = unlimited)
     */
    float detectionRange = 0.0f; // 0 means unlimited range
    
    ChasingEnemyBehavior() = default;
    
    ChasingEnemyBehavior(float chaseSpeed_, float detectionRange_ = 0.0f)
        : chaseSpeed(chaseSpeed_)
        , detectionRange(detectionRange_)
    {}
};

} // namespace engine::components
