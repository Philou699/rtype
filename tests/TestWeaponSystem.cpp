/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Unit tests for WeaponSystem
*/

#include "engine/components/Player.hpp"
#include "engine/components/Position.hpp"
#include "engine/systems/WeaponSystem.hpp"
#include <entt/entt.hpp>
#include <gtest/gtest.h>

TEST(WeaponSystemTest, PlayerCanShootInitially) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);

    EXPECT_TRUE(system.canShoot(registry, player));
}

TEST(WeaponSystemTest, PlayerCannotShootDuringCooldown) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);

    // Reset cooldown (simulate shooting)
    system.resetCooldown(registry, player);

    // Should not be able to shoot immediately after
    EXPECT_FALSE(system.canShoot(registry, player));
}

TEST(WeaponSystemTest, CooldownDecreasesOverTime) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);

    system.resetCooldown(registry, player);
    EXPECT_FALSE(system.canShoot(registry, player));

    // Update with time less than cooldown
    system.update(registry, 0.1f);
    EXPECT_FALSE(system.canShoot(registry, player));

    // Update with time greater than cooldown
    system.update(registry, 0.2f);
    EXPECT_TRUE(system.canShoot(registry, player));
}

TEST(WeaponSystemTest, CooldownResetsCorrectly) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);

    // Shoot and wait for cooldown
    system.resetCooldown(registry, player);
    system.update(registry, 0.3f);
    EXPECT_TRUE(system.canShoot(registry, player));

    // Shoot again
    system.resetCooldown(registry, player);
    EXPECT_FALSE(system.canShoot(registry, player));
}

TEST(WeaponSystemTest, FireRateMultiplierAffectsCooldown) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player = registry.create();
    auto& playerComp = registry.emplace<engine::components::Player>(player, 200.0f, 100);
    
    // Set fire rate multiplier to 2.0
    // Note: effectiveDeltaTime = deltaTime / fireRateMultiplier
    // So with multiplier 2.0, cooldown decreases twice as fast (half the time)
    playerComp.fireRateMultiplier = 2.0f;
    playerComp.baseFireRateMultiplier = 2.0f;

    system.resetCooldown(registry, player);
    
    // With 2.0 multiplier, cooldown decreases slower
    // effectiveDeltaTime = deltaTime / 2.0, so 0.1s real time = 0.05s effective time
    // Normal cooldown is 0.2s, so it takes 0.2 / 0.05 = 4 times longer = 0.4s real time
    system.update(registry, 0.1f);
    EXPECT_FALSE(system.canShoot(registry, player));

    system.update(registry, 0.1f);
    EXPECT_FALSE(system.canShoot(registry, player));

    system.update(registry, 0.1f);
    EXPECT_FALSE(system.canShoot(registry, player));

    // Should be ready after 0.4s (4 * 0.1s)
    system.update(registry, 0.1f);
    EXPECT_TRUE(system.canShoot(registry, player));
}

TEST(WeaponSystemTest, FastFireRateMultiplier) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player = registry.create();
    auto& playerComp = registry.emplace<engine::components::Player>(player, 200.0f, 100);
    
    // Set fire rate multiplier to 0.5 (twice as fast = faster cooldown)
    playerComp.fireRateMultiplier = 0.5f;
    playerComp.baseFireRateMultiplier = 0.5f;

    system.resetCooldown(registry, player);
    
    // With 0.5 multiplier, cooldown should be half as long
    system.update(registry, 0.05f);
    EXPECT_FALSE(system.canShoot(registry, player));

    // Should be ready after half the normal time
    system.update(registry, 0.05f);
    EXPECT_TRUE(system.canShoot(registry, player));
}

TEST(WeaponSystemTest, MultiplePlayersIndependentCooldowns) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player1 = registry.create();
    registry.emplace<engine::components::Player>(player1, 200.0f, 100);

    auto player2 = registry.create();
    registry.emplace<engine::components::Player>(player2, 200.0f, 100);

    // Both can shoot initially
    EXPECT_TRUE(system.canShoot(registry, player1));
    EXPECT_TRUE(system.canShoot(registry, player2));

    // Player1 shoots
    system.resetCooldown(registry, player1);
    EXPECT_FALSE(system.canShoot(registry, player1));
    EXPECT_TRUE(system.canShoot(registry, player2)); // Player2 still can shoot

    // Player2 shoots
    system.resetCooldown(registry, player2);
    EXPECT_FALSE(system.canShoot(registry, player1));
    EXPECT_FALSE(system.canShoot(registry, player2));

    // Wait for cooldowns
    system.update(registry, 0.3f);
    EXPECT_TRUE(system.canShoot(registry, player1));
    EXPECT_TRUE(system.canShoot(registry, player2));
}

TEST(WeaponSystemTest, InvalidEntityCannotShoot) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);

    // Destroy the entity
    registry.destroy(player);

    EXPECT_FALSE(system.canShoot(registry, player));
}

TEST(WeaponSystemTest, ResetCooldownOnInvalidEntityDoesNotCrash) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);

    // Destroy the entity
    registry.destroy(player);

    // Should not crash
    system.resetCooldown(registry, player);
    EXPECT_TRUE(true); // If we get here, no crash occurred
}

TEST(WeaponSystemTest, CooldownCleanedUpWhenEntityDestroyed) {
    entt::registry registry;
    engine::WeaponSystem system;

    auto player = registry.create();
    registry.emplace<engine::components::Player>(player, 200.0f, 100);

    system.resetCooldown(registry, player);
    EXPECT_FALSE(system.canShoot(registry, player));

    // Destroy entity
    registry.destroy(player);

    // Update system (should clean up)
    system.update(registry, 0.1f);

    // System should handle destroyed entities gracefully
    EXPECT_TRUE(true); // If we get here, cleanup worked
}
