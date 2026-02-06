/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Button class implementation
*/

#include "client/Button.hpp"
#include "client/AudioManager.hpp"
#include <iostream>

namespace client {

    Button::Button(
        const sf::String& label,
        sf::Font& font,
        unsigned int charSize,
        sf::Vector2f position,
        sf::Vector2f size,
        sf::Color normalColor,
        sf::Color hoverColor
    ) : normalColor(normalColor), hoverColor(hoverColor)
    {
        background.setSize(size);
        background.setFillColor(normalColor);
        background.setPosition(position);
        
        // Centrer l'origine du fond pour l'animation de scale
        background.setOrigin(size.x / 2.0f, size.y / 2.0f);
        background.setPosition(position + size/2.0f);

        background.setOutlineThickness(2);
        background.setOutlineColor(sf::Color::Black);

        // Toujours utiliser la police fournie (même si elle est vide, SFML a une police par défaut intégrée)
        text.setFont(font);
        
        text.setString(label);
        text.setCharacterSize(charSize);
        text.setFillColor(sf::Color::White);

        // Centrer le texte dans le bouton
        sf::FloatRect textRect = text.getLocalBounds();
        text.setOrigin(textRect.left + textRect.width/2.0f,
                       textRect.top + textRect.height/2.0f);
        text.setPosition(position + size/2.0f);
    }

    void Button::update(const sf::RenderWindow& window, float dt) {
        if (!_enabled) {
            background.setFillColor(sf::Color(40, 40, 40, 150)); // Darker grayed out
            background.setOutlineColor(sf::Color(80, 80, 80));
            text.setFillColor(sf::Color(150, 150, 150));
            background.setScale(1.0f, 1.0f);
            text.setScale(1.0f, 1.0f);
            return;
        }

        bool wasHovered = hovered;
        hovered = isHovered(window);
        
        // Play hover sound when mouse enters button
        if (hovered && !wasHovered) {
            AudioManager::getInstance().playSound("select");
        }

        float targetScale = hovered ? scaleHover : scaleNormal;
        currentScale += (targetScale - currentScale) * dt * animationSpeed;

        // Appliquer le scale au background (déjà centré)
        background.setScale(currentScale, currentScale);
        
        // Pour le texte, on garde sa position centrée
        text.setScale(currentScale, currentScale);

        // Animation des couleurs
        background.setFillColor(hovered ? hoverColor : normalColor);
        background.setOutlineThickness(hovered ? 4 : 2);

        // Gestion clic
        if (hovered && sf::Mouse::isButtonPressed(sf::Mouse::Left)) {
            if (!pressed) {
                pressed = true;
            }
        } else {
            if (pressed && hovered && onClick) {
                AudioManager::getInstance().playSound("click"); // Play click sound
                onClick();  // callback
            }
            pressed = false;
        }
    }

    void Button::draw(sf::RenderWindow& window) {
        window.draw(background);
        window.draw(text);
    }

    bool Button::isHovered(const sf::RenderWindow& window) const {
        sf::Vector2i mousePos = sf::Mouse::getPosition(window);
        return background.getGlobalBounds().contains(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));
    }

    bool Button::isClicked(const sf::RenderWindow& window) const {
        return hovered && sf::Mouse::isButtonPressed(sf::Mouse::Left);
    }

    void Button::setCallback(std::function<void()> callback) {
        onClick = callback;
    }

    void Button::setEnabled(bool enabled) {
        _enabled = enabled;
        if (!_enabled) {
            hovered = false;
            pressed = false;
        }
    }

} // namespace client
