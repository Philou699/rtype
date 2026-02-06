/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Pong Lobby State Implementation
*/

#include "client/PongLobbyState.hpp"
#include <iostream>

namespace client {

    PongLobbyState::PongLobbyState(Renderer& renderer, WindowManager& windowManager, NetworkManager& networkManager)
        : _renderer(renderer), _windowManager(windowManager), _networkManager(networkManager) {

        _font.loadFromFile("assets/fonts/font.ttf");

        // Setup Title
        _titleText.setFont(_font);
        _titleText.setString("PONG LOBBY - WAITING FOR PLAYERS");
        _titleText.setCharacterSize(32);
        _titleText.setFillColor(sf::Color::Cyan);

        // Setup Status Text
        _statusText.setFont(_font);
        _statusText.setCharacterSize(24);
        _statusText.setFillColor(sf::Color::Yellow);

        // Setup Info Text
        _infoText.setFont(_font);
        _infoText.setString("PONG requires exactly 2 players - Both must be READY");
        _infoText.setCharacterSize(20);
        _infoText.setFillColor(sf::Color::White);
    }

    void PongLobbyState::enter(entt::registry& registry) {
        std::cout << "[PongLobby] Entering PongLobbyState" << std::endl;
        
        // Setup Network callback for game start
        std::cout << "[PongLobby] Setting up network callbacks" << std::endl;
        _networkManager.onStartGame = [this]() {
            if (onLaunch) {
                onLaunch();
            }
        };

        // Setup Network callback for ready state updates
        _networkManager.onReadyUpdate = [this](uint32_t clientId, bool ready) {
            if (clientId == _networkManager.getClientId()) {
                _isReady = ready;
                std::cout << "[PongLobby] Our ready state was updated by server to: "
                          << (ready ? "READY" : "NOT READY") << std::endl;
                _needsButtonRefresh = true;
            }
        };

        std::cout << "[PongLobby] Clearing registry" << std::endl;
        registry.clear();

        std::cout << "[PongLobby] Syncing ready state" << std::endl;
        // Sync ready state with server's view
        auto readyStates = _networkManager.getPlayerReadyList();
        auto myId = _networkManager.getClientId();
        if (readyStates.count(myId) > 0) {
            _isReady = readyStates.at(myId);
        } else {
            _isReady = false;
        }
        std::cout << "[PongLobby] Initial ready state synced: " << (_isReady ? "READY" : "NOT READY") << std::endl;

        // Reset click delay timer
        std::cout << "[PongLobby] Resetting click delay timer" << std::endl;
        _clickDelayTimer = CLICK_DELAY;

        std::cout << "[PongLobby] Creating buttons" << std::endl;
        createButtons();
        std::cout << "[PongLobby] Buttons created successfully" << std::endl;

        // Center title
        std::cout << "[PongLobby] Centering title" << std::endl;
        auto windowSize = _windowManager.getSize();
        std::cout << "[PongLobby] Window size: " << windowSize.x << "x" << windowSize.y << std::endl;
        sf::FloatRect textRect = _titleText.getLocalBounds();
        _titleText.setOrigin(textRect.width / 2.0f, textRect.height / 2.0f);
        _titleText.setPosition(windowSize.x / 2.0f, 100.0f);
        std::cout << "[PongLobby] Title centered" << std::endl;

        // Center info text
        std::cout << "[PongLobby] Centering info text" << std::endl;
        sf::FloatRect infoRect = _infoText.getLocalBounds();
        _infoText.setOrigin(infoRect.width / 2.0f, infoRect.height / 2.0f);
        _infoText.setPosition(windowSize.x / 2.0f, 150.0f);
        std::cout << "[PongLobby] Info text centered" << std::endl;

        std::cout << "[PongLobby] Updating player list" << std::endl;
        updatePlayerList();
        std::cout << "[PongLobby] PongLobbyState entered successfully" << std::endl;
    }

    void PongLobbyState::exit(entt::registry& registry) {
        // Clear NetworkManager callbacks to avoid accessing destroyed PongLobbyState
        _networkManager.onStartGame = nullptr;
        _networkManager.onReadyUpdate = nullptr;
        _buttons.clear();
    }

