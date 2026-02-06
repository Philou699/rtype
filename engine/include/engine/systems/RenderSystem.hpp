/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** RenderSystem - Abstract rendering interface
*/

#pragma once

#include <entt/entt.hpp>

namespace engine::systems {

    /**
     * @brief Abstract RenderSystem interface
     *
     * This interface defines the contract for rendering systems in the engine.
     * Different implementations can use different graphics APIs (SFML, OpenGL, etc.)
     * while maintaining the same interface for the game logic.
     */
    class RenderSystem {
    public:
        /**
         * @brief Virtual destructor
         */
        virtual ~RenderSystem() = default;

        /**
         * @brief Initialize the rendering system
         * @return true if initialization successful
         */
        virtual bool initialize() = 0;

        /**
         * @brief Shutdown the rendering system
         */
        virtual void shutdown() = 0;

        /**
         * @brief Begin frame rendering
         * Clear buffers, prepare for drawing
         */
        virtual void beginFrame() = 0;

        /**
         * @brief End frame rendering
         * Present/display the rendered frame
         */
        virtual void endFrame() = 0;

        /**
         * @brief Render all entities with renderable components
         * @param registry ECS registry containing entities and components
         * @param deltaTime Time elapsed since last frame
         */
        virtual void render(entt::registry& registry, float deltaTime) = 0;

        /**
         * @brief Set clear color for background
         * @param r Red component (0-1)
         * @param g Green component (0-1)
         * @param b Blue component (0-1)
         * @param a Alpha component (0-1)
         */
        virtual void setClearColor(float r, float g, float b, float a = 1.0f) = 0;

        /**
         * @brief Check if rendering system is ready
         * @return true if system is initialized and ready to render
         */
        virtual bool isReady() const = 0;

        /**
         * @brief Get current viewport dimensions
         * @param width Output width
         * @param height Output height
         */
        virtual void getViewportSize(unsigned int& width, unsigned int& height) const = 0;

        /**
         * @brief Set viewport dimensions
         * @param width New width
         * @param height New height
         */
        virtual void setViewportSize(unsigned int width, unsigned int height) = 0;

    protected:
        /**
         * @brief Protected constructor (abstract class)
         */
        RenderSystem() = default;
    };

} // namespace engine::systems
