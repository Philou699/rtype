/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Menu State - Background Implementation
*/

#include "client/MenuState.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Sprite.hpp"
#include <random>

namespace client {

void MenuState::createScrollingBackground(entt::registry& registry) {
    auto windowSize = _windowManager.getSize();
    float screenWidth = static_cast<float>(windowSize.x);
    float screenHeight = static_cast<float>(windowSize.y);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> posX(-50.0f, screenWidth + 50.0f);
    std::uniform_real_distribution<float> posY(-10.0f, screenHeight + 10.0f);
    std::uniform_int_distribution<int> size(1, 4);
    std::uniform_real_distribution<float> alpha(0.4f, 1.0f);

    int numStars = static_cast<int>(screenWidth * screenHeight / 4000.0f);
    numStars = std::max(150, std::min(400, numStars));

    for (int i = 0; i < numStars; ++i) {
        auto star = registry.create();
        float x = posX(gen);
        float y = posY(gen);
        int starSize = size(gen);
        float starAlpha = alpha(gen);
        registry.emplace<engine::components::Position>(star, x, y);
        auto& starSprite = registry.emplace<engine::components::Sprite>(star);
        starSprite.textureId = "__fallback__";
        starSprite.sourceRect = {0, 0, starSize, starSize};
        starSprite.setColor(255, 255, 255, static_cast<unsigned char>(starAlpha * 255));
        starSprite.layer = 0;
    }
}

} // namespace client

