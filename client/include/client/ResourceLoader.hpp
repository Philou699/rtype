/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** ResourceLoader - Loads textures and resources from game configuration
*/

#pragma once

#include "engine/GameConfigLoader.hpp"

namespace client {
    class Renderer; // Forward declaration
}

namespace client {

    /**
     * @brief ResourceLoader - Utility class for loading game resources
     *
     * This class provides helper methods to load textures, fonts, and other
     * resources from the game configuration JSON file.
     */
    class ResourceLoader {
    public:
        /**
         * @brief Load all resources (textures, fonts) from game configuration
         * @param config The game configuration containing resources section
         * @param renderer Optional renderer to register sprite counts for animation
         * @return true if all resources loaded successfully, false otherwise
         */
        static bool loadResourcesFromConfig(const engine::GameConfig& config, Renderer* renderer = nullptr);
    };

} // namespace client


