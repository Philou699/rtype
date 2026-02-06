/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay State - Background Implementation
*/

#include "client/GameplayState.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/components/Gameplay.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Sprite.hpp"
#include "engine/components/Velocity.hpp"
#include <iostream>
#include <random>

namespace client {

void GameplayState::createBackgroundFromConfig(entt::registry &registry) {
  engine::GameConfigLoader configLoader;
  if (!configLoader.loadFromFile("game_configs/rtype.json")) {
    std::cerr << "Failed to load game config for background" << std::endl;
    return;
  }

  const auto &config = configLoader.getConfig();

  for (const auto &entityConfig : config.entities) {
    if (entityConfig.type == "background" &&
        entityConfig.components.contains("background") &&
        entityConfig.components["background"].contains("type") &&
        entityConfig.components["background"]["type"].get<std::string>() ==
            "starfield") {

      const auto &bgConfig = entityConfig.components["background"];

      int starCount = bgConfig.contains("starCount")
                          ? bgConfig["starCount"].get<int>()
                          : 200;
      float scrollSpeed = bgConfig.contains("scrollSpeed")
                              ? bgConfig["scrollSpeed"].get<float>()
                              : 80.0f;

      _backgroundScrollSpeed = scrollSpeed;

      auto windowSize = _windowManager.getSize();
      float screenWidth = static_cast<float>(windowSize.x);
      float screenHeight = static_cast<float>(windowSize.y);

      std::random_device rd;
      std::mt19937 gen(rd());
      std::uniform_real_distribution<float> posX(-50.0f, screenWidth + 50.0f);
      std::uniform_real_distribution<float> posY(-10.0f, screenHeight + 10.0f);
      std::uniform_int_distribution<int> size(1, 4);
      std::uniform_real_distribution<float> alpha(0.4f, 1.0f);

      for (int i = 0; i < starCount; ++i) {
        auto star = registry.create();

        float x = posX(gen);
        float y = posY(gen);
        int starSize = size(gen);
        float starAlpha = alpha(gen);

        registry.emplace<engine::components::Position>(star, x, y);
        auto &starSprite = registry.emplace<engine::components::Sprite>(star);
        starSprite.textureId = "__fallback__";
        starSprite.sourceRect = {0, 0, starSize, starSize};
        starSprite.setColor(255, 255, 255,
                            static_cast<unsigned char>(starAlpha * 255));
        starSprite.layer = 0;
      }

      break;
    }
  }
}

void GameplayState::updateScrollingBackground(entt::registry &registry,
                                              float deltaTime) {
  auto starView =
      registry.view<engine::components::Position, engine::components::Sprite>();
  auto windowSize = _windowManager.getSize();

  static std::random_device rd;
  static std::mt19937 gen(rd());
  std::uniform_real_distribution<float> resetPosY(-10.0f, windowSize.y + 10.0f);

  for (auto entity : starView) {
    auto &position = starView.get<engine::components::Position>(entity);
    auto &sprite = starView.get<engine::components::Sprite>(entity);

    if (sprite.sourceRect.width <= 5 && sprite.sourceRect.height <= 5) {
      position.x -= _backgroundScrollSpeed * deltaTime;

      if (position.x < -50.0f) {
        position.x = windowSize.x + 20.0f;
        position.y = resetPosY(gen);
      }
    }
  }
}

} // namespace client

