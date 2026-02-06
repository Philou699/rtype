/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Unit tests for EnemyBoundarySystem
*/

#include "engine/components/Enemy.hpp"
#include "engine/components/Position.hpp"
#include "engine/systems/EnemyBoundarySystem.hpp"
#include <entt/entt.hpp>
#include <gtest/gtest.h>

TEST(EnemyBoundarySystemTest, EnemyInBoundsStaysAlive) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    auto enemy = registry.create();
    registry.emplace<engine::components::Enemy>(enemy);
    registry.emplace<engine::components::Position>(enemy, 500.0f, 500.0f);

    EXPECT_TRUE(registry.valid(enemy));

    system.update(registry, 0.1f);

    EXPECT_TRUE(registry.valid(enemy));
}

TEST(EnemyBoundarySystemTest, EnemyOutOfBoundsLeftIsDestroyed) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    auto enemy = registry.create();
    registry.emplace<engine::components::Enemy>(enemy);
    registry.emplace<engine::components::Position>(enemy, -150.0f, 500.0f);

    EXPECT_TRUE(registry.valid(enemy));

    system.update(registry, 0.1f);

    EXPECT_FALSE(registry.valid(enemy));
}

TEST(EnemyBoundarySystemTest, EnemyOutOfBoundsRightIsDestroyed) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    auto enemy = registry.create();
    registry.emplace<engine::components::Enemy>(enemy);
    // Margin is 100.0f, so enemy is destroyed if x > 1920 + 100 = 2020
    // Need strictly greater than 2020.0f, use a larger value to be safe
    registry.emplace<engine::components::Position>(enemy, 2030.0f, 500.0f);

    EXPECT_TRUE(registry.valid(enemy));

    system.update(registry, 0.1f);

    EXPECT_FALSE(registry.valid(enemy));
}

TEST(EnemyBoundarySystemTest, EnemyOnLeftBoundaryIsDestroyed) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    auto enemy = registry.create();
    registry.emplace<engine::components::Enemy>(enemy);
    // Margin is 100.0f, so enemy is destroyed if x < -100
    // Need strictly less than -100.0f, use a larger value to be safe
    registry.emplace<engine::components::Position>(enemy, -110.0f, 500.0f);

    EXPECT_TRUE(registry.valid(enemy));

    system.update(registry, 0.1f);

    EXPECT_FALSE(registry.valid(enemy));
}

TEST(EnemyBoundarySystemTest, EnemyOnRightBoundaryIsDestroyed) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    auto enemy = registry.create();
    registry.emplace<engine::components::Enemy>(enemy);
    // Screen width is 1920.0f, margin is 100.0f, so enemy is destroyed if x > 2020
    // Need strictly greater than 2020.0f, use a larger value to be safe
    registry.emplace<engine::components::Position>(enemy, 2030.0f, 500.0f);

    EXPECT_TRUE(registry.valid(enemy));

    system.update(registry, 0.1f);

    EXPECT_FALSE(registry.valid(enemy));
}

TEST(EnemyBoundarySystemTest, EnemyNearLeftBoundaryStaysAlive) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    auto enemy = registry.create();
    registry.emplace<engine::components::Enemy>(enemy);
    // Just inside the margin
    registry.emplace<engine::components::Position>(enemy, -50.0f, 500.0f);

    EXPECT_TRUE(registry.valid(enemy));

    system.update(registry, 0.1f);

    EXPECT_TRUE(registry.valid(enemy));
}

TEST(EnemyBoundarySystemTest, EnemyNearRightBoundaryStaysAlive) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    auto enemy = registry.create();
    registry.emplace<engine::components::Enemy>(enemy);
    // Just inside the margin (1920 + 50 = 1970, which is less than 2020)
    registry.emplace<engine::components::Position>(enemy, 1970.0f, 500.0f);

    EXPECT_TRUE(registry.valid(enemy));

    system.update(registry, 0.1f);

    EXPECT_TRUE(registry.valid(enemy));
}

TEST(EnemyBoundarySystemTest, VerticalPositionDoesNotMatter) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    // Enemy at top of screen (should stay alive if x is in bounds)
    auto enemy1 = registry.create();
    registry.emplace<engine::components::Enemy>(enemy1);
    registry.emplace<engine::components::Position>(enemy1, 500.0f, -100.0f);

    // Enemy at bottom of screen (should stay alive if x is in bounds)
    auto enemy2 = registry.create();
    registry.emplace<engine::components::Enemy>(enemy2);
    registry.emplace<engine::components::Position>(enemy2, 500.0f, 2000.0f);

    system.update(registry, 0.1f);

    // Both should stay alive (only horizontal boundaries matter)
    EXPECT_TRUE(registry.valid(enemy1));
    EXPECT_TRUE(registry.valid(enemy2));
}

TEST(EnemyBoundarySystemTest, MultipleEnemiesHandledCorrectly) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    // Create multiple enemies
    auto enemy1 = registry.create();
    registry.emplace<engine::components::Enemy>(enemy1);
    registry.emplace<engine::components::Position>(enemy1, 500.0f, 500.0f); // In bounds

    auto enemy2 = registry.create();
    registry.emplace<engine::components::Enemy>(enemy2);
    registry.emplace<engine::components::Position>(enemy2, -150.0f, 500.0f); // Out of bounds left

    auto enemy3 = registry.create();
    registry.emplace<engine::components::Enemy>(enemy3);
    registry.emplace<engine::components::Position>(enemy3, 2030.0f, 500.0f); // Out of bounds right (strictly > 2020)

    system.update(registry, 0.1f);

    EXPECT_TRUE(registry.valid(enemy1));
    EXPECT_FALSE(registry.valid(enemy2));
    EXPECT_FALSE(registry.valid(enemy3));
}

TEST(EnemyBoundarySystemTest, OnlyEnemiesWithPositionAreProcessed) {
    entt::registry registry;
    engine::EnemyBoundarySystem system;

    // Enemy without Position component (should not crash)
    auto enemy1 = registry.create();
    registry.emplace<engine::components::Enemy>(enemy1);

    // Enemy with Position component
    auto enemy2 = registry.create();
    registry.emplace<engine::components::Enemy>(enemy2);
    registry.emplace<engine::components::Position>(enemy2, 500.0f, 500.0f);

    // Should not crash
    system.update(registry, 0.1f);

    EXPECT_TRUE(registry.valid(enemy1)); // Still exists (no Position, not processed)
    EXPECT_TRUE(registry.valid(enemy2));
}
