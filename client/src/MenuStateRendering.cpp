/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Menu State - Rendering Implementation
*/

#include "client/MenuState.hpp"
#include <cmath>

namespace client {

void MenuState::drawButtons(sf::RenderWindow& window) {
    auto windowSize = _windowManager.getSize();
    float centerX = windowSize.x * 0.5f;
    float centerY = windowSize.y * 0.5f;

    switch (_currentScreen) {
        case MenuScreen::MAIN_MENU:
            break;

        case MenuScreen::HOST_LOBBY:
            if (_ipTextField) {
                sf::Text ipLabel;
                ipLabel.setFont(_font);
                ipLabel.setString("Adresse IP du serveur:");
                ipLabel.setCharacterSize(18);
                ipLabel.setFillColor(sf::Color(200, 200, 200));
                ipLabel.setPosition(centerX - 150, centerY - 150);
                window.draw(ipLabel);
                _ipTextField->draw(window);
            }

            if (_pseudoTextField) {
                sf::Text pseudoLabel;
                pseudoLabel.setFont(_font);
                pseudoLabel.setString("Pseudo:");
                pseudoLabel.setCharacterSize(18);
                pseudoLabel.setFillColor(sf::Color(200, 200, 200));
                pseudoLabel.setPosition(centerX - 150, centerY - 90);
                window.draw(pseudoLabel);
                _pseudoTextField->draw(window);
            }

            if (_lobbyNameTextField) {
                sf::Text lobbyNameLabel;
                lobbyNameLabel.setFont(_font);
                lobbyNameLabel.setString("Nom du lobby:");
                lobbyNameLabel.setCharacterSize(18);
                lobbyNameLabel.setFillColor(sf::Color(200, 200, 200));
                lobbyNameLabel.setPosition(centerX - 150, centerY - 30);
                window.draw(lobbyNameLabel);
                _lobbyNameTextField->draw(window);
            }
            break;

        case MenuScreen::JOIN_LOBBY:
            {
            if (_ipTextField) {
                sf::Text ipLabel;
                ipLabel.setFont(_font);
                ipLabel.setString("Adresse IP du serveur:");
                ipLabel.setCharacterSize(18);
                ipLabel.setFillColor(sf::Color(200, 200, 200));
                ipLabel.setPosition(centerX - 150, centerY - 230);
                window.draw(ipLabel);
                _ipTextField->draw(window);
            }

            if (_pseudoTextField) {
                sf::Text pseudoLabel;
                pseudoLabel.setFont(_font);
                pseudoLabel.setString("Pseudo:");
                pseudoLabel.setCharacterSize(18);
                pseudoLabel.setFillColor(sf::Color(200, 200, 200));
                pseudoLabel.setPosition(centerX - 150, centerY - 170);
                window.draw(pseudoLabel);
                _pseudoTextField->draw(window);
            }

            sf::Text listTitle;
            listTitle.setFont(_font);
            listTitle.setString("Lobbies publics disponibles:");
            listTitle.setCharacterSize(20);
            listTitle.setFillColor(sf::Color(200, 200, 200));
            listTitle.setPosition(centerX - 200, centerY - 30);
            window.draw(listTitle);

            for (auto& button : _lobbyListButtons) {
                button->draw(window);
            }

            if (_publicLobbies.empty()) {
                sf::Text noLobbies;
                noLobbies.setFont(_font);
                noLobbies.setString("Aucun lobby public disponible");
                noLobbies.setCharacterSize(18);
                noLobbies.setFillColor(sf::Color(150, 150, 150));
                noLobbies.setPosition(centerX - 150, centerY + 10);
                window.draw(noLobbies);
            }

            if (_lobbyCodeTextField) {
                sf::Text lobbyCodeLabel;
                lobbyCodeLabel.setFont(_font);
                lobbyCodeLabel.setString("Code du lobby (5 chiffres):");
                lobbyCodeLabel.setCharacterSize(18);
                lobbyCodeLabel.setFillColor(sf::Color(200, 200, 200));
                lobbyCodeLabel.setPosition(centerX - 150, centerY + 150);
                window.draw(lobbyCodeLabel);
                _lobbyCodeTextField->draw(window);
            }
            }
            break;

        case MenuScreen::PONG_CONNECT:
            {
                // Title for Pong connection screen
                sf::Text pongTitle;
                pongTitle.setFont(_font);
                pongTitle.setString("PONG - NETWORK PLAY");
                pongTitle.setCharacterSize(36);
                pongTitle.setFillColor(sf::Color(200, 100, 200));
                sf::FloatRect titleRect = pongTitle.getLocalBounds();
                pongTitle.setOrigin(titleRect.left + titleRect.width/2.0f, titleRect.top + titleRect.height/2.0f);
                pongTitle.setPosition(centerX, centerY - 180);
                window.draw(pongTitle);

                if (_ipTextField) {
                    sf::Text ipLabel;
                    ipLabel.setFont(_font);
                    ipLabel.setString("Adresse IP du serveur:");
                    ipLabel.setCharacterSize(18);
                    ipLabel.setFillColor(sf::Color(200, 200, 200));
                    ipLabel.setPosition(centerX - 150, centerY - 110);
                    window.draw(ipLabel);
                    _ipTextField->draw(window);
                }

                if (_pseudoTextField) {
                    sf::Text pseudoLabel;
                    pseudoLabel.setFont(_font);
                    pseudoLabel.setString("Pseudo:");
                    pseudoLabel.setCharacterSize(18);
                    pseudoLabel.setFillColor(sf::Color(200, 200, 200));
                    pseudoLabel.setPosition(centerX - 150, centerY - 30);
                    window.draw(pseudoLabel);
                    _pseudoTextField->draw(window);
                }
            }
            break;
    }

    for (auto& button : _buttons) {
        button->draw(window);
    }
    if (_currentScreen == MenuScreen::JOIN_LOBBY) {
        for (auto& button : _lobbyListButtons) {
            button->draw(window);
        }
    }

    for (const auto& letter : _titleLetters) {
        window.draw(letter);
    }

    if (_currentScreen == MenuScreen::HOST_LOBBY && !_currentLobbyCode.empty()) {
        auto windowSize = _windowManager.getSize();
        float centerX = windowSize.x * 0.5f;
        float centerY = windowSize.y * 0.5f;

        sf::RectangleShape codeBackground;
        codeBackground.setSize(sf::Vector2f(400, 120));
        codeBackground.setFillColor(sf::Color(20, 20, 40, 240));
        codeBackground.setOutlineColor(sf::Color(255, 255, 0));
        codeBackground.setOutlineThickness(3);
        sf::FloatRect bgRect = codeBackground.getLocalBounds();
        codeBackground.setOrigin(bgRect.left + bgRect.width/2.0f, bgRect.top + bgRect.height/2.0f);
        codeBackground.setPosition(centerX, centerY + 180);
        window.draw(codeBackground);

        sf::Text codeLabel;
        codeLabel.setFont(_font);
        codeLabel.setString("Code du lobby (partagez ce code):");
        codeLabel.setCharacterSize(18);
        codeLabel.setFillColor(sf::Color(200, 200, 200));
        sf::FloatRect labelRect = codeLabel.getLocalBounds();
        codeLabel.setOrigin(labelRect.left + labelRect.width/2.0f, labelRect.top + labelRect.height/2.0f);
        codeLabel.setPosition(centerX, centerY + 150);
        window.draw(codeLabel);

        sf::Text codeDisplay;
        codeDisplay.setFont(_font);
        codeDisplay.setString(_currentLobbyCode);
        codeDisplay.setCharacterSize(48);
        codeDisplay.setFillColor(sf::Color(255, 255, 0));
        codeDisplay.setStyle(sf::Text::Bold);
        sf::FloatRect codeRect = codeDisplay.getLocalBounds();
        codeDisplay.setOrigin(codeRect.left + codeRect.width/2.0f, codeRect.top + codeRect.height/2.0f);
        codeDisplay.setPosition(centerX, centerY + 190);
        window.draw(codeDisplay);
    }
}

void MenuState::createRainbowTitle() {
    _titleLetters.clear();
    const std::string title = "RTYPE";
    auto windowSize = _windowManager.getSize();

    const unsigned int fontSize = 100;
    const float letterSpacing = 60.0f;

    float totalWidth = (title.length() - 1) * letterSpacing;
    float startX = (windowSize.x - totalWidth) * 0.5f;
    float titleY = windowSize.y * 0.2f;

    for (size_t i = 0; i < title.length(); ++i) {
        sf::Text letter;
        letter.setFont(_font);
        letter.setString(title[i]);
        letter.setCharacterSize(fontSize);
        letter.setStyle(sf::Text::Bold);

        letter.setPosition(startX + i * letterSpacing, titleY);

        sf::FloatRect bounds = letter.getLocalBounds();
        letter.setOrigin(bounds.width * 0.5f, bounds.height * 0.5f);

        _titleLetters.push_back(letter);
    }
}

void MenuState::updateRainbowTitle(float deltaTime) {
    _rainbowTime += deltaTime * 2.0f;

    for (size_t i = 0; i < _titleLetters.size(); ++i) {
        float hue = std::fmod(_rainbowTime + i * 0.3f, 6.28f);

        float c = 1.0f;
        float x = c * (1.0f - std::abs(std::fmod(hue / 1.047f, 2.0f) - 1.0f));
        float m = 0.0f;

        float r, g, b;
        if (hue < 1.047f) {
            r = c; g = x; b = 0;
        } else if (hue < 2.094f) {
            r = x; g = c; b = 0;
        } else if (hue < 3.141f) {
            r = 0; g = c; b = x;
        } else if (hue < 4.188f) {
            r = 0; g = x; b = c;
        } else if (hue < 5.235f) {
            r = x; g = 0; b = c;
        } else {
            r = c; g = 0; b = x;
        }

        _titleLetters[i].setFillColor(sf::Color(
            static_cast<sf::Uint8>((r + m) * 255),
            static_cast<sf::Uint8>((g + m) * 255),
            static_cast<sf::Uint8>((b + m) * 255),
            255
        ));
    }
}

} // namespace client

