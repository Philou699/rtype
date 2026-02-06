/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** TextField - Simple text input field for SFML
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <string>

namespace client {

class TextField {
public:
    TextField(const sf::Font& font, unsigned int characterSize, 
              const sf::Vector2f& position, const sf::Vector2f& size,
              const sf::Color& backgroundColor = sf::Color(50, 50, 50),
              const sf::Color& textColor = sf::Color::White,
              const sf::Color& borderColor = sf::Color::White);

    void handleEvent(const sf::Event& event);
    void update(float deltaTime);
    void draw(sf::RenderWindow& window) const;

    std::string getText() const { return _text; }
    void setText(const std::string& text);
    void setPosition(const sf::Vector2f& position);
    void setSize(const sf::Vector2f& size);
    bool isFocused() const { return _focused; }
    void setFocused(bool focused) { _focused = focused; }
    bool isValid() const { return _valid; }
    void invalidate() { _valid = false; }

private:
    void updateDisplayText();

    sf::RectangleShape _background;
    sf::Text _displayText;
    sf::Text _labelText;
    std::string _text;
    bool _focused;
    float _cursorBlinkTime;
    bool _showCursor;
    sf::Color _backgroundColor;
    sf::Color _textColor;
    sf::Color _borderColor;
    std::string _label;
    bool _valid = true; // Flag to mark if TextField is still valid
    const sf::Font* _font = nullptr; // Store font pointer to check validity
    
    // Store position and size to avoid calling SFML methods that might crash
    sf::Vector2f _storedPosition;
    sf::Vector2f _storedSize;
};

} // namespace client

