#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/systems/MovementSystem.hpp"
#include <entt/entt.hpp>
#include <gtest/gtest.h>

TEST(MovementSystemTest, UpdatesPosition) {
  entt::registry registry;
  engine::MovementSystem system;

  auto entity = registry.create();
  registry.emplace<engine::components::Position>(entity, 0.0f, 0.0f);
  registry.emplace<engine::components::Velocity>(entity, 10.0f, 20.0f);

  system.update(registry, 1.0f); // 1 second

  const auto &pos = registry.get<engine::components::Position>(entity);
  EXPECT_FLOAT_EQ(pos.x, 10.0f);
  EXPECT_FLOAT_EQ(pos.y, 20.0f);
}

TEST(MovementSystemTest, UpdatesPositionWithDeltaTime) {
  entt::registry registry;
  engine::MovementSystem system;

  auto entity = registry.create();
  registry.emplace<engine::components::Position>(entity, 0.0f, 0.0f);
  registry.emplace<engine::components::Velocity>(entity, 10.0f, 20.0f);

  system.update(registry, 0.5f); // 0.5 second

  const auto &pos = registry.get<engine::components::Position>(entity);
  EXPECT_FLOAT_EQ(pos.x, 5.0f);
  EXPECT_FLOAT_EQ(pos.y, 10.0f);
}
