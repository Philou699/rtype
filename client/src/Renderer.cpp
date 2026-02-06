/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** SFML Renderer implementation
*/

#include "client/Renderer.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Sprite.hpp"
#include <iostream>
#include <algorithm>
#include <unordered_set>

namespace client {

    Renderer::Renderer(WindowManager& windowManager)
        : _windowManager(windowManager), _textureManager(TextureManager::getInstance()) {
    }

    bool Renderer::initialize() {
        if (_initialized) {
            return true;
        }

        try {
            // Initialize camera with window size
            auto windowSize = _windowManager.getSize();
            _camera.setSize(static_cast<float>(windowSize.x), static_cast<float>(windowSize.y));

            // Set camera position to center of screen coordinate system (not centered view)
            _cameraX = static_cast<float>(windowSize.x) / 2.0f;
            _cameraY = static_cast<float>(windowSize.y) / 2.0f;
            _camera.setCenter(_cameraX, _cameraY);

            // Create fallback texture for missing sprites
            _textureManager.createFallbackTexture(64, 64, sf::Color::Magenta);

            _initialized = true;

            return true;

        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize renderer: " << e.what() << std::endl;
            return false;
        }
    }

    void Renderer::shutdown() {
        if (!_initialized) {
            return;
        }

        _initialized = false;

    }

    void Renderer::beginFrame() {
        if (!isReady()) {
            return;
        }

        // Reset stats
        _spriteCount = 0;
        _drawCalls = 0;

        // Clear window
        _windowManager.clear(_clearColor);

        // Update and set camera
        _updateCamera();
        _windowManager.getWindow().setView(_camera);
    }

    void Renderer::endFrame() {
        if (!isReady()) {
            return;
        }

        // Display rendered content
        _windowManager.display();
    }

    void Renderer::render(entt::registry& registry, float deltaTime) {
        // Update animation time
        _animationTime += deltaTime;
        if (!isReady()) {
            return;
        }

        // Get all entities with Position and Sprite components
        auto view = registry.view<engine::components::Position, engine::components::Sprite>();

        // Create a vector for sorting by layer
        std::vector<entt::entity> entities;

        int totalCount = 0;
        int visibleCount = 0;
        for (auto entity : view) {
            totalCount++;
            const auto& sprite = view.get<engine::components::Sprite>(entity);
            if (sprite.visible) {
                visibleCount++;
                entities.push_back(entity);
            }
        }
        
        static int frameCounter = 0;
        if (frameCounter++ % 60 == 0) {
            std::cout << "[Renderer] Total sprites: " << totalCount << ", visible: " << visibleCount << std::endl;
        }

        // Sort entities by layer (lower layers first)
        // Filter out invalid entities before sorting
        entities.erase(
            std::remove_if(entities.begin(), entities.end(),
                [&registry](entt::entity e) {
                    return !registry.valid(e) || 
                           !registry.all_of<engine::components::Position, engine::components::Sprite>(e);
                }),
            entities.end()
        );

        std::sort(entities.begin(), entities.end(),
            [&registry](entt::entity a, entt::entity b) {
                // Check validity before accessing components
                if (!registry.valid(a) || !registry.valid(b)) {
                    return false;
                }
                const auto& spriteA = registry.get<engine::components::Sprite>(a);
                const auto& spriteB = registry.get<engine::components::Sprite>(b);
                return spriteA.layer < spriteB.layer;
            });

        // Render sorted entities (check validity again before rendering)
        for (auto entity : entities) {
            // Double-check entity is still valid before rendering
            if (!registry.valid(entity) || 
                !registry.all_of<engine::components::Position, engine::components::Sprite>(entity)) {
                continue;
            }

            _renderSprite(registry, entity);

            if (_debugMode) {
                _renderDebugInfo(registry, entity);
            }
        }
    }

    void Renderer::setClearColor(float r, float g, float b, float a) {
        _clearColor = sf::Color(
            static_cast<sf::Uint8>(r * 255),
            static_cast<sf::Uint8>(g * 255),
            static_cast<sf::Uint8>(b * 255),
            static_cast<sf::Uint8>(a * 255)
        );
    }

    bool Renderer::isReady() const {
        return _initialized && _windowManager.isOpen();
    }

