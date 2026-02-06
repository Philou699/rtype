/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Unit tests for PowerUpSystem
*/

#include "engine/components/Collision.hpp"
#include "engine/components/Player.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/PowerUp.hpp"
#include "engine/systems/PowerUpSystem.hpp"
#include <entt/entt.hpp>
#include <gtest/gtest.h>

TEST(PowerUpSystemTest, PowerUpElapsedTimeIncreases) {
    entt::registry registry;
    engine::PowerUpSystem system;

    auto powerUp = registry.create();
    auto& powerUpComp = registry.emplace<engine::components::PowerUp>(powerUp);
    powerUpComp.elapsedTime = 0.0f;
    powerUpComp.lifetime = 10.0f;

    float initialTime = powerUpComp.elapsedTime;

    system.update(registry, 1.0f);

    EXPECT_FLOAT_EQ(powerUpComp.elapsedTime, initialTime + 1.0f);
}

TEST(PowerUpSystemTest, PowerUpExpiresAfterLifetime) {
    entt::registry registry;
    engine::PowerUpSystem system;

    auto powerUp = registry.create();
    auto& powerUpComp = registry.emplace<engine::components::PowerUp>(powerUp);
    powerUpComp.elapsedTime = 0.0f;
    powerUpComp.lifetime = 5.0f;
    registry.emplace<engine::components::Position>(powerUp, 500.0f, 500.0f);

    // Update until lifetime expires
    system.update(registry, 5.0f);

    auto expired = system.removeExpired(registry);
    EXPECT_EQ(expired.size(), 1);
    EXPECT_EQ(expired[0], powerUp);
}

TEST(PowerUpSystemTest, PowerUpExpiresWhenOffScreen) {
    entt::registry registry;
    engine::PowerUpSystem system;

    auto powerUp = registry.create();
    registry.emplace<engine::components::PowerUp>(powerUp);
    registry.emplace<engine::components::Position>(powerUp, -150.0f, 500.0f);

    auto expired = system.removeExpired(registry);
    EXPECT_EQ(expired.size(), 1);
    EXPECT_EQ(expired[0], powerUp);
}

TEST(PowerUpSystemTest, PowerUpStaysAliveWhenInBounds) {
    entt::registry registry;
    engine::PowerUpSystem system;

    auto powerUp = registry.create();
    auto& powerUpComp = registry.emplace<engine::components::PowerUp>(powerUp);
    powerUpComp.elapsedTime = 0.0f;
    powerUpComp.lifetime = 10.0f;
    registry.emplace<engine::components::Position>(powerUp, 500.0f, 500.0f);

    system.update(registry, 1.0f);

    auto expired = system.removeExpired(registry);
    EXPECT_EQ(expired.size(), 0);
}

TEST(PowerUpSystemTest, PowerUpCollectionDetected) {
    entt::registry registry;
    engine::PowerUpSystem system;

    bool collected = false;
    engine::components::PowerUp::Type collectedType;
    float collectedValue = 0.0f;

    system.onPowerUpCollected = [&](entt::entity player, engine::components::PowerUp::Type type, float value) {
        collected = true;
        collectedType = type;
        collectedValue = value;
    };

    // Create power-up
    auto powerUp = registry.create();
    auto& powerUpComp = registry.emplace<engine::components::PowerUp>(powerUp);
    powerUpComp.type = engine::components::PowerUp::Type::SPEED;
    powerUpComp.value = 50.0f;
    registry.emplace<engine::components::Position>(powerUp, 100.0f, 100.0f);
    registry.emplace<engine::components::Collision>(powerUp, 20.0f, 20.0f);

    // Create player at same position
    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);
    registry.emplace<engine::components::Position>(player, 100.0f, 100.0f);
    registry.emplace<engine::components::Collision>(player, 30.0f, 30.0f);

    auto collectedPowerUps = system.checkCollections(registry);

    EXPECT_TRUE(collected);
    EXPECT_EQ(collectedType, engine::components::PowerUp::Type::SPEED);
    EXPECT_FLOAT_EQ(collectedValue, 50.0f);
    EXPECT_EQ(collectedPowerUps.size(), 1);
    EXPECT_EQ(collectedPowerUps[0], powerUp);
}

TEST(PowerUpSystemTest, PowerUpNotCollectedWhenFarApart) {
    entt::registry registry;
    engine::PowerUpSystem system;

    bool collected = false;
    system.onPowerUpCollected = [&](entt::entity, engine::components::PowerUp::Type, float) {
        collected = true;
    };

    // Create power-up
    auto powerUp = registry.create();
    registry.emplace<engine::components::PowerUp>(powerUp);
    registry.emplace<engine::components::Position>(powerUp, 100.0f, 100.0f);
    registry.emplace<engine::components::Collision>(powerUp, 20.0f, 20.0f);

    // Create player far away
    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);
    registry.emplace<engine::components::Position>(player, 500.0f, 500.0f);
    registry.emplace<engine::components::Collision>(player, 30.0f, 30.0f);

    auto collectedPowerUps = system.checkCollections(registry);

    EXPECT_FALSE(collected);
    EXPECT_EQ(collectedPowerUps.size(), 0);
}

