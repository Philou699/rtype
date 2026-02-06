/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** CollisionSystem definition
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/components/Collision.hpp"
#include "engine/components/Position.hpp"
#include <entt/entt.hpp>
#include <vector>

namespace engine {

/**
 * @brief System responsible for handling collisions between entities
 */
class CollisionSystem : public ISystem {
public:
  CollisionSystem();
  ~CollisionSystem() override;

  void update(entt::registry &registry, float deltaTime) override;

  /**
   * @brief Get and clear the list of entities to destroy
   * @return Vector of entities that should be destroyed
   */
  std::vector<entt::entity> getAndClearEntitiesToDestroy();

  /**
   * @brief Check if two entities are colliding (AABB)
   */
  bool checkCollision(const components::Position &posA,
                      const components::Collision &colA,
                      const components::Position &posB,
                      const components::Collision &colB);

private:
  /**
   * @brief Analyse les positions des bullets et des ennemis pour détecter les
   * collisions
   * @param registry Le registre d'entités
   * @param entitiesToDestroy Liste des entités à détruire
   */
  void checkBulletEnemyCollisions(entt::registry &registry,
                                  std::vector<entt::entity> &entitiesToDestroy);

  /**
   * @brief Vérifie les positions des ennemis et détruit ceux qui atteignent le
   * bord gauche
   * @param registry Le registre d'entités
   * @param entitiesToDestroy Liste des entités à détruire
   */
  void checkEnemyScreenBounds(entt::registry &registry,
                              std::vector<entt::entity> &entitiesToDestroy);

  /**
   * @brief Analyse les positions des joueurs et des ennemis pour détecter les
   * collisions
   * @param registry Le registre d'entités
   * @param entitiesToDestroy Liste des entités à détruire
   */
  void checkPlayerEnemyCollisions(entt::registry &registry,
                                  std::vector<entt::entity> &entitiesToDestroy);

  /**
   * @brief Analyse les positions des joueurs et des balles ennemies pour
   * détecter les collisions
   * @param registry Le registre d'entités
   * @param entitiesToDestroy Liste des entités à détruire
   */
  void
  checkPlayerBulletCollisions(entt::registry &registry,
                              std::vector<entt::entity> &entitiesToDestroy);

  /**
   * @brief Détruit les sprites des entités marquées
   * @param registry Le registre d'entités
   * @param entitiesToDestroy Liste des entités à détruire
   */
  void
  destroyMarkedEntities(entt::registry &registry,
                        const std::vector<entt::entity> &entitiesToDestroy);

  // Liste persistante des entités à détruire (pour que le serveur puisse les
  // récupérer)
  std::vector<entt::entity> _entitiesToDestroy;
};

} // namespace engine