    void Renderer::getViewportSize(unsigned int& width, unsigned int& height) const {
        auto size = _windowManager.getSize();
        width = size.x;
        height = size.y;
    }

    void Renderer::setViewportSize(unsigned int width, unsigned int height) {
        _camera.setSize(static_cast<float>(width), static_cast<float>(height));
        _updateCamera();
    }

    void Renderer::setCameraPosition(float x, float y) {
        _cameraX = x;
        _cameraY = y;
        _updateCamera();
    }

    void Renderer::getCameraPosition(float& x, float& y) const {
        x = _cameraX;
        y = _cameraY;
    }

    void Renderer::setCameraZoom(float zoom) {
        _cameraZoom = std::max(0.1f, zoom); // Prevent negative/zero zoom
        _updateCamera();
    }

    float Renderer::getCameraZoom() const {
        return _cameraZoom;
    }

    void Renderer::resetCamera() {
        _cameraX = 0.0f;
        _cameraY = 0.0f;
        _cameraZoom = 1.0f;
        _updateCamera();
    }

    void Renderer::setDebugMode(bool enabled) {
        _debugMode = enabled;
    }

    bool Renderer::isDebugMode() const {
        return _debugMode;
    }

    void Renderer::getRenderStats(unsigned int& spriteCount, unsigned int& drawCalls) const {
        spriteCount = _spriteCount;
        drawCalls = _drawCalls;
    }

    void Renderer::resetRenderStats() {
        _spriteCount = 0;
        _drawCalls = 0;
    }

    void Renderer::_updateCamera() {
        auto windowSize = _windowManager.getSize();

        // Apply zoom
        _camera.setSize(
            static_cast<float>(windowSize.x) / _cameraZoom,
            static_cast<float>(windowSize.y) / _cameraZoom
        );

        // Set camera center
        _camera.setCenter(_cameraX, _cameraY);
    }

    void Renderer::_renderSprite(entt::registry& registry, entt::entity entity) {
        // Safety check: ensure entity is still valid
        if (!registry.valid(entity) || 
            !registry.all_of<engine::components::Position, engine::components::Sprite>(entity)) {
            return;
        }

        const auto& position = registry.get<engine::components::Position>(entity);
        const auto& sprite = registry.get<engine::components::Sprite>(entity);

        // For fallback textures, draw a colored rectangle instead
        if (sprite.textureId.empty() || sprite.textureId == "__fallback__") {
            sf::Vector2f rectSize;
            if (sprite.sourceRect.width > 0 && sprite.sourceRect.height > 0) {
                rectSize = sf::Vector2f(
                    static_cast<float>(sprite.sourceRect.width) * sprite.scaleX,
                    static_cast<float>(sprite.sourceRect.height) * sprite.scaleY
                );
            } else {
                rectSize = sf::Vector2f(32.0f * sprite.scaleX, 32.0f * sprite.scaleY);
            }

            sf::RectangleShape rect(rectSize);
            rect.setPosition(position.x, position.y);
            rect.setFillColor(_convertColor(sprite.color));
            rect.setRotation(sprite.rotation);

            _windowManager.draw(rect);
            _spriteCount++;
            _drawCalls++;
            return;
        }

        // Get texture
        sf::Texture* texture = _textureManager.getTexture(sprite.textureId);
        if (!texture) {
            return; // Skip if texture not found
        }

        // Create SFML sprite
        sf::Sprite sfmlSprite(*texture);

        // Set texture rectangle
        sf::IntRect textureRect = _calculateTextureRect(sprite, *texture);
        sfmlSprite.setTextureRect(textureRect);

        // Set origin (relative to sprite size)
        float originX = sprite.originX * textureRect.width;
        float originY = sprite.originY * textureRect.height;
        sfmlSprite.setOrigin(originX, originY);

        // Set position
        sfmlSprite.setPosition(position.x, position.y);

        // Set scale (with flipping)
        float scaleX = sprite.scaleX * (sprite.flipX ? -1.0f : 1.0f);
        float scaleY = sprite.scaleY * (sprite.flipY ? -1.0f : 1.0f);
        sfmlSprite.setScale(scaleX, scaleY);

        // Set rotation
        sfmlSprite.setRotation(sprite.rotation);

        // Set color
        sfmlSprite.setColor(_convertColor(sprite.color));

        // Draw sprite
        _windowManager.draw(sfmlSprite);

        _spriteCount++;
        _drawCalls++;
    }

