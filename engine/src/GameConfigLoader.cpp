/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** GameConfigLoader - Implementation
*/

#include "engine/GameConfigLoader.hpp"
#include <iostream>
#include <exception>

using json = nlohmann::json;

namespace engine {

    GameConfigLoader::GameConfigLoader() = default;
    GameConfigLoader::~GameConfigLoader() = default;

    bool GameConfigLoader::loadFromFile(const std::string& filepath) {
        std::ifstream file(filepath);

        if (!file.is_open()) {
            std::cerr << "Error: Cannot open config file: " << filepath << std::endl;
            _isValid = false;
            return false;
        }

        try {
            json jsonData = json::parse(file);

            // Parse each section
            if (!parseGameInfo(jsonData)) {
                std::cerr << "Error: Failed to parse game info" << std::endl;
                _isValid = false;
                return false;
            }

            if (!parseEntities(jsonData)) {
                std::cerr << "Error: Failed to parse entities" << std::endl;
                _isValid = false;
                return false;
            }

            if (!parseLevels(jsonData)) {
                std::cerr << "Warning: Failed to parse levels, using defaults" << std::endl;
            }

            if (!parseSystems(jsonData)) {
                std::cerr << "Warning: Failed to parse systems, using defaults" << std::endl;
            }

            if (!parseResources(jsonData)) {
                std::cerr << "Warning: Failed to parse resources" << std::endl;
            }

            if (!parseBullet(jsonData)) {
                std::cerr << "Warning: Failed to parse bullet config, using defaults" << std::endl;
            }

            // Parse power-ups (optional)
            if (jsonData.contains("powerUps")) {
                _config.powerUps = jsonData["powerUps"];
                std::cout << "Loaded power-up configurations" << std::endl;
            }

            if (!validateConfig()) {
                std::cerr << "Error: Configuration validation failed" << std::endl;
                _isValid = false;
                return false;
            }

            _isValid = true;
            std::cout << "Successfully loaded game config: " << _config.name << std::endl;
            return true;

        } catch (const json::parse_error& e) {
            std::cerr << "JSON parse error: " << e.what() << std::endl;
            _isValid = false;
            return false;
        } catch (const std::exception& e) {
            std::cerr << "Error loading config: " << e.what() << std::endl;
            _isValid = false;
            return false;
        }
    }

    bool GameConfigLoader::parseGameInfo(const nlohmann::json& json) {
        if (!json.contains("game")) {
            return false;
        }

        const auto& game = json["game"];

        if (game.contains("name")) {
            _config.name = game["name"].get<std::string>();
        }

        if (game.contains("version")) {
            _config.version = game["version"].get<std::string>();
        }

        if (game.contains("window")) {
            const auto& window = game["window"];
            if (window.contains("width")) {
                _config.window.width = window["width"].get<int>();
            }
            if (window.contains("height")) {
                _config.window.height = window["height"].get<int>();
            }
            if (window.contains("title")) {
                _config.window.title = window["title"].get<std::string>();
            }
        }

        return true;
    }

    bool GameConfigLoader::parseEntities(const nlohmann::json& json) {
        if (!json.contains("entities") || !json["entities"].is_array()) {
            return false;
        }

        _config.entities.clear();

        for (const auto& entityJson : json["entities"]) {
            GameConfig::EntityConfig entity;

            if (entityJson.contains("id")) {
                entity.id = entityJson["id"].get<std::string>();
            }

            if (entityJson.contains("type")) {
                entity.type = entityJson["type"].get<std::string>();
            }

            if (entityJson.contains("components")) {
                entity.components = entityJson["components"];
            }

            _config.entities.push_back(entity);
        }

        return true;
    }

