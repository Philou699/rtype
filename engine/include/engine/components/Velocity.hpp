/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Velocity component
*/

#pragma once

namespace engine::components {

    /**
     * @brief Velocity component for 2D movement
     */
    struct Velocity {
        float vx = 0.0f;
        float vy = 0.0f;

        Velocity() = default;
        Velocity(float vx_, float vy_) : vx(vx_), vy(vy_) {}
    };

} // namespace engine::components
