#include "engine/components/Collision.hpp"
#include "engine/components/Position.hpp"
#include "engine/systems/CollisionSystem.hpp"
#include <gtest/gtest.h>

TEST(CollisionSystemTest, NoCollisionWhenFarApart) {
  engine::CollisionSystem system;

  engine::components::Position posA{0.0f, 0.0f};
  engine::components::Collision colA{10.0f, 10.0f};

  engine::components::Position posB{100.0f, 100.0f};
  engine::components::Collision colB{10.0f, 10.0f};

  EXPECT_FALSE(system.checkCollision(posA, colA, posB, colB));
}

TEST(CollisionSystemTest, CollisionWhenOverlapping) {
  engine::CollisionSystem system;

  engine::components::Position posA{0.0f, 0.0f};
  engine::components::Collision colA{10.0f, 10.0f};

  engine::components::Position posB{5.0f, 5.0f};
  engine::components::Collision colB{10.0f, 10.0f};

  EXPECT_TRUE(system.checkCollision(posA, colA, posB, colB));
}

TEST(CollisionSystemTest, CollisionTouchingEdges) {
  engine::CollisionSystem system;

  engine::components::Position posA{0.0f, 0.0f};
  engine::components::Collision colA{10.0f, 10.0f};

  // Exactly touching on X axis (should probably NOT collide depending on < vs
  // <=) The code uses < and > so touching is NOT collision. posA.x < posB.x +
  // colB.width  => 0 < 10 + 10 (True) posA.x + colA.width > posB.x  => 0 + 10 >
  // 10 (False) -> 10 is not > 10

  engine::components::Position posB{10.0f, 0.0f};
  engine::components::Collision colB{10.0f, 10.0f};

  EXPECT_FALSE(system.checkCollision(posA, colA, posB, colB));
}

TEST(CollisionSystemTest, CollisionInside) {
  engine::CollisionSystem system;

  engine::components::Position posA{0.0f, 0.0f};
  engine::components::Collision colA{20.0f, 20.0f};

  engine::components::Position posB{5.0f, 5.0f};
  engine::components::Collision colB{10.0f, 10.0f};

  EXPECT_TRUE(system.checkCollision(posA, colA, posB, colB));
}

#include "engine/components/Enemy.hpp"
#include "engine/components/Player.hpp"

TEST(CollisionSystemTest, PlayerEnemyCollision) {
  entt::registry registry;
  engine::CollisionSystem system;

  // Create Player
  auto player = registry.create();
  registry.emplace<engine::components::Position>(player, 0.0f, 0.0f);
  registry.emplace<engine::components::Collision>(player, 10.0f, 10.0f);
  registry.emplace<engine::components::Player>(player);

  // Create Enemy
  auto enemy = registry.create();
  registry.emplace<engine::components::Position>(enemy, 5.0f, 5.0f);
  registry.emplace<engine::components::Collision>(enemy, 10.0f, 10.0f);
  registry.emplace<engine::components::Enemy>(enemy);

  // Run update
  system.update(registry, 0.0f);

  // Check if enemy is marked for destruction
  auto entitiesToDestroy = system.getAndClearEntitiesToDestroy();
  bool enemyDestroyed = false;
  for (auto e : entitiesToDestroy) {
    if (e == enemy) {
      enemyDestroyed = true;
      break;
    }
  }
  EXPECT_TRUE(enemyDestroyed);

  // Check if player took damage
  const auto &playerComp = registry.get<engine::components::Player>(player);
  EXPECT_LT(playerComp.health, playerComp.maxHealth);
}

#include "engine/components/Bullet.hpp"

TEST(CollisionSystemTest, PlayerBulletCollision) {
  entt::registry registry;
  engine::CollisionSystem system;

  // Create Player
  auto player = registry.create();
  registry.emplace<engine::components::Position>(player, 0.0f, 0.0f);
  registry.emplace<engine::components::Collision>(player, 10.0f, 10.0f);
  registry.emplace<engine::components::Player>(player);

  // Create Enemy Bullet
  auto bullet = registry.create();
  registry.emplace<engine::components::Position>(bullet, 5.0f, 5.0f);
  registry.emplace<engine::components::Collision>(bullet, 5.0f, 5.0f);
  // Bullet(damage, lifetime, ownerId, speed, isPlayerBullet)
  registry.emplace<engine::components::Bullet>(bullet, 10, 5.0f, 0, 100.0f,
                                               false);

  // Run update
  system.update(registry, 0.0f);

  // Check if bullet is marked for destruction
  auto entitiesToDestroy = system.getAndClearEntitiesToDestroy();
  bool bulletDestroyed = false;
  for (auto e : entitiesToDestroy) {
    if (e == bullet) {
      bulletDestroyed = true;
      break;
    }
  }
  EXPECT_TRUE(bulletDestroyed);

  // Check if player took damage
  const auto &playerComp = registry.get<engine::components::Player>(player);
  EXPECT_LT(playerComp.health, playerComp.maxHealth);
}
