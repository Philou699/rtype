/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Sprite component implementation
*/

#include "engine/components/Sprite.hpp"

namespace engine::components {

    void Sprite::setScale(float scale) {
        scaleX = scale;
        scaleY = scale;
    }

    void Sprite::setCenterOrigin() {
        originX = 0.5f;
        originY = 0.5f;
    }

    void Sprite::setTopLeftOrigin() {
        originX = 0.0f;
        originY = 0.0f;
    }

    void Sprite::setColor(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
        color.r = r;
        color.g = g;
        color.b = b;
        color.a = a;
    }

    void Sprite::setAlpha(unsigned char alpha) {
        color.a = alpha;
    }

} // namespace engine::components
