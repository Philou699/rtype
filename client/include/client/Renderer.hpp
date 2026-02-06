/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** SFML Renderer implementation of RenderSystem
*/

#pragma once

#include "engine/systems/RenderSystem.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Sprite.hpp"
#include "client/WindowManager.hpp"
#include "client/TextureManager.hpp"
#include <memory>
#include <unordered_map>

namespace client {

    /**
     * @brief SFML implementation of RenderSystem
     *
     * This class implements the abstract RenderSystem interface using SFML
     * for 2D graphics rendering. It handles sprite rendering, camera management,
     * and integrates with the WindowManager and TextureManager.
     */
    class Renderer : public engine::systems::RenderSystem {
    public:
        /**
         * @brief Constructor
         * @param windowManager Reference to window manager
         */
        explicit Renderer(WindowManager& windowManager);

        /**
         * @brief Destructor
         */
        ~Renderer() override = default;

        // RenderSystem interface implementation
        bool initialize() override;
        void shutdown() override;
        void beginFrame() override;
        void endFrame() override;
        void render(entt::registry& registry, float deltaTime) override;
        void setClearColor(float r, float g, float b, float a = 1.0f) override;
        bool isReady() const override;
        void getViewportSize(unsigned int& width, unsigned int& height) const override;
        void setViewportSize(unsigned int width, unsigned int height) override;

        /**
         * @brief Set camera position
         * @param x Camera X position
         * @param y Camera Y position
         */
        void setCameraPosition(float x, float y);

        /**
         * @brief Get camera position
         * @param x Output camera X position
         * @param y Output camera Y position
         */
        void getCameraPosition(float& x, float& y) const;

        /**
         * @brief Set camera zoom
         * @param zoom Zoom factor (1.0 = normal, >1.0 = zoomed in, <1.0 = zoomed out)
         */
        void setCameraZoom(float zoom);

        /**
         * @brief Get camera zoom
         * @return Current zoom factor
         */
        float getCameraZoom() const;

        /**
         * @brief Reset camera to default position and zoom
         */
        void resetCamera();

        /**
         * @brief Enable or disable debug rendering
         * @param enabled Debug mode state
         */
        void setDebugMode(bool enabled);

        /**
         * @brief Get debug mode state
         * @return true if debug mode is enabled
         */
        bool isDebugMode() const;

        /**
         * @brief Get rendering statistics
         * @param spriteCount Output number of sprites rendered this frame
         * @param drawCalls Output number of draw calls this frame
         */
        void getRenderStats(unsigned int& spriteCount, unsigned int& drawCalls) const;

        /**
         * @brief Reset rendering statistics
         */
        void resetRenderStats();

        /**
         * @brief Render a sprite with position and sprite components
         * @param position Position component
         * @param sprite Sprite component
         */
        void renderSprite(const engine::components::Position& position,
                         const engine::components::Sprite& sprite);

        /**
         * @brief Handle window resize - update camera and viewport
         */
        void handleWindowResize();

        /**
         * @brief Render text with specified font and style
         * @param position Text position
         * @param text Text to render
         * @param fontId Font identifier in TextureManager
         * @param fontSize Font size in pixels
         * @param color Text color (RGBA 0-255)
         * @param centered Whether to center the text on position
         */
        void renderText(const engine::components::Position& position,
                       const std::string& text,
                       const std::string& fontId,
                       int fontSize,
                       const sf::Color& color,
                       bool centered = true);

        /**
         * @brief Get reference to texture manager
         * @return Reference to TextureManager
         */
        TextureManager& getTextureManager();

        /**
         * @brief Register sprite count for a texture (for animation)
         * @param textureId Texture identifier
         * @param spriteCount Number of sprites in the texture
         */
        void registerTextureSpriteCount(const std::string& textureId, int spriteCount);

    private:
        WindowManager& _windowManager;
        TextureManager& _textureManager;

        // Rendering state
        bool _initialized = false;
        sf::Color _clearColor = sf::Color::Black;

        // Camera
        sf::View _camera;
        float _cameraX = 0.0f;
        float _cameraY = 0.0f;
        float _cameraZoom = 1.0f;

        // Debug mode
        bool _debugMode = false;

        // Rendering statistics
        unsigned int _spriteCount = 0;
        unsigned int _drawCalls = 0;

        // Animation
        float _animationTime = 0.0f;
        std::unordered_map<std::string, int> _textureSpriteCounts; // textureId -> nbsprite

        /**
         * @brief Update camera view
         */
        void _updateCamera();

        /**
         * @brief Render a single sprite entity
         * @param registry ECS registry
         * @param entity Entity to render
         */
        void _renderSprite(entt::registry& registry, entt::entity entity);

        /**
         * @brief Render debug information for entity
         * @param registry ECS registry
         * @param entity Entity to debug
         */
        void _renderDebugInfo(entt::registry& registry, entt::entity entity);

        /**
         * @brief Convert engine color to SFML color
         * @param engineColor Engine color struct
         * @return SFML Color
         */
        sf::Color _convertColor(const engine::components::Sprite::Color& engineColor) const;

        /**
         * @brief Calculate sprite bounds for positioning
         * @param sprite Sprite component
         * @param texture SFML texture
         * @return Texture rectangle to use
         */
        sf::IntRect _calculateTextureRect(const engine::components::Sprite& sprite,
                                        const sf::Texture& texture);
    };

} // namespace client
