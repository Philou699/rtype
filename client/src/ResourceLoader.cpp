/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** ResourceLoader - Loads textures and resources from game configuration
*/

#include "client/ResourceLoader.hpp"
#include "engine/GameConfigLoader.hpp"
#include "client/TextureManager.hpp"
#include "client/Renderer.hpp"
#include <iostream>

namespace client {

    bool ResourceLoader::loadResourcesFromConfig(const engine::GameConfig& config, Renderer* renderer)
    {
        auto& textureManager = TextureManager::getInstance();
        bool allSuccess = true;

        // Load textures from resources section
        if (config.resources.contains("textures") && config.resources["textures"].is_array()) {
            for (const auto& textureJson : config.resources["textures"]) {
                if (textureJson.contains("id") && textureJson.contains("path")) {
                    std::string id = textureJson["id"].get<std::string>();
                    std::string path = textureJson["path"].get<std::string>();

                    if (!textureManager.loadTexture(path, id)) {
                        std::cerr << "ERROR: Failed to load texture: " << path
                                  << " (id: " << id << ")" << std::endl;
                        allSuccess = false;
                    } else {
                        std::cout << "✓ Loaded texture: " << id << " from " << path << std::endl;
                        
                        // Register sprite count for animation if renderer is provided
                        if (renderer && textureJson.contains("nbsprite")) {
                            int spriteCount = textureJson["nbsprite"].get<int>();
                            renderer->registerTextureSpriteCount(id, spriteCount);
                            std::cout << "  → Registered " << spriteCount << " sprites for texture: " << id << std::endl;
                        } else if (renderer) {
                            std::cerr << "WARNING: No nbsprite specified for texture: " << id << std::endl;
                        }
                    }
                }
            }
        }

        // Load fonts from resources section (if any)
        if (config.resources.contains("fonts") && config.resources["fonts"].is_array()) {
            for (const auto& fontJson : config.resources["fonts"]) {
                if (fontJson.contains("id") && fontJson.contains("path")) {
                    std::string id = fontJson["id"].get<std::string>();
                    std::string path = fontJson["path"].get<std::string>();

                    if (!textureManager.loadFont(path, id)) {
                        std::cerr << "Warning: Failed to load font: " << path
                                  << " (id: " << id << ")" << std::endl;
                        allSuccess = false;
                    } else {
                        std::cout << "Loaded font: " << id << " from " << path << std::endl;
                    }
                }
            }
        }

        return allSuccess;
    }

} // namespace client


