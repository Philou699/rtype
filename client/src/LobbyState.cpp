/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Lobby State Implementation
*/

#include "client/LobbyState.hpp"
#include "engine/components/PlayerColor.hpp"
#include <iostream>

namespace client {

    LobbyState::LobbyState(Renderer& renderer, WindowManager& windowManager, NetworkManager& networkManager)
        : _renderer(renderer), _windowManager(windowManager), _networkManager(networkManager) {

        _font.loadFromFile("assets/fonts/font.ttf");

        // Setup Title
        _titleText.setFont(_font);
        _titleText.setString("LOBBY - CONNECTED PLAYERS");
        _titleText.setCharacterSize(32);
        _titleText.setFillColor(sf::Color::White);

        // Setup Player List
        // _playerNamesTexts will be populated in updatePlayerList()

        // Setup Color Selection Text
        _colorSelectText.setFont(_font);
        _colorSelectText.setString("SELECT YOUR SHIP COLOR:");
        _colorSelectText.setCharacterSize(28);
        _colorSelectText.setFillColor(sf::Color::Yellow);
    }

    void LobbyState::enter(entt::registry& registry) {
        // Setup Network callback for game start
        _networkManager.onStartGame = [this]() {
            if (onLaunch) {
                onLaunch();
            }
        };

        // Setup Network callback for ready state updates
        _networkManager.onReadyUpdate = [this](uint32_t clientId, bool ready) {
            // If this is our own ready state being updated by the server
            if (clientId == _networkManager.getClientId()) {
                _isReady = ready;
                std::cout << "[Lobby] Our ready state was updated by server to: "
                          << (ready ? "READY" : "NOT READY") << std::endl;
                // Mark that buttons need to be refreshed (defer actual creation to avoid crashes)
                _needsButtonRefresh = true;
            }
        };

        // Setup Network callback for color updates
        _networkManager.onColorUpdate = [this](uint32_t clientId, uint8_t colorIndex, bool success) {
            if (success) {
                _playerColors[clientId] = colorIndex;
                if (clientId == _networkManager.getClientId()) {
                    _selectedColorIndex = colorIndex;
                }
                std::cout << "[Lobby] Player " << clientId << " selected color " << (int)colorIndex << std::endl;
                // Mark that buttons need to be refreshed (defer actual creation to avoid crashes)
                _needsColorButtonRefresh = true;
            } else {
                std::cout << "[Lobby] Color " << (int)colorIndex << " was rejected (already taken)" << std::endl;
                if (clientId == _networkManager.getClientId()) {
                    _selectedColorIndex = 255; // Try to assign another one
                    _needsColorButtonRefresh = true;
                }
            }
        };

        registry.clear();

        // Pull existing colors from NetworkManager
        _playerColors = _networkManager.getPlayerColors();
        auto myId = _networkManager.getClientId();
        if (_playerColors.count(myId) > 0) {
            _selectedColorIndex = _playerColors[myId];
        }

        // Sync ready state with server's view
        auto readyStates = _networkManager.getPlayerReadyList();
        if (readyStates.count(myId) > 0) {
            _isReady = readyStates.at(myId);
        } else {
            _isReady = false;
        }
        std::cout << "[Lobby] Initial ready state synced: " << (_isReady ? "READY" : "NOT READY") << std::endl;

        // Reset click delay timer to prevent accidental clicks from previous state
        _clickDelayTimer = CLICK_DELAY;

        createButtons();
        createColorButtons();

        // Center title
        auto windowSize = _windowManager.getSize();
        sf::FloatRect textRect = _titleText.getLocalBounds();
        _titleText.setOrigin(textRect.left + textRect.width/2.0f, textRect.top + textRect.height/2.0f);
        _titleText.setPosition(windowSize.x / 2.0f, 50.0f);

        // Position player list (start position)
        // _playerNamesTexts will be positioned relative to this

        // Position color selection text
        sf::FloatRect colorTextRect = _colorSelectText.getLocalBounds();
        _colorSelectText.setOrigin(colorTextRect.left + colorTextRect.width/2.0f, colorTextRect.top + colorTextRect.height/2.0f);
        _colorSelectText.setPosition(windowSize.x / 2.0f, 350.0f);
    }

    void LobbyState::exit(entt::registry& registry) {
        _networkManager.onStartGame = nullptr;
        _networkManager.onColorUpdate = nullptr;
        _networkManager.onReadyUpdate = nullptr;
        _buttons.clear();
        _colorButtons.clear();
        _playerNamesTexts.clear();
    }

