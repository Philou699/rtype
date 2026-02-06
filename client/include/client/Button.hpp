/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Button class for menu interface
*/

#pragma once
#include <SFML/Graphics.hpp>
#include <functional>

namespace client {
    class Button {
    public:
        Button(
            const sf::String& label,
            sf::Font& font,
            unsigned int charSize,
            sf::Vector2f position,
            sf::Vector2f size,
            sf::Color normalColor = sf::Color(60, 60, 60),
            sf::Color hoverColor  = sf::Color(100, 100, 100)
        );

        void update(const sf::RenderWindow& window, float dt);
        void draw(sf::RenderWindow& window);

        bool isHovered(const sf::RenderWindow& window) const;
        bool isClicked(const sf::RenderWindow& window) const;

        void setCallback(std::function<void()> callback);
        void setEnabled(bool enabled);
        bool isEnabled() const { return _enabled; }

    private:
        sf::RectangleShape background;
        sf::Text text;

        sf::Color normalColor;
        sf::Color hoverColor;

        float scaleNormal = 1.0f;
        float scaleHover  = 1.05f;  // Réduction pour un effet plus subtil

        bool hovered = false;
        bool pressed = false;
        bool _enabled = true;

        std::function<void()> onClick;

        // Animation interne
        float currentScale = 1.0f;
        float animationSpeed = 6.f;  // Vitesse plus douce
    };
}
