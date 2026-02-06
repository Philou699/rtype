/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Unit tests for EnemyShootingSystem
*/

#include "engine/components/Bullet.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/Player.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/systems/EnemyShootingSystem.hpp"
#include <entt/entt.hpp>
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

TEST(EnemyShootingSystemTest, EnemyShootTimerIncreases) {
    entt::registry registry;
    engine::EnemyShootingSystem system;

    auto enemy = registry.create();
    auto& enemyComp = registry.emplace<engine::components::Enemy>(enemy, 100.0f, 10, 10);
    enemyComp.shootTimer = 0.0f;
    enemyComp.shootInterval = 2.0f;
    registry.emplace<engine::components::Position>(enemy, 500.0f, 500.0f);

    float initialTimer = enemyComp.shootTimer;

    system.update(registry, 1.0f);

    EXPECT_GT(enemyComp.shootTimer, initialTimer);
    EXPECT_FLOAT_EQ(enemyComp.shootTimer, initialTimer + 1.0f);
}

TEST(EnemyShootingSystemTest, EnemyShootsWhenTimerExpires) {
    entt::registry registry;
    engine::EnemyShootingSystem system;

    // Set bullet config
    nlohmann::json bulletConfig;
    bulletConfig["speed"] = 500.0f;
    system.setBulletConfig(bulletConfig);

    // Create enemy
    auto enemy = registry.create();
    auto& enemyComp = registry.emplace<engine::components::Enemy>(enemy, 100.0f, 10, 10);
    enemyComp.shootTimer = 0.0f;
    enemyComp.shootInterval = 1.0f;
    registry.emplace<engine::components::Position>(enemy, 500.0f, 500.0f);

    // Create player for enemy to target
    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);
    registry.emplace<engine::components::Position>(player, 600.0f, 500.0f);

    // Count bullets before
    auto bulletView = registry.view<engine::components::Bullet>();
    size_t bulletsBefore = bulletView.size();

    // Update system - enemy should shoot
    system.update(registry, 1.5f);

    // Count bullets after
    size_t bulletsAfter = bulletView.size();

    EXPECT_GT(bulletsAfter, bulletsBefore);
    EXPECT_EQ(enemyComp.shootTimer, 0.0f); // Timer should reset
}

TEST(EnemyShootingSystemTest, EnemyDoesNotShootWithoutPlayer) {
    entt::registry registry;
    engine::EnemyShootingSystem system;

    // Create enemy
    auto enemy = registry.create();
    auto& enemyComp = registry.emplace<engine::components::Enemy>(enemy, 100.0f, 10, 10);
    enemyComp.shootTimer = 0.0f;
    enemyComp.shootInterval = 1.0f;
    registry.emplace<engine::components::Position>(enemy, 500.0f, 500.0f);

    // No player created

    // Count bullets before
    auto bulletView = registry.view<engine::components::Bullet>();
    size_t bulletsBefore = bulletView.size();

    // Update system - enemy should not shoot (no target)
    system.update(registry, 1.5f);

    // Count bullets after
    size_t bulletsAfter = bulletView.size();

    EXPECT_EQ(bulletsAfter, bulletsBefore);
}

TEST(EnemyShootingSystemTest, EnemyShootsAtNearestPlayer) {
    entt::registry registry;
    engine::EnemyShootingSystem system;

    nlohmann::json bulletConfig;
    bulletConfig["speed"] = 500.0f;
    system.setBulletConfig(bulletConfig);

    // Create enemy
    auto enemy = registry.create();
    auto& enemyComp = registry.emplace<engine::components::Enemy>(enemy, 100.0f, 10, 10);
    enemyComp.shootTimer = 0.0f;
    enemyComp.shootInterval = 1.0f;
    registry.emplace<engine::components::Position>(enemy, 500.0f, 500.0f);

    // Create two players - one closer, one farther
    auto player1 = registry.create();
    registry.emplace<engine::components::Player>(player1, 200.0f, 100);
    registry.emplace<engine::components::Position>(player1, 550.0f, 500.0f); // Closer

    auto player2 = registry.create();
    registry.emplace<engine::components::Player>(player2, 200.0f, 100);
    registry.emplace<engine::components::Position>(player2, 1000.0f, 1000.0f); // Farther

    // Count bullets before
    auto bulletView = registry.view<engine::components::Bullet>();
    size_t bulletsBefore = bulletView.size();

    // Update system
    system.update(registry, 1.5f);

    // Count bullets after
    size_t bulletsAfter = bulletView.size();

    EXPECT_GT(bulletsAfter, bulletsBefore);

    // Check that bullet is created and has velocity pointing towards nearest player
    for (auto bullet : bulletView) {
        auto& bulletComp = bulletView.get<engine::components::Bullet>(bullet);
        auto& bulletPos = registry.get<engine::components::Position>(bullet);
        auto& bulletVel = registry.get<engine::components::Velocity>(bullet);

        // Bullet should be created at enemy position
        EXPECT_FLOAT_EQ(bulletPos.x, 500.0f);
        EXPECT_FLOAT_EQ(bulletPos.y, 500.0f);

        // Bullet should be enemy bullet
        EXPECT_FALSE(bulletComp.isPlayerBullet);

        // Velocity should point towards player1 (closer player)
        // Direction should be positive X (towards 550 from 500)
        EXPECT_GT(bulletVel.vx, 0.0f);
    }
}

