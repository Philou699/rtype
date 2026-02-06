/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** GameFactory - Creates entities from game configuration
*/

#pragma once

#include "engine/Entity.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/World.hpp"
#include <nlohmann/json.hpp>

namespace engine {

/**
 * @brief GameFactory - Creates entities in the World from game configuration
 *
 * This class takes a parsed game configuration and creates all entities
 * with their components in the World's registry.
 */
class GameFactory {
public:
  /**
   * @brief Constructor
   * @param world Reference to the World where entities will be created
   */
  explicit GameFactory(World &world);
  ~GameFactory();

  /**
   * @brief Create all entities from a game configuration
   * @param config The game configuration to use
   * @return true if all entities were created successfully
   */
  bool createEntitiesFromConfig(const GameConfig &config);

  /**
   * @brief Create a single entity from JSON component data
   * @param entityConfig The entity configuration
   * @return The created entity, or invalid entity on failure
   */
  Entity createEntity(const GameConfig::EntityConfig &entityConfig);

private:
  World &_world;

  // Helper methods to create components from JSON
  void createPositionComponent(Entity entity, const nlohmann::json &json);
  void createVelocityComponent(Entity entity, const nlohmann::json &json);
  void createSpriteComponent(Entity entity, const nlohmann::json &json);
  void createPlayerComponent(Entity entity, const nlohmann::json &json);
  void createEnemyComponent(Entity entity, const nlohmann::json &json);
  void createBackgroundComponent(Entity entity, const nlohmann::json &json);
  void createTextComponent(Entity entity, const nlohmann::json &json);
  void createBulletComponent(Entity entity, const nlohmann::json &json);
  void createCollisionComponent(Entity entity, const nlohmann::json &json);
  void createPaddleComponent(Entity entity, const nlohmann::json &json);
  void createBallComponent(Entity entity, const nlohmann::json &json);

  /**
   * @brief Create star field entities for animated background
   * @param registry The ECS registry
   * @param screenWidth Screen width
   * @param screenHeight Screen height
   * @param starCount Number of stars to create
   * @param scrollSpeed Speed of star movement
   */
  void createStarField(entt::registry& registry, float screenWidth, float screenHeight,
                      int starCount, float scrollSpeed);
};
} // namespace engine