    void Renderer::_renderDebugInfo(entt::registry& registry, entt::entity entity) {
        // Safety check: ensure entity is still valid
        if (!registry.valid(entity) || 
            !registry.all_of<engine::components::Position, engine::components::Sprite>(entity)) {
            return;
        }

        const auto& position = registry.get<engine::components::Position>(entity);
        const auto& sprite = registry.get<engine::components::Sprite>(entity);

        // Get texture for bounds calculation
        sf::Texture* texture = _textureManager.getTexture(sprite.textureId);
        if (!texture) {
            return;
        }

        sf::IntRect textureRect = _calculateTextureRect(sprite, *texture);

        // Calculate entity bounds
        float width = textureRect.width * sprite.scaleX;
        float height = textureRect.height * sprite.scaleY;

        float originX = sprite.originX * width;
        float originY = sprite.originY * height;

        // Draw bounding box
        sf::RectangleShape boundingBox;
        boundingBox.setSize(sf::Vector2f(width, height));
        boundingBox.setPosition(position.x - originX, position.y - originY);
        boundingBox.setFillColor(sf::Color::Transparent);
        boundingBox.setOutlineColor(sf::Color::Red);
        boundingBox.setOutlineThickness(1.0f);

        _windowManager.draw(boundingBox);

        // Draw origin point
        sf::CircleShape originPoint(2.0f);
        originPoint.setOrigin(2.0f, 2.0f);
        originPoint.setPosition(position.x, position.y);
        originPoint.setFillColor(sf::Color::Yellow);

        _windowManager.draw(originPoint);

        _drawCalls += 2;
    }

    sf::Color Renderer::_convertColor(const engine::components::Sprite::Color& engineColor) const {
        return sf::Color(engineColor.r, engineColor.g, engineColor.b, engineColor.a);
    }

    sf::IntRect Renderer::_calculateTextureRect(const engine::components::Sprite& sprite,
                                              const sf::Texture& texture) {
        // If source rectangle is not set (all zeros or invalid), use full texture
        if (sprite.sourceRect.width <= 0 || sprite.sourceRect.height <= 0) {
            auto textureSize = texture.getSize();
            return sf::IntRect(0, 0, textureSize.x, textureSize.y);
        }

        // Clamp the rectangle to texture bounds to avoid out-of-bounds access
        auto textureSize = texture.getSize();
        int x = std::max(0, std::min(sprite.sourceRect.x, static_cast<int>(textureSize.x) - 1));
        int y = std::max(0, std::min(sprite.sourceRect.y, static_cast<int>(textureSize.y) - 1));
        int width = std::min(sprite.sourceRect.width, static_cast<int>(textureSize.x) - x);
        int height = std::min(sprite.sourceRect.height, static_cast<int>(textureSize.y) - y);

        // If sprite is animated, calculate current frame based on time
        if (sprite.animated && width > 0 && height > 0) {
            // Get number of sprites for this texture
            int spriteCount = 1; // Default to 1 if not found
            auto it = _textureSpriteCounts.find(sprite.textureId);
            if (it != _textureSpriteCounts.end()) {
                spriteCount = it->second;
            } else {
                // Debug: warn if sprite count not found for animated sprite
                static std::unordered_set<std::string> warnedTextures;
                if (warnedTextures.find(sprite.textureId) == warnedTextures.end()) {
                    std::cerr << "[Renderer] WARNING: Sprite count not found for texture: " 
                              << sprite.textureId << " (defaulting to 1)" << std::endl;
                    warnedTextures.insert(sprite.textureId);
                }
            }

            // Calculate current frame (0 to spriteCount-1)
            // Use animation speed from sprite component (default: 10.0 fps)
            float animationSpeed = sprite.animationSpeed;
            int currentFrame = static_cast<int>(_animationTime * animationSpeed) % spriteCount;
            
            // Shift rectangle by current frame (horizontal or vertical)
            if (sprite.verticalAnimation) {
                // Vertical animation: shift Y coordinate
                y += height * currentFrame;
                
                // Make sure we don't go out of bounds
                int maxY = static_cast<int>(textureSize.y) - height;
                y = std::min(y, maxY);
            } else {
                // Horizontal animation (default): shift X coordinate
                x += width * currentFrame;
                
                // Make sure we don't go out of bounds
                int maxX = static_cast<int>(textureSize.x) - width;
                x = std::min(x, maxX);
            }
        }

        // Use provided source rectangle (clamped to texture bounds)
        return sf::IntRect(x, y, width, height);
    }