    void LobbyState::update(entt::registry& registry, float deltaTime) {
        // Refresh buttons if needed (deferred from callbacks to avoid crashes)
        if (_needsButtonRefresh) {
            createButtons();
            _needsButtonRefresh = false;
        }
        if (_needsColorButtonRefresh) {
            createColorButtons();
            _needsColorButtonRefresh = false;
        }

        // Update click delay timer
        if (_clickDelayTimer > 0.0f) {
            _clickDelayTimer -= deltaTime;
            // Don't process button clicks during delay
            updatePlayerList();
            if (_selectedColorIndex == 255 && !_networkManager.getPlayerList().empty()) {
                assignDefaultColor();
            }
            updateColorDisplay();
            return;
        }

        for (auto& button : _buttons) {
            button->update(_windowManager.getWindow(), deltaTime);
        }

        for (auto& button : _colorButtons) {
            button->update(_windowManager.getWindow(), deltaTime);
        }

        updatePlayerList();

        // Automatic color assignment if none selected
        if (_selectedColorIndex == 255 && !_networkManager.getPlayerList().empty()) {
            assignDefaultColor();
        }

        updateColorDisplay();
    }

    engine::GameStateType LobbyState::getType() const {
        return engine::GameStateType::MENU; // Reusing MENU type for now, or add LOBBY type
    }

    void LobbyState::createButtons() {
        auto windowSize = _windowManager.getSize();
        float centerX = windowSize.x * 0.5f;
        float bottomY = windowSize.y - 100.0f;

        _buttons.clear();

        // Ready Button (main action)
        auto btnReady = std::make_unique<Button>(
            _isReady ? "NOT READY" : "READY", _font, 28,
            sf::Vector2f(centerX - 150, bottomY - 80),
            sf::Vector2f(300, 70),
            _isReady ? sf::Color(150, 0, 0) : sf::Color(0, 150, 0),
            _isReady ? sf::Color(200, 0, 0) : sf::Color(0, 200, 0)
        );
        btnReady->setCallback([this]() {
            _isReady = !_isReady;
            std::cout << "[Lobby] Ready button clicked, new state: "
                      << (_isReady ? "READY" : "NOT READY") << std::endl;
            _networkManager.sendReady(_isReady);
            createButtons(); // Refresh button text/color
        });
        _buttons.push_back(std::move(btnReady));

        // Back to Menu Button (does NOT disconnect from server)
        auto btnBackToMenu = std::make_unique<Button>(
            "BACK TO MENU", _font, 24,
            sf::Vector2f(centerX - 100, bottomY),
            sf::Vector2f(200, 60),
            sf::Color(100, 100, 100),
            sf::Color(150, 150, 150)
        );
        btnBackToMenu->setCallback([this]() {
            std::cout << "[Lobby] Back to menu button clicked (staying connected)" << std::endl;
            // Don't disconnect - just go back to menu while staying connected
            if (onDisconnect) {
                onDisconnect();
            }
        });
        _buttons.push_back(std::move(btnBackToMenu));
    }

    void LobbyState::updatePlayerList() {
        _playerNamesTexts.clear();
        auto players = _networkManager.getPlayerList();
        auto readyStates = _networkManager.getPlayerReadyList();

        // Use the same tints as in createColorButtons
        sf::Color colorTints[5] = {
            sf::Color(100, 150, 255),  // Blue Diamond
            sf::Color(180, 100, 255),  // Purple Crystal
            sf::Color(100, 255, 150),  // Green Emerald
            sf::Color(255, 100, 100),  // Red Ruby
            sf::Color(100, 100, 255)   // Blue Sapphire
        };

        if (players.empty()) {
            sf::Text waitText;
            waitText.setFont(_font);
            waitText.setString("Waiting for players...");
            waitText.setCharacterSize(24);
            waitText.setFillColor(sf::Color(150, 150, 150));
            waitText.setPosition(_windowManager.getSize().x / 2.0f - 100.0f, 150.0f);
            _playerNamesTexts.push_back(waitText);
        } else {
            float yPos = 150.0f;
            for (const auto& [id, name] : players) {
                bool isReady = (readyStates.find(id) != readyStates.end()) ? readyStates.at(id) : false;
                uint8_t colorIndex = (_playerColors.find(id) != _playerColors.end()) ? _playerColors.at(id) : 255;

                sf::Text nameText;
                nameText.setFont(_font);

                std::string displayName = (id == _networkManager.getClientId()) ? "Me (" + name + ")" : "Player " + std::to_string(id) + ": " + name;
                displayName += (isReady ? " [READY]" : " [NOT READY]");

                nameText.setString(displayName);
                nameText.setCharacterSize(24);

                // Apply player color if valid, else white
                if (colorIndex < 5) {
                    nameText.setFillColor(colorTints[colorIndex]);
                } else {
                    nameText.setFillColor(sf::Color::White);
                }

                nameText.setPosition(_windowManager.getSize().x / 2.0f - 200.0f, yPos);
                _playerNamesTexts.push_back(nameText);
                yPos += 30.0f;
            }
        }
    }

