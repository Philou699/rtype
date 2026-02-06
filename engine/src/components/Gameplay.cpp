/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay components implementation
*/

#include "engine/components/Gameplay.hpp"

namespace engine::components {

Background::Background(float speed, bool repeating)
    : scrollSpeed(speed), isRepeating(repeating) {}

MenuEntity::MenuEntity(Type entityType) : type(entityType) {}

MenuButton::MenuButton(const sf::Vector2f &buttonSize) : size(buttonSize) {}

MenuText::MenuText(const std::string &text, int size)
    : content(text), fontSize(size) {}

Text::Text(const std::string &text, int size) : content(text), fontSize(size) {}

Text::Text(const std::string &text, const std::string &font, int size)
    : content(text), fontId(font), fontSize(size) {}

} // namespace engine::components
