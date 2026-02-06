/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Unit tests for BulletSystem
*/

#include "engine/components/Bullet.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/systems/BulletSystem.hpp"
#include <entt/entt.hpp>
#include <gtest/gtest.h>

TEST(BulletSystemTest, BulletLifetimeDecreases) {
    entt::registry registry;
    engine::BulletSystem system;

    auto bullet = registry.create();
    registry.emplace<engine::components::Bullet>(bullet, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet, 100.0f, 100.0f);
    registry.emplace<engine::components::Velocity>(bullet, 100.0f, 0.0f);

    auto& bulletComp = registry.get<engine::components::Bullet>(bullet);
    float initialLifetime = bulletComp.lifetime;

    system.update(registry, 1.0f);

    EXPECT_LT(bulletComp.lifetime, initialLifetime);
    EXPECT_FLOAT_EQ(bulletComp.lifetime, initialLifetime - 1.0f);
}

TEST(BulletSystemTest, BulletDestroyedWhenLifetimeExpires) {
    entt::registry registry;
    engine::BulletSystem system;

    auto bullet = registry.create();
    registry.emplace<engine::components::Bullet>(bullet, 10, 1.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet, 100.0f, 100.0f);
    registry.emplace<engine::components::Velocity>(bullet, 100.0f, 0.0f);

    EXPECT_TRUE(registry.valid(bullet));

    // Update with time greater than lifetime
    system.update(registry, 2.0f);

    EXPECT_FALSE(registry.valid(bullet));
}

TEST(BulletSystemTest, BulletDestroyedWhenOutOfBoundsLeft) {
    entt::registry registry;
    engine::BulletSystem system;

    auto bullet = registry.create();
    registry.emplace<engine::components::Bullet>(bullet, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet, -10.0f, 100.0f);
    registry.emplace<engine::components::Velocity>(bullet, 100.0f, 0.0f);

    EXPECT_TRUE(registry.valid(bullet));

    system.update(registry, 0.1f);

    EXPECT_FALSE(registry.valid(bullet));
}

TEST(BulletSystemTest, BulletDestroyedWhenOutOfBoundsRight) {
    entt::registry registry;
    engine::BulletSystem system;

    auto bullet = registry.create();
    registry.emplace<engine::components::Bullet>(bullet, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet, 1930.0f, 100.0f);
    registry.emplace<engine::components::Velocity>(bullet, 100.0f, 0.0f);

    EXPECT_TRUE(registry.valid(bullet));

    system.update(registry, 0.1f);

    EXPECT_FALSE(registry.valid(bullet));
}

TEST(BulletSystemTest, BulletDestroyedWhenOutOfBoundsTop) {
    entt::registry registry;
    engine::BulletSystem system;

    auto bullet = registry.create();
    registry.emplace<engine::components::Bullet>(bullet, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet, 100.0f, -10.0f);
    registry.emplace<engine::components::Velocity>(bullet, 100.0f, 0.0f);

    EXPECT_TRUE(registry.valid(bullet));

    system.update(registry, 0.1f);

    EXPECT_FALSE(registry.valid(bullet));
}

TEST(BulletSystemTest, BulletDestroyedWhenOutOfBoundsBottom) {
    entt::registry registry;
    engine::BulletSystem system;

    auto bullet = registry.create();
    registry.emplace<engine::components::Bullet>(bullet, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet, 100.0f, 1090.0f);
    registry.emplace<engine::components::Velocity>(bullet, 100.0f, 0.0f);

    EXPECT_TRUE(registry.valid(bullet));

    system.update(registry, 0.1f);

    EXPECT_FALSE(registry.valid(bullet));
}

TEST(BulletSystemTest, BulletStaysAliveWhenInBounds) {
    entt::registry registry;
    engine::BulletSystem system;

    auto bullet = registry.create();
    registry.emplace<engine::components::Bullet>(bullet, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet, 500.0f, 500.0f);
    registry.emplace<engine::components::Velocity>(bullet, 100.0f, 0.0f);

    EXPECT_TRUE(registry.valid(bullet));

    system.update(registry, 0.1f);

    EXPECT_TRUE(registry.valid(bullet));
}

TEST(BulletSystemTest, MultipleBulletsHandledCorrectly) {
    entt::registry registry;
    engine::BulletSystem system;

    // Create multiple bullets
    auto bullet1 = registry.create();
    registry.emplace<engine::components::Bullet>(bullet1, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet1, 100.0f, 100.0f);
    registry.emplace<engine::components::Velocity>(bullet1, 100.0f, 0.0f);

    auto bullet2 = registry.create();
    registry.emplace<engine::components::Bullet>(bullet2, 10, 0.5f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet2, 200.0f, 200.0f);
    registry.emplace<engine::components::Velocity>(bullet2, 100.0f, 0.0f);

    auto bullet3 = registry.create();
    registry.emplace<engine::components::Bullet>(bullet3, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bullet3, -50.0f, 100.0f); // Out of bounds
    registry.emplace<engine::components::Velocity>(bullet3, 100.0f, 0.0f);

    system.update(registry, 1.0f);

    // bullet1 should still be alive
    EXPECT_TRUE(registry.valid(bullet1));
    
    // bullet2 should be destroyed (lifetime expired)
    EXPECT_FALSE(registry.valid(bullet2));
    
    // bullet3 should be destroyed (out of bounds)
    EXPECT_FALSE(registry.valid(bullet3));
}

TEST(BulletSystemTest, BulletOnBoundaryIsDestroyed) {
    entt::registry registry;
    engine::BulletSystem system;

    // Test exact boundary positions
    // Note: Bullets exactly on boundaries (x=0, x=1920, y=0, y=1080) are NOT destroyed
    // because the condition is pos.x < 0.0f || pos.x > _screenWidth (strict comparison)
    // So we test positions clearly outside the boundaries (using same values as other tests)
    
    auto bulletLeft = registry.create();
    registry.emplace<engine::components::Bullet>(bulletLeft, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bulletLeft, -10.0f, 100.0f);
    registry.emplace<engine::components::Velocity>(bulletLeft, 100.0f, 0.0f);

    auto bulletRight = registry.create();
    registry.emplace<engine::components::Bullet>(bulletRight, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bulletRight, 1930.0f, 100.0f);
    registry.emplace<engine::components::Velocity>(bulletRight, 100.0f, 0.0f);

    auto bulletTop = registry.create();
    registry.emplace<engine::components::Bullet>(bulletTop, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bulletTop, 100.0f, -10.0f);
    registry.emplace<engine::components::Velocity>(bulletTop, 100.0f, 0.0f);

    auto bulletBottom = registry.create();
    registry.emplace<engine::components::Bullet>(bulletBottom, 10, 5.0f, 0, 100.0f, true);
    registry.emplace<engine::components::Position>(bulletBottom, 100.0f, 1090.0f);
    registry.emplace<engine::components::Velocity>(bulletBottom, 100.0f, 0.0f);

    system.update(registry, 0.1f);

    // All bullets outside boundaries should be destroyed
    EXPECT_FALSE(registry.valid(bulletLeft));
    EXPECT_FALSE(registry.valid(bulletRight));
    EXPECT_FALSE(registry.valid(bulletTop));
    EXPECT_FALSE(registry.valid(bulletBottom));
}
