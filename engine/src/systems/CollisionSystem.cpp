/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** CollisionSystem implementation
*/

#include "engine/systems/CollisionSystem.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/Player.hpp"

#include <iostream>
#include <vector>

namespace engine {

CollisionSystem::CollisionSystem() = default;

CollisionSystem::~CollisionSystem() = default;

void CollisionSystem::update(entt::registry &registry, float deltaTime) {
  // Vecteur temporaire pour stocker les entités à détruire pendant cette update
  std::vector<entt::entity> localEntitiesToDestroy;

  // 1. Analyser les positions des bullets et des ennemis pour détecter les
  // collisions
  checkBulletEnemyCollisions(registry, localEntitiesToDestroy);

  // 2. Vérifier les positions des ennemis par rapport aux bords de l'écran
  checkEnemyScreenBounds(registry, localEntitiesToDestroy);

  // 3. Analyser les positions des joueurs et des ennemis pour détecter les
  // collisions
  checkPlayerEnemyCollisions(registry, localEntitiesToDestroy);

  // 4. Analyser les positions des joueurs et des balles ennemies pour détecter
  // les collisions
  checkPlayerBulletCollisions(registry, localEntitiesToDestroy);

  // 5. Ajouter les entités à détruire à la liste persistante
  // (pour que le serveur puisse les récupérer et envoyer des messages
  // DESTROY_ENTITY)
  for (auto entity : localEntitiesToDestroy) {
    _entitiesToDestroy.push_back(entity);
  }
}

std::vector<entt::entity> CollisionSystem::getAndClearEntitiesToDestroy() {
  std::vector<entt::entity> result = std::move(_entitiesToDestroy);
  _entitiesToDestroy.clear();
  return result;
}

void CollisionSystem::checkBulletEnemyCollisions(
    entt::registry &registry, std::vector<entt::entity> &entitiesToDestroy) {
  // Obtenir toutes les bullets
  auto bulletView = registry.view<components::Bullet, components::Position,
                                  components::Collision>();
  // Obtenir tous les ennemis
  auto enemyView = registry.view<components::Enemy, components::Position,
                                 components::Collision>();

  // Pour chaque bullet
  for (auto bulletEntity : bulletView) {
    const auto &bullet = bulletView.get<components::Bullet>(bulletEntity);
    const auto &bulletPos = bulletView.get<components::Position>(bulletEntity);
    const auto &bulletCol = bulletView.get<components::Collision>(bulletEntity);

    // On ne vérifie que les bullets du joueur
    if (!bullet.isPlayerBullet) {
      continue;
    }

    // Pour chaque ennemi
    for (auto enemyEntity : enemyView) {
      const auto &enemyPos = enemyView.get<components::Position>(enemyEntity);
      const auto &enemyCol = enemyView.get<components::Collision>(enemyEntity);
      auto &enemy = enemyView.get<components::Enemy>(enemyEntity);

      // Vérifier si la bullet touche l'ennemi
      if (checkCollision(bulletPos, bulletCol, enemyPos, enemyCol)) {
        // Réduire la vie de l'ennemi
        enemy.health -= bullet.damage;

        // Marquer la bullet pour destruction
        bool bulletAlreadyMarked = false;
        for (const auto &e : entitiesToDestroy) {
          if (e == bulletEntity) {
            bulletAlreadyMarked = true;
            break;
          }
        }
        if (!bulletAlreadyMarked) {
          entitiesToDestroy.push_back(bulletEntity);
        }

        // Si l'ennemi n'a plus de vie, marquer pour destruction
        if (enemy.health <= 0) {
          bool enemyAlreadyMarked = false;
          for (const auto &e : entitiesToDestroy) {
            if (e == enemyEntity) {
              enemyAlreadyMarked = true;
              break;
            }
          }
          if (!enemyAlreadyMarked) {
            entitiesToDestroy.push_back(enemyEntity);
          }
        }

        // Sortir de la boucle des ennemis car cette bullet a déjà touché
        // quelque chose
        break;
      }
    }
  }
}

void CollisionSystem::checkEnemyScreenBounds(
    entt::registry &registry, std::vector<entt::entity> &entitiesToDestroy) {
  // Obtenir tous les ennemis avec position
  auto enemyView = registry.view<components::Enemy, components::Position>();

  // Position limite à gauche de l'écran (avec une petite marge)
  const float leftBoundary = -100.0f;

  // Pour chaque ennemi
  for (auto enemyEntity : enemyView) {
    const auto &enemyPos = enemyView.get<components::Position>(enemyEntity);

    // Vérifier si l'ennemi a atteint le bord gauche
    if (enemyPos.x < leftBoundary) {
      // Vérifier si pas déjà marqué
      bool enemyAlreadyMarked = false;
      for (const auto &e : entitiesToDestroy) {
        if (e == enemyEntity) {
          enemyAlreadyMarked = true;
          break;
        }
      }

      if (!enemyAlreadyMarked) {
        entitiesToDestroy.push_back(enemyEntity);
      }
    }
  }
}

void CollisionSystem::destroyMarkedEntities(
    entt::registry &registry,
    const std::vector<entt::entity> &entitiesToDestroy) {
  // Détruire toutes les entités marquées
  for (auto entity : entitiesToDestroy) {
    if (registry.valid(entity)) {
      registry.destroy(entity);
    }
  }
}

bool CollisionSystem::checkCollision(const components::Position &posA,
                                     const components::Collision &colA,
                                     const components::Position &posB,
                                     const components::Collision &colB) {
  // Collision AABB (Axis-Aligned Bounding Box)
  return (posA.x < posB.x + colB.width && posA.x + colA.width > posB.x &&
          posA.y < posB.y + colB.height && posA.y + colA.height > posB.y);
}

void CollisionSystem::checkPlayerEnemyCollisions(
    entt::registry &registry, std::vector<entt::entity> &entitiesToDestroy) {
  // Obtenir tous les joueurs
  auto playerView = registry.view<components::Player, components::Position,
                                  components::Collision>();
  // Obtenir tous les ennemis
  auto enemyView = registry.view<components::Enemy, components::Position,
                                 components::Collision>();

  // Pour chaque joueur
  for (auto playerEntity : playerView) {
    auto &player = playerView.get<components::Player>(playerEntity);
    const auto &playerPos = playerView.get<components::Position>(playerEntity);
    const auto &playerCol = playerView.get<components::Collision>(playerEntity);

    // Pour chaque ennemi
    for (auto enemyEntity : enemyView) {
      const auto &enemyPos = enemyView.get<components::Position>(enemyEntity);
      const auto &enemyCol = enemyView.get<components::Collision>(enemyEntity);

      // Vérifier si le joueur touche l'ennemi
      if (checkCollision(playerPos, playerCol, enemyPos, enemyCol)) {
        // Réduire la vie du joueur (par exemple 10 points de dégâts)
        player.health -= 10;

        // Gérer la mort du joueur si health <= 0
        if (player.health <= 0) {
          // Marquer le joueur pour destruction
          bool playerAlreadyMarked = false;
          for (const auto &e : entitiesToDestroy) {
            if (e == playerEntity) {
              playerAlreadyMarked = true;
              break;
            }
          }
          if (!playerAlreadyMarked) {
            entitiesToDestroy.push_back(playerEntity);
          }
        }

        // Marquer l'ennemi pour destruction
        bool enemyAlreadyMarked = false;
        for (const auto &e : entitiesToDestroy) {
          if (e == enemyEntity) {
            enemyAlreadyMarked = true;
            break;
          }
        }
        if (!enemyAlreadyMarked) {
          entitiesToDestroy.push_back(enemyEntity);
        }
      }
    }
  }
}

void CollisionSystem::checkPlayerBulletCollisions(
    entt::registry &registry, std::vector<entt::entity> &entitiesToDestroy) {
  // Obtenir tous les joueurs
  auto playerView = registry.view<components::Player, components::Position,
                                  components::Collision>();
  // Obtenir toutes les bullets
  auto bulletView = registry.view<components::Bullet, components::Position,
                                  components::Collision>();

  // Pour chaque bullet
  for (auto bulletEntity : bulletView) {
    const auto &bullet = bulletView.get<components::Bullet>(bulletEntity);
    const auto &bulletPos = bulletView.get<components::Position>(bulletEntity);
    const auto &bulletCol = bulletView.get<components::Collision>(bulletEntity);

    // On ne vérifie que les bullets ennemies
    if (bullet.isPlayerBullet) {
      continue;
    }

    // Pour chaque joueur
    for (auto playerEntity : playerView) {
      auto &player = playerView.get<components::Player>(playerEntity);
      const auto &playerPos =
          playerView.get<components::Position>(playerEntity);
      const auto &playerCol =
          playerView.get<components::Collision>(playerEntity);

      // Vérifier si la bullet touche le joueur
      if (checkCollision(bulletPos, bulletCol, playerPos, playerCol)) {
        // Réduire la vie du joueur
        player.health -= bullet.damage;
        std::cout << "[CollisionSystem] Player hit by bullet! Damage="
                  << bullet.damage << ", New Health=" << player.health
                  << std::endl;

        // Marquer la bullet pour destruction
        bool bulletAlreadyMarked = false;
        for (const auto &e : entitiesToDestroy) {
          if (e == bulletEntity) {
            bulletAlreadyMarked = true;
            break;
          }
        }
        if (!bulletAlreadyMarked) {
          entitiesToDestroy.push_back(bulletEntity);
        }

        // Si le joueur n'a plus de vie, marquer pour destruction
        if (player.health <= 0) {
          bool playerAlreadyMarked = false;
          for (const auto &e : entitiesToDestroy) {
            if (e == playerEntity) {
              playerAlreadyMarked = true;
              break;
            }
          }
          if (!playerAlreadyMarked) {
            entitiesToDestroy.push_back(playerEntity);
          }
        }

        // Sortir de la boucle des joueurs car cette bullet a déjà touché
        // quelque chose
        break;
      }
    }
  }
}

} // namespace engine