    void PongLobbyState::update(entt::registry& registry, float deltaTime) {
        std::cout << "[PongLobby] update() called, deltaTime=" << deltaTime << std::endl;
        
        // Update click delay timer
        if (_clickDelayTimer > 0.0f) {
            _clickDelayTimer -= deltaTime;
        }

        // Refresh buttons if needed
        if (_needsButtonRefresh) {
            std::cout << "[PongLobby] Refreshing buttons" << std::endl;
            createButtons();
            _needsButtonRefresh = false;
        }

        // Update player list
        std::cout << "[PongLobby] Updating player list" << std::endl;
        updatePlayerList();
        std::cout << "[PongLobby] Player list updated" << std::endl;

        // Update status text based on player count
        std::cout << "[PongLobby] Updating status text" << std::endl;
        auto playerList = _networkManager.getPlayerList();
        size_t playerCount = playerList.size();
        std::cout << "[PongLobby] Player count: " << playerCount << std::endl;
        
        if (playerCount < 2) {
            _statusText.setString("Waiting for players... (" + std::to_string(playerCount) + "/2)");
            _statusText.setFillColor(sf::Color::Yellow);
        } else if (playerCount == 2) {
            // Check if both players are ready
            auto readyStates = _networkManager.getPlayerReadyList();
            bool allReady = true;
            for (const auto& player : playerList) {
                if (readyStates.count(player.first) == 0 || !readyStates.at(player.first)) {
                    allReady = false;
                    break;
                }
            }
            if (allReady) {
                _statusText.setString("All players ready! Starting soon...");
                _statusText.setFillColor(sf::Color::Green);
            } else {
                _statusText.setString("Players ready - waiting for all to ready up");
                _statusText.setFillColor(sf::Color::Cyan);
            }
        } else {
            _statusText.setString("Too many players! (" + std::to_string(playerCount) + "/2)");
            _statusText.setFillColor(sf::Color::Red);
        }

        // Center status text
        std::cout << "[PongLobby] Centering status text" << std::endl;
        auto windowSize = _windowManager.getSize();
        sf::FloatRect statusRect = _statusText.getLocalBounds();
        _statusText.setOrigin(statusRect.width / 2.0f, statusRect.height / 2.0f);
        _statusText.setPosition(windowSize.x / 2.0f, 200.0f);
        std::cout << "[PongLobby] Status text centered" << std::endl;

        // Update buttons
        std::cout << "[PongLobby] Updating " << _buttons.size() << " buttons" << std::endl;
        for (size_t i = 0; i < _buttons.size(); ++i) {
            std::cout << "[PongLobby] Updating button " << i << std::endl;
            _buttons[i]->update(_windowManager.getWindow(), deltaTime);
        }
        std::cout << "[PongLobby] All buttons updated, update() completed" << std::endl;
    }

    engine::GameStateType PongLobbyState::getType() const {
        return engine::GameStateType::MENU;
    }

    void PongLobbyState::createButtons() {
        std::cout << "[PongLobby] createButtons() called" << std::endl;
        auto windowSize = _windowManager.getSize();
        float centerX = windowSize.x * 0.5f;
        float centerY = windowSize.y * 0.5f;

        std::cout << "[PongLobby] Clearing buttons" << std::endl;
        _buttons.clear();

        // Create Ready/Unready button (always visible)
        std::cout << "[PongLobby] Creating READY button" << std::endl;
        auto btnReady = std::make_unique<Button>(
            _isReady ? "UNREADY" : "READY", _font, 24,
            sf::Vector2f(centerX - 100, centerY + 100),
            sf::Vector2f(200, 60),
            _isReady ? sf::Color(100, 100, 0) : sf::Color(0, 100, 0),
            _isReady ? sf::Color(150, 150, 0) : sf::Color(0, 150, 0)
        );
        std::cout << "[PongLobby] Button object created, setting callback" << std::endl;
        btnReady->setCallback([this]() {
            if (_clickDelayTimer <= 0.0f) {
                _networkManager.sendReady(!_isReady);
                _isReady = !_isReady;
                std::cout << "[PongLobby] Sent ready state: " << (_isReady ? "READY" : "NOT READY") << std::endl;
                _needsButtonRefresh = true;
            }
        });
        std::cout << "[PongLobby] Adding button to list" << std::endl;
        _buttons.push_back(std::move(btnReady));
        std::cout << "[PongLobby] READY button added" << std::endl;

        // Create Back button
        std::cout << "[PongLobby] Creating BACK button" << std::endl;
        auto btnBack = std::make_unique<Button>(
            "BACK TO MENU", _font, 24,
            sf::Vector2f(centerX - 100, centerY + 180),
            sf::Vector2f(200, 60),
            sf::Color(100, 0, 0),
            sf::Color(150, 0, 0)
        );
        std::cout << "[PongLobby] BACK button created, setting callback" << std::endl;
        btnBack->setCallback([this]() {
            if (_clickDelayTimer <= 0.0f && onBack) {
                // Send unready before leaving
                if (_isReady) {
                    _networkManager.sendReady(false);
                }
                onBack();
            }
        });
        std::cout << "[PongLobby] Adding BACK button to list" << std::endl;
        _buttons.push_back(std::move(btnBack));
        std::cout << "[PongLobby] createButtons() completed" << std::endl;
    }

