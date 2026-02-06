/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** BossBehavior component - Special attack patterns for boss enemies
*/

#pragma once

namespace engine::components {

/**
 * @brief Attack pattern types for boss enemies
 */
enum class BossAttackPattern {
    NORMAL,      // Single shot like regular enemies
    SPREAD,      // Multiple bullets in a fan pattern
    TRIPLE,      // Three bullets in a line
    SPIRAL,      // Bullets in a spiral pattern
    WAVE,        // Bullets in a wave pattern
    RAPID_FIRE   // Rapid consecutive shots
};

/**
 * @brief Component for boss-specific attack behaviors
 */
struct BossBehavior {
    BossAttackPattern attackPattern = BossAttackPattern::NORMAL;
    
    // Spread shot configuration
    int spreadBulletCount = 5;      // Number of bullets in spread
    float spreadAngle = 45.0f;       // Total angle of spread (degrees)
    
    // Triple shot configuration
    float tripleSpacing = 30.0f;     // Spacing between bullets (pixels)
    
    // Spiral shot configuration
    float spiralAngle = 0.0f;        // Current angle for spiral
    float spiralAngleIncrement = 15.0f; // Angle increment per shot
    
    // Wave shot configuration
    float waveAmplitude = 50.0f;     // Wave amplitude
    float waveFrequency = 2.0f;      // Wave frequency
    float wavePhase = 0.0f;          // Current wave phase
    
    // Rapid fire configuration
    int rapidFireCount = 3;          // Number of shots in burst
    float rapidFireDelay = 0.1f;     // Delay between shots in burst
    float rapidFireTimer = 0.0f;     // Timer for rapid fire
    int rapidFireShotsRemaining = 0; // Shots remaining in current burst
    
    BossBehavior() = default;
    
    BossBehavior(BossAttackPattern pattern)
        : attackPattern(pattern) {}
};

} // namespace engine::components
