/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Sprite component for rendering
*/

#pragma once

#include <string>

namespace engine::components {

    /**
     * @brief Sprite component containing rendering data
     * 
     * This component holds all information needed to render a sprite,
     * including texture reference, source rectangle, and rendering properties.
     */
    struct Sprite {
        /**
         * @brief Texture identifier (managed by TextureManager)
         */
        std::string textureId;

        /**
         * @brief Source rectangle in texture (pixel coordinates)
         * Set to {0, 0, 0, 0} to use full texture
         */
        struct Rectangle {
            int x = 0;
            int y = 0;
            int width = 0;
            int height = 0;
            
            Rectangle() = default;
            Rectangle(int x_, int y_, int w_, int h_) : x(x_), y(y_), width(w_), height(h_) {}
        } sourceRect;

        /**
         * @brief Sprite scale (1.0 = original size)
         */
        float scaleX = 1.0f;
        float scaleY = 1.0f;

        /**
         * @brief Sprite rotation in degrees
         */
        float rotation = 0.0f;

        /**
         * @brief Sprite origin for rotation and scaling (normalized coordinates)
         * (0.5, 0.5) = center, (0, 0) = top-left
         */
        float originX = 0.5f;
        float originY = 0.5f;

        /**
         * @brief Color tint (RGB) and alpha transparency
         */
        struct Color {
            unsigned char r = 255;
            unsigned char g = 255;
            unsigned char b = 255;
            unsigned char a = 255;
            
            Color() = default;
            Color(unsigned char r_, unsigned char g_, unsigned char b_, unsigned char a_ = 255)
                : r(r_), g(g_), b(b_), a(a_) {}
        } color;

        /**
         * @brief Rendering layer (higher values render on top)
         */
        int layer = 0;

        /**
         * @brief Whether sprite is visible
         */
        bool visible = true;

        /**
         * @brief Whether sprite should flip horizontally
         */
        bool flipX = false;

        /**
         * @brief Whether sprite should flip vertically
         */
        bool flipY = false;

        /**
         * @brief Whether sprite should be animated (shifts rectangle by width)
         */
        bool animated = false;

        /**
         * @brief Animation speed in frames per second (default: 10.0)
         */
        float animationSpeed = 10.0f;

        /**
         * @brief Animation direction: false = horizontal (default), true = vertical
         * 
         * When false (default): animation shifts sourceRect.x by width * frame
         * When true: animation shifts sourceRect.y by height * frame
         * 
         * Use true for sprites arranged vertically (like player color variants)
         */
        bool verticalAnimation = false;

        /**
         * @brief Default constructor
         */
        Sprite() = default;

        /**
         * @brief Constructor with texture ID
         * @param texId Texture identifier
         */
        explicit Sprite(const std::string& texId) 
            : textureId(texId) {}

        /**
         * @brief Constructor with texture and source rectangle
         * @param texId Texture identifier
         * @param srcRect Source rectangle in texture
         */
        Sprite(const std::string& texId, const Rectangle& srcRect)
            : textureId(texId), sourceRect(srcRect) {}

        /**
         * @brief Set uniform scale
         * @param scale Scale factor
         */
        void setScale(float scale);

        /**
         * @brief Set origin to center
         */
        void setCenterOrigin();

        /**
         * @brief Set origin to top-left
         */
        void setTopLeftOrigin();

        /**
         * @brief Set color tint
         * @param r Red (0-255)
         * @param g Green (0-255)
         * @param b Blue (0-255)
         * @param a Alpha (0-255)
         */
        void setColor(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255);

        /**
         * @brief Set alpha transparency
         * @param alpha Alpha value (0-255)
         */
        void setAlpha(unsigned char alpha);
    };

} // namespace engine::components