    bool GameConfigLoader::parseLevels(const nlohmann::json& json) {
        if (!json.contains("levels") || !json["levels"].is_array()) {
            // Levels are optional, return true if not present
            std::cout << "[GameConfigLoader] No 'levels' array found in JSON" << std::endl;
            return true;
        }

        _config.levels.clear();

        std::cout << "[GameConfigLoader] Parsing " << json["levels"].size() << " level(s)" << std::endl;

        for (const auto& levelJson : json["levels"]) {
            GameConfig::LevelConfig level;

            if (levelJson.contains("levelNumber")) {
                level.levelNumber = levelJson["levelNumber"].get<int>();
            }

            if (levelJson.contains("name")) {
                level.name = levelJson["name"].get<std::string>();
            }

            if (levelJson.contains("enemies") && levelJson["enemies"].is_array()) {
                std::cout << "[GameConfigLoader] Level " << level.levelNumber 
                          << " has " << levelJson["enemies"].size() << " enemies" << std::endl;
                
                for (const auto& enemyJson : levelJson["enemies"]) {
                    GameConfig::EnemySpawnConfig enemySpawn;

                    if (enemyJson.contains("enemyId")) {
                        enemySpawn.enemyId = enemyJson["enemyId"].get<std::string>();
                    }

                    if (enemyJson.contains("spawnDelay")) {
                        enemySpawn.spawnDelay = enemyJson["spawnDelay"].get<float>();
                    } else {
                        enemySpawn.spawnDelay = 0.0f;
                    }

                    if (enemyJson.contains("positionX")) {
                        // Handle both int and float JSON values
                        if (enemyJson["positionX"].is_number_float()) {
                            enemySpawn.positionX = enemyJson["positionX"].get<float>();
                        } else if (enemyJson["positionX"].is_number_integer()) {
                            enemySpawn.positionX = static_cast<float>(enemyJson["positionX"].get<int>());
                        } else {
                            enemySpawn.positionX = -1.0f;
                        }
                        std::cout << "[GameConfigLoader] Parsed positionX=" << enemySpawn.positionX << std::endl;
                    } else {
                        enemySpawn.positionX = -1.0f;  // Use template position
                    }

                    if (enemyJson.contains("positionY")) {
                        // Handle both int and float JSON values
                        if (enemyJson["positionY"].is_number_float()) {
                            enemySpawn.positionY = enemyJson["positionY"].get<float>();
                        } else if (enemyJson["positionY"].is_number_integer()) {
                            enemySpawn.positionY = static_cast<float>(enemyJson["positionY"].get<int>());
                        } else {
                            enemySpawn.positionY = -1.0f;
                        }
                        std::cout << "[GameConfigLoader] Parsed positionY=" << enemySpawn.positionY << std::endl;
                    } else {
                        enemySpawn.positionY = -1.0f;  // Use template position
                    }

                    // Parse randomSpawn boolean
                    if (enemyJson.contains("randomSpawn")) {
                        enemySpawn.randomSpawn = enemyJson["randomSpawn"].get<bool>();
                        std::cout << "[GameConfigLoader] Parsed randomSpawn=" << enemySpawn.randomSpawn << std::endl;
                    } else {
                        enemySpawn.randomSpawn = false;  // Default to false
                    }

                    level.enemies.push_back(enemySpawn);
                }
            } else {
                std::cout << "[GameConfigLoader] Level " << level.levelNumber 
                          << " has no enemies array" << std::endl;
            }

            _config.levels.push_back(level);
            std::cout << "[GameConfigLoader] Parsed level " << level.levelNumber 
                      << ": " << level.name << " with " << level.enemies.size() 
                      << " enemies" << std::endl;
        }

        std::cout << "[GameConfigLoader] Successfully parsed " << _config.levels.size() 
                  << " level(s)" << std::endl;
        return true;
    }

    bool GameConfigLoader::parseSystems(const nlohmann::json& json) {
        if (json.contains("systems")) {
            _config.systems = json["systems"];
            return true;
        }
        return false;
    }

    bool GameConfigLoader::parseResources(const nlohmann::json& json) {
        if (json.contains("resources")) {
            _config.resources = json["resources"];
            return true;
        }
        return false;
    }

    bool GameConfigLoader::parseBullet(const nlohmann::json& json) {
        if (json.contains("bullet")) {
            _config.bullet = json["bullet"];
        }
        if (json.contains("chargedBullet")) {
            _config.chargedBullet = json["chargedBullet"];
        }
        if (json.contains("enemyBullet")) {
            _config.enemyBullet = json["enemyBullet"];
        }
        return json.contains("bullet"); // Au moins bullet doit exister
    }

    bool GameConfigLoader::validateConfig() const {
        // Validation de base
        if (_config.name.empty()) {
            return false;
        }

        if (_config.window.width <= 0 || _config.window.height <= 0) {
            return false;
        }

        return true;
    }

    const GameConfig &GameConfigLoader::getConfig() const {
        return _config;
    }

    bool GameConfigLoader::isValid() const {
        return _isValid;
    }
}