TEST(PowerUpSystemTest, SpeedBoostTimerDecreases) {
    entt::registry registry;
    engine::PowerUpSystem system;

    auto player = registry.create();
    auto& playerComp = registry.emplace<engine::components::Player>(player, 200.0f, 100);
    playerComp.speedBoostTimer = 5.0f;
    playerComp.baseSpeed = 200.0f;
    playerComp.speed = 300.0f; // Boosted speed

    system.updatePlayerBoostTimers(registry, 1.0f);

    EXPECT_FLOAT_EQ(playerComp.speedBoostTimer, 4.0f);
    EXPECT_FLOAT_EQ(playerComp.speed, 300.0f); // Still boosted
}

TEST(PowerUpSystemTest, SpeedBoostExpiresAndResets) {
    entt::registry registry;
    engine::PowerUpSystem system;

    auto player = registry.create();
    auto& playerComp = registry.emplace<engine::components::Player>(player, 200.0f, 100);
    playerComp.speedBoostTimer = 1.0f;
    playerComp.baseSpeed = 200.0f;
    playerComp.speed = 300.0f; // Boosted speed

    system.updatePlayerBoostTimers(registry, 1.5f);

    EXPECT_FLOAT_EQ(playerComp.speedBoostTimer, 0.0f);
    EXPECT_FLOAT_EQ(playerComp.speed, 200.0f); // Reset to base speed
}

TEST(PowerUpSystemTest, FireRateBoostTimerDecreases) {
    entt::registry registry;
    engine::PowerUpSystem system;

    auto player = registry.create();
    auto& playerComp = registry.emplace<engine::components::Player>(player, 200.0f, 100);
    playerComp.fireRateBoostTimer = 5.0f;
    playerComp.baseFireRateMultiplier = 1.0f;
    playerComp.fireRateMultiplier = 0.5f; // Boosted (faster)

    system.updatePlayerBoostTimers(registry, 1.0f);

    EXPECT_FLOAT_EQ(playerComp.fireRateBoostTimer, 4.0f);
    EXPECT_FLOAT_EQ(playerComp.fireRateMultiplier, 0.5f); // Still boosted
}

TEST(PowerUpSystemTest, FireRateBoostExpiresAndResets) {
    entt::registry registry;
    engine::PowerUpSystem system;

    auto player = registry.create();
    auto& playerComp = registry.emplace<engine::components::Player>(player, 200.0f, 100);
    playerComp.fireRateBoostTimer = 1.0f;
    playerComp.baseFireRateMultiplier = 1.0f;
    playerComp.fireRateMultiplier = 0.5f; // Boosted (faster)

    system.updatePlayerBoostTimers(registry, 1.5f);

    EXPECT_FLOAT_EQ(playerComp.fireRateBoostTimer, 0.0f);
    EXPECT_FLOAT_EQ(playerComp.fireRateMultiplier, 1.0f); // Reset to base
}

TEST(PowerUpSystemTest, MultiplePlayersWithBoosts) {
    entt::registry registry;
    engine::PowerUpSystem system;

    auto player1 = registry.create();
    auto& player1Comp = registry.emplace<engine::components::Player>(player1, 200.0f, 100);
    player1Comp.speedBoostTimer = 2.0f;
    player1Comp.baseSpeed = 200.0f;
    player1Comp.speed = 300.0f;

    auto player2 = registry.create();
    auto& player2Comp = registry.emplace<engine::components::Player>(player2, 200.0f, 100);
    player2Comp.fireRateBoostTimer = 3.0f;
    player2Comp.baseFireRateMultiplier = 1.0f;
    player2Comp.fireRateMultiplier = 0.5f;

    system.updatePlayerBoostTimers(registry, 1.0f);

    EXPECT_FLOAT_EQ(player1Comp.speedBoostTimer, 1.0f);
    EXPECT_FLOAT_EQ(player2Comp.fireRateBoostTimer, 2.0f);
}

TEST(PowerUpSystemTest, CollisionDetectionWorks) {
    entt::registry registry;
    engine::PowerUpSystem system;

    // Power-up at (100, 100) with size 20x20
    auto powerUp = registry.create();
    registry.emplace<engine::components::PowerUp>(powerUp);
    registry.emplace<engine::components::Position>(powerUp, 100.0f, 100.0f);
    registry.emplace<engine::components::Collision>(powerUp, 20.0f, 20.0f);

    // Player overlapping (should collide)
    auto player1 = registry.create();
    registry.emplace<engine::components::Player>(player1, 200.0f, 100);
    registry.emplace<engine::components::Position>(player1, 105.0f, 105.0f);
    registry.emplace<engine::components::Collision>(player1, 30.0f, 30.0f);

    // Player not overlapping (should not collide)
    auto player2 = registry.create();
    registry.emplace<engine::components::Player>(player2, 200.0f, 100);
    registry.emplace<engine::components::Position>(player2, 200.0f, 200.0f);
    registry.emplace<engine::components::Collision>(player2, 30.0f, 30.0f);

    auto collected = system.checkCollections(registry);

    EXPECT_EQ(collected.size(), 1);
    EXPECT_EQ(collected[0], powerUp);
}