    void LobbyState::drawButtons(sf::RenderWindow& window) {
        window.draw(_titleText);
        for (auto& text : _playerNamesTexts) {
            window.draw(text);
        }
        window.draw(_colorSelectText);

        for (auto& button : _buttons) {
            button->draw(window);
        }

        for (auto& button : _colorButtons) {
            button->draw(window);
        }
    }

    void LobbyState::createColorButtons() {
        auto windowSize = _windowManager.getSize();
        float centerX = windowSize.x * 0.5f;
        float startY = 400.0f;
        float buttonWidth = 180.0f;
        float buttonHeight = 60.0f;
        float spacing = 10.0f;

        _colorButtons.clear();

        // Color names from PlayerColor component
        const char* colorNames[5] = {
            "Blue Diamond",
            "Purple Crystal",
            "Green Emerald",
            "Red Ruby",
            "Blue Sapphire"
        };

        // Color tints for buttons
        sf::Color colorTints[5] = {
            sf::Color(100, 150, 255),  // Blue Diamond
            sf::Color(180, 100, 255),  // Purple Crystal
            sf::Color(100, 255, 150),  // Green Emerald
            sf::Color(255, 100, 100),  // Red Ruby
            sf::Color(100, 100, 255)   // Blue Sapphire
        };

        // Create 5 color buttons in a row
        float totalWidth = (buttonWidth * 5) + (spacing * 4);
        float startX = centerX - (totalWidth / 2.0f);

        for (uint8_t i = 0; i < 5; i++) {
            float xPos = startX + (i * (buttonWidth + spacing));

            auto btnColor = std::make_unique<Button>(
                colorNames[i], _font, 18,
                sf::Vector2f(xPos, startY),
                sf::Vector2f(buttonWidth, buttonHeight),
                colorTints[i],
                colorTints[i] // No color change on hover
            );

            uint8_t colorIndex = i;

            // Check if color is taken by someone else
            bool isTaken = false;
            for (const auto& [clientId, color] : _playerColors) {
                if (color == colorIndex && clientId != _networkManager.getClientId()) {
                    isTaken = true;
                    break;
                }
            }

            if (isTaken) {
                btnColor->setEnabled(false);
            }

            // Highlight selected color (optional: could add visual indicator)
            btnColor->setCallback([this, colorIndex]() {
                // Double check if color is already taken
                for (const auto& [clientId, color] : _playerColors) {
                    if (color == colorIndex && clientId != _networkManager.getClientId()) {
                        std::cout << "[Lobby] Color " << (int)colorIndex << " is already taken!" << std::endl;
                        return;
                    }
                }

                _selectedColorIndex = colorIndex;
                _playerColors[_networkManager.getClientId()] = colorIndex;
                _networkManager.sendColorSelection(colorIndex);
                createColorButtons();
            });

            _colorButtons.push_back(std::move(btnColor));
        }
    }

    void LobbyState::assignDefaultColor() {
        if (_selectedColorIndex != 255) return;

        // Find first available color
        for (uint8_t i = 0; i < 5; i++) {
            bool available = true;
            for (const auto& [clientId, color] : _playerColors) {
                if (color == i && clientId != _networkManager.getClientId()) {
                    available = false;
                    break;
                }
            }

            if (available) {
                _selectedColorIndex = 254; // Mark as pending
                _networkManager.sendColorSelection(i);
                std::cout << "[Lobby] Requesting auto-assigned color " << (int)i << std::endl;
                return;
            }
        }
    }

    void LobbyState::updateColorDisplay() {
        // Update button colors to show which are taken
        // This could be enhanced with visual indicators
    }

} // namespace client