    void Renderer::renderSprite(const engine::components::Position& position,
                               const engine::components::Sprite& sprite) {
        if (!_initialized) {
            return;
        }

        // Get texture - use fallback for empty texture ID
        sf::Texture* texture = sprite.textureId.empty() ?
            _textureManager.getTexture("__fallback__") :
            _textureManager.getTexture(sprite.textureId);

        if (!texture) {
            // Use fallback if specified texture not found
            texture = _textureManager.getTexture("__fallback__");
            if (!texture) {
                return;
            }
        }

        // Create SFML sprite
        sf::Sprite sfmlSprite(*texture);

        // Set position
        sfmlSprite.setPosition(position.x, position.y);

        // Apply color tint
        sf::Color color(
            sprite.color.r,
            sprite.color.g,
            sprite.color.b,
            sprite.color.a
        );
        sfmlSprite.setColor(color);

        // For simple colored rectangles, create colored rectangle shape
        if (sprite.textureId.empty() || sprite.textureId == "__fallback__") {
            // Use texture size or source rect for size
            sf::Vector2f rectSize;
            if (sprite.sourceRect.width > 0 && sprite.sourceRect.height > 0) {
                rectSize = sf::Vector2f(sprite.sourceRect.width, sprite.sourceRect.height);
            } else if (texture) {
                auto texSize = texture->getSize();
                rectSize = sf::Vector2f(texSize.x, texSize.y);
            } else {
                rectSize = sf::Vector2f(32.0f, 32.0f); // Default size
            }

            sf::RectangleShape rect(rectSize);
            rect.setPosition(position.x, position.y);
            rect.setFillColor(color);

            _windowManager.getWindow().draw(rect);
        } else {
            // Set texture rect using _calculateTextureRect (handles animation)
            sf::IntRect textureRect = _calculateTextureRect(sprite, *texture);
            sfmlSprite.setTextureRect(textureRect);

            _windowManager.getWindow().draw(sfmlSprite);
        }

        _spriteCount++;
        _drawCalls++;
    }

    void Renderer::handleWindowResize() {
        if (!_initialized) {
            return;
        }

        // Update camera to match new window size
        auto windowSize = _windowManager.getSize();

        // Keep the camera centered but adapt to new dimensions
        _camera.setSize(static_cast<float>(windowSize.x), static_cast<float>(windowSize.y));

        // Update camera center position to remain in the center of the new window
        _cameraX = static_cast<float>(windowSize.x) / 2.0f;
        _cameraY = static_cast<float>(windowSize.y) / 2.0f;
        _camera.setCenter(_cameraX, _cameraY);
    }

    void Renderer::renderText(const engine::components::Position& position,
                             const std::string& text,
                             const std::string& fontId,
                             int fontSize,
                             const sf::Color& color,
                             bool centered) {
        if (!_initialized) {
            return;
        }

        // Get font - try to load from TextureManager
        sf::Font* font = _textureManager.getFont(fontId);
        
        // Create SFML text object
        sf::Text sfmlText;
        
        if (font) {
            sfmlText.setFont(*font);
        }
        // If no font available, SFML will use default font
        
        sfmlText.setString(text);
        sfmlText.setCharacterSize(fontSize);
        sfmlText.setFillColor(color);

        // Calculate position based on centering preference
        sf::Vector2f textPosition(position.x, position.y);
        
        if (centered) {
            // Get text bounds for centering
            sf::FloatRect textBounds = sfmlText.getLocalBounds();
            textPosition.x -= textBounds.width / 2.0f;
            textPosition.y -= textBounds.height / 2.0f;
        }
        
        sfmlText.setPosition(textPosition);

        // Apply camera transformation and render the text
        _windowManager.getWindow().setView(_camera);
        _windowManager.getWindow().draw(sfmlText);
    }


    TextureManager& Renderer::getTextureManager() {
        return _textureManager;
    }

    void Renderer::registerTextureSpriteCount(const std::string& textureId, int spriteCount) {
        _textureSpriteCounts[textureId] = spriteCount;
    }

} // namespace client
