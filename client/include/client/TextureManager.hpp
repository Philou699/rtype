/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** TextureManager - Texture loading and caching system
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <unordered_map>
#include <string>
#include <memory>

namespace client {

    /**
     * @brief TextureManager class - Handles texture loading and caching
     * 
     * This class provides centralized texture management with automatic caching,
     * error handling, and resource cleanup. Follows the singleton pattern for
     * global access while maintaining proper resource management.
     */
    class TextureManager {
    public:
        /**
         * @brief Get the singleton instance
         * @return Reference to the TextureManager instance
         */
        static TextureManager& getInstance();

        /**
         * @brief Load a texture from file
         * @param filepath Path to the texture file
         * @param id Optional ID for the texture (defaults to filepath)
         * @return true if texture loaded successfully
         */
        bool loadTexture(const std::string& filepath, const std::string& id = "");

        /**
         * @brief Get a texture by ID
         * @param id Texture identifier
         * @return Pointer to texture, nullptr if not found
         */
        sf::Texture* getTexture(const std::string& id);

        /**
         * @brief Get a texture by filepath (convenience method)
         * @param filepath Path to texture file
         * @return Pointer to texture, nullptr if not found
         */
        sf::Texture* getTextureByPath(const std::string& filepath);

        /**
         * @brief Check if texture exists in cache
         * @param id Texture identifier
         * @return true if texture is loaded
         */
        bool hasTexture(const std::string& id) const;

        /**
         * @brief Remove texture from cache
         * @param id Texture identifier
         * @return true if texture was removed
         */
        bool unloadTexture(const std::string& id);

        /**
         * @brief Clear all loaded textures
         */
        void clear();

        /**
         * @brief Get number of loaded textures
         * @return Number of textures in cache
         */
        size_t getTextureCount() const;

        /**
         * @brief Get memory usage estimate
         * @return Estimated memory usage in bytes
         */
        size_t getMemoryUsage() const;

        /**
         * @brief Set texture loading options
         * @param smooth Enable texture smoothing
         * @param repeated Enable texture repeating
         */
        void setDefaultTextureSettings(bool smooth, bool repeated);

        /**
         * @brief Preload textures from a directory
         * @param directory Directory path to scan
         * @param recursive Scan subdirectories
         * @param extensions File extensions to load (e.g., {".png", ".jpg"})
         * @return Number of textures loaded
         */
        int preloadFromDirectory(const std::string& directory, 
                               bool recursive = false,
                               const std::vector<std::string>& extensions = {".png", ".jpg", ".gif", ".bmp"});

        /**
         * @brief Create a default fallback texture (for missing textures)
         * @param width Texture width
         * @param height Texture height  
         * @param color Texture color
         * @return ID of the created fallback texture
         */
        std::string createFallbackTexture(unsigned int width = 64, 
                                        unsigned int height = 64, 
                                        const sf::Color& color = sf::Color::Magenta);

        // === FONT MANAGEMENT ===
        
        /**
         * @brief Load a font from file
         * @param filepath Path to the font file
         * @param id Optional ID for the font (defaults to filepath)
         * @return true if font loaded successfully
         */
        bool loadFont(const std::string& filepath, const std::string& id = "");

        /**
         * @brief Get a font by ID
         * @param id Font identifier
         * @return Pointer to font, nullptr if not found
         */
        sf::Font* getFont(const std::string& id);

        /**
         * @brief Create a default fallback font (using SFML built-in font)
         * @return ID of the created fallback font
         */
        std::string createFallbackFont();

    private:
        // Private constructor for singleton
        TextureManager() = default;
        ~TextureManager() = default;

        // Delete copy constructor and assignment operator
        TextureManager(const TextureManager&) = delete;
        TextureManager& operator=(const TextureManager&) = delete;

        // Texture cache
        std::unordered_map<std::string, std::unique_ptr<sf::Texture>> _textures;
        
        // Font cache
        std::unordered_map<std::string, std::unique_ptr<sf::Font>> _fonts;
        
        // Default settings
        bool _defaultSmooth = true;
        bool _defaultRepeated = false;
        
        // Fallback IDs
        std::string _fallbackTextureId = "__fallback__";
        std::string _fallbackFontId = "__fallback_font__";

        /**
         * @brief Generate texture ID from filepath if not provided
         * @param filepath File path
         * @return Generated ID
         */
        std::string _generateId(const std::string& filepath) const;

        /**
         * @brief Apply default settings to texture
         * @param texture Texture to configure
         */
        void _applyDefaultSettings(sf::Texture& texture) const;

        /**
         * @brief Get file extension from path
         * @param filepath File path
         * @return Extension (lowercase, with dot)
         */
        std::string _getFileExtension(const std::string& filepath) const;

        /**
         * @brief Check if file extension is supported
         * @param extension File extension
         * @return true if supported
         */
        bool _isSupportedExtension(const std::string& extension) const;
    };

    // Convenience macros for common operations
    #define TEXTURE_MANAGER() client::TextureManager::getInstance()
    #define LOAD_TEXTURE(path) TEXTURE_MANAGER().loadTexture(path)
    #define GET_TEXTURE(id) TEXTURE_MANAGER().getTexture(id)

} // namespace client
