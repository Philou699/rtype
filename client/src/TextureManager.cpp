/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** TextureManager implementation
*/

#include "client/TextureManager.hpp"
#include <iostream>
#include <filesystem>
#include <algorithm>

namespace client {

    TextureManager& TextureManager::getInstance() {
        static TextureManager instance;
        return instance;
    }

    bool TextureManager::loadTexture(const std::string& filepath, const std::string& id) {
        std::string textureId = id.empty() ? _generateId(filepath) : id;
        
        // Check if already loaded
        if (hasTexture(textureId)) {
            return true;
        }

        // Create new texture
        auto texture = std::make_unique<sf::Texture>();
        
        if (!texture->loadFromFile(filepath)) {
            std::cerr << "Failed to load texture: " << filepath << std::endl;
            return false;
        }

        // Apply default settings
        _applyDefaultSettings(*texture);

        // Store in cache
        _textures[textureId] = std::move(texture);
        
        return true;
    }

    sf::Texture* TextureManager::getTexture(const std::string& id) {
        auto it = _textures.find(id);
        if (it != _textures.end()) {
            return it->second.get();
        }
        
        // Try to get fallback texture if available
        if (id != _fallbackTextureId && hasTexture(_fallbackTextureId)) {
            std::cerr << "Texture not found: " << id << ", using fallback" << std::endl;
            return getTexture(_fallbackTextureId);
        }
        
        std::cerr << "Texture not found: " << id << std::endl;
        return nullptr;
    }

    sf::Texture* TextureManager::getTextureByPath(const std::string& filepath) {
        return getTexture(_generateId(filepath));
    }

    bool TextureManager::hasTexture(const std::string& id) const {
        return _textures.find(id) != _textures.end();
    }

    bool TextureManager::unloadTexture(const std::string& id) {
        auto it = _textures.find(id);
        if (it != _textures.end()) {
            _textures.erase(it);
            return true;
        }
        return false;
    }

    void TextureManager::clear() {
        _textures.clear();
    }

    size_t TextureManager::getTextureCount() const {
        return _textures.size();
    }

    size_t TextureManager::getMemoryUsage() const {
        size_t totalMemory = 0;
        for (const auto& pair : _textures) {
            const sf::Texture* texture = pair.second.get();
            // Estimate: width * height * 4 bytes (RGBA)
            totalMemory += texture->getSize().x * texture->getSize().y * 4;
        }
        return totalMemory;
    }

    void TextureManager::setDefaultTextureSettings(bool smooth, bool repeated) {
        _defaultSmooth = smooth;
        _defaultRepeated = repeated;
    }

    int TextureManager::preloadFromDirectory(const std::string& directory, 
                                           bool recursive,
                                           const std::vector<std::string>& extensions) {
        int loadedCount = 0;
        
        try {
            std::filesystem::path dirPath(directory);
            if (!std::filesystem::exists(dirPath) || !std::filesystem::is_directory(dirPath)) {
                std::cerr << "Directory does not exist: " << directory << std::endl;
                return 0;
            }

            if (recursive) {
                for (const auto& entry : std::filesystem::recursive_directory_iterator(dirPath)) {
                    if (entry.is_regular_file()) {
                        std::string extension = _getFileExtension(entry.path().string());
                        
                        // Check if extension is in allowed list
                        if (std::find(extensions.begin(), extensions.end(), extension) != extensions.end()) {
                            if (loadTexture(entry.path().string())) {
                                loadedCount++;
                            }
                        }
                    }
                }
            } else {
                for (const auto& entry : std::filesystem::directory_iterator(dirPath)) {
                    if (entry.is_regular_file()) {
                        std::string extension = _getFileExtension(entry.path().string());
                        
                        // Check if extension is in allowed list
                        if (std::find(extensions.begin(), extensions.end(), extension) != extensions.end()) {
                            if (loadTexture(entry.path().string())) {
                                loadedCount++;
                            }
                        }
                    }
                }
            }
        } catch (const std::filesystem::filesystem_error& e) {
            std::cerr << "Filesystem error while preloading: " << e.what() << std::endl;
        }

        return loadedCount;
    }

    std::string TextureManager::createFallbackTexture(unsigned int width, 
                                                     unsigned int height, 
                                                     const sf::Color& color) {
        // Create texture with solid color
        sf::Image image;
        image.create(width, height, color);

        auto texture = std::make_unique<sf::Texture>();
        if (!texture->loadFromImage(image)) {
            std::cerr << "Failed to create fallback texture" << std::endl;
            return "";
        }

        _applyDefaultSettings(*texture);
        _textures[_fallbackTextureId] = std::move(texture);
        
        return _fallbackTextureId;
    }

    std::string TextureManager::_generateId(const std::string& filepath) const {
        // Use filename without extension as ID
        std::filesystem::path path(filepath);
        return path.stem().string();
    }

    void TextureManager::_applyDefaultSettings(sf::Texture& texture) const {
        texture.setSmooth(_defaultSmooth);
        texture.setRepeated(_defaultRepeated);
    }

    std::string TextureManager::_getFileExtension(const std::string& filepath) const {
        std::filesystem::path path(filepath);
        std::string extension = path.extension().string();
        // Convert to lowercase
        std::transform(extension.begin(), extension.end(), extension.begin(), 
                      [](unsigned char c) { return std::tolower(c); });
        return extension;
    }

    bool TextureManager::_isSupportedExtension(const std::string& extension) const {
        static const std::vector<std::string> supportedExtensions = {
            ".png", ".jpg", ".jpeg", ".gif", ".bmp", ".tga"
        };
        
        return std::find(supportedExtensions.begin(), supportedExtensions.end(), 
                        extension) != supportedExtensions.end();
    }

    // === FONT MANAGEMENT IMPLEMENTATION ===

    bool TextureManager::loadFont(const std::string& filepath, const std::string& id) {
        std::string fontId = id.empty() ? _generateId(filepath) : id;
        
        // Check if already loaded
        auto it = _fonts.find(fontId);
        if (it != _fonts.end()) {
            return true;
        }

        // Create new font
        auto font = std::make_unique<sf::Font>();
        
        if (!font->loadFromFile(filepath)) {
            std::cerr << "Failed to load font: " << filepath << std::endl;
            return false;
        }

        // Store in cache
        _fonts[fontId] = std::move(font);
        
        return true;
    }

    sf::Font* TextureManager::getFont(const std::string& id) {
        auto it = _fonts.find(id);
        if (it != _fonts.end()) {
            return it->second.get();
        }
        
        // Try to get fallback font if available
        if (id != _fallbackFontId) {
            auto fallbackIt = _fonts.find(_fallbackFontId);
            if (fallbackIt != _fonts.end()) {
                std::cerr << "Font not found: " << id << ", using fallback" << std::endl;
                return fallbackIt->second.get();
            }
        }
        
        std::cerr << "Font not found: " << id << std::endl;
        return nullptr;
    }

    std::string TextureManager::createFallbackFont() {
        // Create font using SFML's default font
        auto font = std::make_unique<sf::Font>();
        
        // SFML has a built-in default font, but we need to create a simple one
        // For now, we'll just store an empty font and handle it in the renderer
        _fonts[_fallbackFontId] = std::move(font);
        
        return _fallbackFontId;
    }

} // namespace client
