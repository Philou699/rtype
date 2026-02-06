/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** TextField implementation
*/

#include "client/TextField.hpp"
#include <iostream>

namespace client {

TextField::TextField(const sf::Font& font, unsigned int characterSize,
                     const sf::Vector2f& position, const sf::Vector2f& size,
                     const sf::Color& backgroundColor,
                     const sf::Color& textColor,
                     const sf::Color& borderColor)
    : _text("")
    , _focused(false)
    , _cursorBlinkTime(0.0f)
    , _showCursor(true)
    , _backgroundColor(backgroundColor)
    , _textColor(textColor)
    , _borderColor(borderColor)
    , _valid(true)
    , _font(&font)
    , _storedPosition(position)
    , _storedSize(size)
{
    _background.setPosition(position);
    _background.setSize(size);
    _background.setFillColor(_backgroundColor);
    _background.setOutlineColor(_borderColor);
    _background.setOutlineThickness(2.0f);

    _displayText.setFont(font);
    _displayText.setCharacterSize(characterSize);
    _displayText.setFillColor(_textColor);
    _displayText.setPosition(position.x + 10.0f, position.y + (size.y - characterSize) / 2.0f - 5.0f);

    _labelText.setFont(font);
    _labelText.setCharacterSize(characterSize - 4);
    _labelText.setFillColor(sf::Color(200, 200, 200));
    _labelText.setPosition(position.x + 10.0f, position.y - characterSize - 5.0f);
    
    updateDisplayText();
}

void TextField::handleEvent(const sf::Event& event) {
    // Safety check: don't process events if TextField is invalid or font is null
    if (!_valid || !_font) {
        return;
    }
    
    // Safety check: ensure background is valid before accessing it
    if (event.type == sf::Event::MouseButtonPressed) {
        // Additional check: verify font is still valid by checking if displayText has valid font
        if (!_displayText.getFont()) {
            _valid = false;
            return;
        }
        
        // Check if stored size is valid (non-zero) - use stored values to avoid SFML calls
        if (_storedSize.x <= 0.0f || _storedSize.y <= 0.0f) {
            _valid = false;
            return;
        }
        
        sf::Vector2f mousePos(static_cast<float>(event.mouseButton.x),
                              static_cast<float>(event.mouseButton.y));
        // Use stored position and size instead of calling SFML methods to avoid crashes
        sf::FloatRect bounds(_storedPosition.x, _storedPosition.y, _storedSize.x, _storedSize.y);
        _focused = bounds.contains(mousePos);
    } else if (event.type == sf::Event::TextEntered && _focused && _valid) {
        if (event.text.unicode == '\b') {
            // Backspace
            if (!_text.empty()) {
                _text.pop_back();
                updateDisplayText();
            }
        } else if (event.text.unicode == '\r' || event.text.unicode == '\n') {
            // Enter - unfocus
            _focused = false;
        } else if (event.text.unicode >= 32 && event.text.unicode < 127) {
            // Printable ASCII character
            _text += static_cast<char>(event.text.unicode);
            updateDisplayText();
        }
    } else if (event.type == sf::Event::KeyPressed && _focused) {
        if (event.key.code == sf::Keyboard::Escape) {
            _focused = false;
        }
    }
}

void TextField::update(float deltaTime) {
    if (!_valid) {
        return;
    }
    if (_focused) {
        _cursorBlinkTime += deltaTime;
        if (_cursorBlinkTime >= 0.5f) {
            _cursorBlinkTime = 0.0f;
            _showCursor = !_showCursor;
            updateDisplayText();
        }
    } else {
        _showCursor = false;
        _cursorBlinkTime = 0.0f;
        updateDisplayText();
    }

    // Update background color based on focus
    if (_focused) {
        _background.setOutlineColor(sf::Color(100, 200, 255));
        _background.setOutlineThickness(3.0f);
    } else {
        _background.setOutlineColor(_borderColor);
        _background.setOutlineThickness(2.0f);
    }
}

void TextField::draw(sf::RenderWindow& window) const {
    if (!_valid) {
        return;
    }
    window.draw(_background);

    // Draw text without cursor (cursor is handled in updateDisplayText)
    sf::Text textToDraw = _displayText;
    std::string displayStr = _text;
    if (_focused && _showCursor) {
        displayStr += "|";
    }
    textToDraw.setString(displayStr);
    window.draw(textToDraw);
}

void TextField::setPosition(const sf::Vector2f& position) {
    _storedPosition = position;
    _background.setPosition(position);
    sf::Vector2f size = _storedSize;
    _displayText.setPosition(position.x + 10.0f, position.y + (size.y - _displayText.getCharacterSize()) / 2.0f - 5.0f);
    _labelText.setPosition(position.x + 10.0f, position.y - _displayText.getCharacterSize() - 5.0f);
}

void TextField::setSize(const sf::Vector2f& size) {
    _storedSize = size;
    _background.setSize(size);
    sf::Vector2f position = _storedPosition;
    _displayText.setPosition(position.x + 10.0f, position.y + (size.y - _displayText.getCharacterSize()) / 2.0f - 5.0f);
}

void TextField::setText(const std::string& text) {
    _text = text;
    updateDisplayText();
}

void TextField::updateDisplayText() {
    // Don't add cursor here, it's handled in draw()
    _displayText.setString(_text);
}

} // namespace client

