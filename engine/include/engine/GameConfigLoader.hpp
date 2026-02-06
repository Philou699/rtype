/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** GameConfigLoader - Loads and parses game configuration from JSON
*/

#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <fstream>
#include <vector>
#include <iostream>

namespace engine {

    /**
     * @brief Game configuration structure
     */
    struct GameConfig {
        struct Window {
            int width = 1920;
            int height = 1080;
            std::string title = "Game";
        };

        struct EntityConfig {
            std::string id;
            std::string type;
            nlohmann::json components;
        };

        struct EnemySpawnConfig {
            std::string enemyId;  // Reference to enemy template in entities
            float spawnDelay;      // Delay in seconds before spawning this enemy
            float positionX;       // Override X position (optional, -1 to use template)
            float positionY;       // Override Y position (optional, -1 to use template)
            bool randomSpawn;      // If true, spawn at random Y position on the right side of screen
        };

        struct LevelConfig {
            int levelNumber;
            std::string name;
            std::vector<EnemySpawnConfig> enemies;
        };

        std::string name;
        std::string version;
        Window window;
        std::vector<EntityConfig> entities;
        std::vector<LevelConfig> levels;  // Levels configuration
        nlohmann::json systems;
        nlohmann::json bullet;         // Normal bullet configuration
        nlohmann::json chargedBullet;  // Charged bullet configuration
        nlohmann::json enemyBullet;    // Enemy bullet configuration
        nlohmann::json powerUps;       // Power-up configurations
        nlohmann::json resources;
    };

    /**
     * @brief GameConfigLoader - Loads and parses game configuration from JSON files
     *
     * This class provides functionality to load game configurations from JSON files,
     * parse them, and provide access to the structured configuration data.
     */
    class GameConfigLoader {
    public:
        GameConfigLoader();
        ~GameConfigLoader();

        /**
         * @brief Load configuration from a JSON file
         * @param filepath Path to the JSON configuration file
         * @return true if loaded successfully, false otherwise
         */
        bool loadFromFile(const std::string& filepath);

        /**
         * @brief Get the parsed game configuration
         * @return Reference to the game configuration
         */
        const GameConfig& getConfig() const;

        /**
         * @brief Check if configuration is valid
         * @return true if valid, false otherwise
         */
        bool isValid() const;

    private:
        GameConfig _config;
        bool _isValid = false;

        bool parseGameInfo(const nlohmann::json& json);
        bool parseEntities(const nlohmann::json& json);
        bool parseLevels(const nlohmann::json& json);
        bool parseSystems(const nlohmann::json& json);
        bool parseResources(const nlohmann::json& json);
        bool parseBullet(const nlohmann::json& json);
        bool validateConfig() const;
    };
}