    void PongLobbyState::updatePlayerList() {
        std::cout << "[PongLobby] updatePlayerList() called" << std::endl;
        _playerNamesTexts.clear();

        auto playerList = _networkManager.getPlayerList();
        auto readyStates = _networkManager.getPlayerReadyList();
        auto windowSize = _windowManager.getSize();
        auto myId = _networkManager.getClientId();
        
        std::cout << "[PongLobby] Player list size: " << playerList.size() << std::endl;
        std::cout << "[PongLobby] My client ID: " << myId << std::endl;
        std::cout << "[PongLobby] Connected: " << (_networkManager.isConnected() ? "YES" : "NO") << std::endl;

        float startY = 280.0f;
        float offsetY = 40.0f;

        size_t index = 0;
        for (const auto& [clientId, playerName] : playerList) {
            sf::Text playerText;
            playerText.setFont(_font);
            
            // Display player name with ready status
            std::string displayName = playerName;
            if (clientId == myId) {
                displayName += " (You)";
            }
            
            bool isReady = readyStates.count(clientId) > 0 && readyStates.at(clientId);
            displayName += isReady ? " - READY" : " - NOT READY";
            
            playerText.setString(displayName);
            playerText.setCharacterSize(22);
            playerText.setFillColor(isReady ? sf::Color::Green : sf::Color::White);

            // Center each player name
            sf::FloatRect textRect = playerText.getLocalBounds();
            playerText.setOrigin(textRect.width / 2.0f, textRect.height / 2.0f);
            playerText.setPosition(windowSize.x / 2.0f, startY + index * offsetY);

            _playerNamesTexts.push_back(playerText);
            index++;
        }
    }

    void PongLobbyState::drawButtons(sf::RenderWindow& window) {
        std::cout << "[PongLobby] drawButtons() called" << std::endl;
        
        // Draw title
        std::cout << "[PongLobby] Drawing title" << std::endl;
        window.draw(_titleText);
        std::cout << "[PongLobby] Title drawn" << std::endl;
        
        // Draw info text
        std::cout << "[PongLobby] Drawing info text" << std::endl;
        window.draw(_infoText);
        std::cout << "[PongLobby] Info text drawn" << std::endl;
        
        // Draw status
        std::cout << "[PongLobby] Drawing status text" << std::endl;
        window.draw(_statusText);
        std::cout << "[PongLobby] Status text drawn" << std::endl;

        // Draw player list
        std::cout << "[PongLobby] Drawing " << _playerNamesTexts.size() << " player names" << std::endl;
        for (size_t i = 0; i < _playerNamesTexts.size(); ++i) {
            std::cout << "[PongLobby] Drawing player name " << i << std::endl;
            window.draw(_playerNamesTexts[i]);
        }
        std::cout << "[PongLobby] All player names drawn" << std::endl;

        // Draw buttons
        std::cout << "[PongLobby] Drawing " << _buttons.size() << " buttons" << std::endl;
        for (size_t i = 0; i < _buttons.size(); ++i) {
            std::cout << "[PongLobby] Drawing button " << i << std::endl;
            _buttons[i]->draw(window);
        }
        std::cout << "[PongLobby] drawButtons() completed" << std::endl;
    }

} // namespace client