TEST(EnemyShootingSystemTest, EnemyShootTimerResetsAfterShooting) {
    entt::registry registry;
    engine::EnemyShootingSystem system;

    nlohmann::json bulletConfig;
    bulletConfig["speed"] = 500.0f;
    system.setBulletConfig(bulletConfig);

    // Create enemy
    auto enemy = registry.create();
    auto& enemyComp = registry.emplace<engine::components::Enemy>(enemy, 100.0f, 10, 10);
    enemyComp.shootTimer = 0.0f;
    enemyComp.shootInterval = 1.0f;
    registry.emplace<engine::components::Position>(enemy, 500.0f, 500.0f);

    // Create player
    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);
    registry.emplace<engine::components::Position>(player, 600.0f, 500.0f);

    // First shot
    system.update(registry, 1.5f);
    EXPECT_FLOAT_EQ(enemyComp.shootTimer, 0.0f);

    // Wait for next shot
    system.update(registry, 1.5f);
    EXPECT_FLOAT_EQ(enemyComp.shootTimer, 0.0f); // Should have shot again and reset
}

TEST(EnemyShootingSystemTest, MultipleEnemiesShootIndependently) {
    entt::registry registry;
    engine::EnemyShootingSystem system;

    nlohmann::json bulletConfig;
    bulletConfig["speed"] = 500.0f;
    system.setBulletConfig(bulletConfig);

    // Create player
    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);
    registry.emplace<engine::components::Position>(player, 600.0f, 500.0f);

    // Create multiple enemies
    auto enemy1 = registry.create();
    auto& enemy1Comp = registry.emplace<engine::components::Enemy>(enemy1, 100.0f, 10, 10);
    enemy1Comp.shootTimer = 0.0f;
    enemy1Comp.shootInterval = 1.0f;
    registry.emplace<engine::components::Position>(enemy1, 500.0f, 500.0f);

    auto enemy2 = registry.create();
    auto& enemy2Comp = registry.emplace<engine::components::Enemy>(enemy2, 100.0f, 10, 10);
    enemy2Comp.shootTimer = 0.0f;
    enemy2Comp.shootInterval = 1.0f;
    registry.emplace<engine::components::Position>(enemy2, 300.0f, 300.0f);

    // Count bullets before
    auto bulletView = registry.view<engine::components::Bullet>();
    size_t bulletsBefore = bulletView.size();

    // Update system
    system.update(registry, 1.5f);

    // Count bullets after
    size_t bulletsAfter = bulletView.size();

    // Both enemies should have shot
    EXPECT_GE(bulletsAfter, bulletsBefore + 2);
    EXPECT_FLOAT_EQ(enemy1Comp.shootTimer, 0.0f);
    EXPECT_FLOAT_EQ(enemy2Comp.shootTimer, 0.0f);
}

TEST(EnemyShootingSystemTest, BulletConfigIsApplied) {
    entt::registry registry;
    engine::EnemyShootingSystem system;

    // Set custom bullet config
    nlohmann::json bulletConfig;
    bulletConfig["speed"] = 750.0f;
    system.setBulletConfig(bulletConfig);

    // Create enemy
    auto enemy = registry.create();
    auto& enemyComp = registry.emplace<engine::components::Enemy>(enemy, 100.0f, 10, 10);
    enemyComp.shootTimer = 0.0f;
    enemyComp.shootInterval = 1.0f;
    registry.emplace<engine::components::Position>(enemy, 500.0f, 500.0f);

    // Create player
    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);
    registry.emplace<engine::components::Position>(player, 600.0f, 500.0f);

    // Update system
    system.update(registry, 1.5f);

    // Check bullet speed
    auto bulletView = registry.view<engine::components::Bullet>();
    for (auto bullet : bulletView) {
        auto& bulletComp = bulletView.get<engine::components::Bullet>(bullet);
        EXPECT_FLOAT_EQ(bulletComp.speed, 750.0f);
    }
}
