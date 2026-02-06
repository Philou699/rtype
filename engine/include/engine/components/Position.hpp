/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Position component
*/

#pragma once

namespace engine::components {

    /**
     * @brief Position component for 2D world coordinates
     */
    struct Position {
        float x = 0.0f;
        float y = 0.0f;

        Position() = default;
        Position(float x_, float y_) : x(x_), y(y_) {}
    };

} // namespace engine::components
