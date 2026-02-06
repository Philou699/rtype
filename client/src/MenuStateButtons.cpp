/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Menu State - Button Creation Implementation
*/

#include "client/MenuState.hpp"
#include "client/Button.hpp"
#include "client/TextField.hpp"
#include <iostream>
#include <thread>
#include <chrono>

namespace client {

void MenuState::createButtons() {
    _buttons.clear();
    _lobbyListButtons.clear();

    switch (_currentScreen) {
        case MenuScreen::MAIN_MENU:
            createMainMenuButtons();
            break;
        case MenuScreen::HOST_LOBBY:
            createHostLobbyButtons();
            break;
        case MenuScreen::JOIN_LOBBY:
            createJoinLobbyButtons();
            break;
        case MenuScreen::PONG_CONNECT:
            createPongConnectButtons();
            break;
    }
}

void MenuState::createMainMenuButtons() {
    auto windowSize = _windowManager.getSize();
    float centerX = windowSize.x * 0.5f;
    float centerY = windowSize.y * 0.5f;

    bool isConnected = _networkManager.isConnected();

    if (!isConnected) {
        _connectionModeButton = std::make_unique<Button>(
            _useCustomIp ? "MODE: IP" : "MODE: LOCAL", _font, 18,
            sf::Vector2f(centerX - 100, centerY - 150),
            sf::Vector2f(200, 40),
            _useCustomIp ? sf::Color(100, 100, 0) : sf::Color(0, 100, 100),
            _useCustomIp ? sf::Color(150, 150, 0) : sf::Color(0, 150, 150)
        );
        _connectionModeButton->setCallback([this]() {
            _useCustomIp = !_useCustomIp;
            _needsButtonRefresh = true;
        });
        _buttons.push_back(std::move(_connectionModeButton));

        if (_useCustomIp) {
            auto btnHost = std::make_unique<Button>(
                "HOST LOBBY", _font, 24,
                sf::Vector2f(centerX - 100, centerY - 50),
                sf::Vector2f(200, 60),
                sf::Color(0, 100, 100),
                sf::Color(0, 150, 150)
            );
            btnHost->setCallback([this]() {
                _currentScreen = MenuScreen::HOST_LOBBY;
                _needsButtonRefresh = true;
            });
            _buttons.push_back(std::move(btnHost));

            auto btnJoin = std::make_unique<Button>(
                "JOIN LOBBY", _font, 24,
                sf::Vector2f(centerX - 100, centerY + 30),
                sf::Vector2f(200, 60),
                sf::Color(100, 0, 100),
                sf::Color(150, 0, 150)
            );
            btnJoin->setCallback([this]() {
                _currentScreen = MenuScreen::JOIN_LOBBY;
                _needsButtonRefresh = true;
                if (_networkManager.isConnected()) {
                    _networkManager.listLobbies();
                }
            });
            _buttons.push_back(std::move(btnJoin));
        } else {
            auto btnPlay = std::make_unique<Button>(
                "CONNECT", _font, 24,
                sf::Vector2f(centerX - 100, centerY - 50),
                sf::Vector2f(200, 60),
                sf::Color(0, 100, 0),
                sf::Color(0, 150, 0)
            );
            btnPlay->setCallback([this]() {
                std::string serverIp = "127.0.0.1";
                std::string playerName = "Player";
                _networkManager.connect(serverIp, 4242, playerName);
                if (onConnect) {
                    onConnect();
                }
            });
            _buttons.push_back(std::move(btnPlay));
        }
    }

    float optionsButtonY = isConnected ? centerY + 30 : (_useCustomIp ? centerY + 110 : centerY + 110);
    auto btnOptions = std::make_unique<Button>(
        "OPTIONS", _font, 24,
        sf::Vector2f(centerX - 100, optionsButtonY),
        sf::Vector2f(200, 60),
        sf::Color(100, 100, 0),
        sf::Color(150, 150, 0)
    );
    btnOptions->setCallback([this]() {
        if (onOpenOptions) {
            onOpenOptions();
        }
    });
    _buttons.push_back(std::move(btnOptions));

    float pongButtonY = isConnected ? centerY + 100 : (_useCustomIp ? centerY + 190 : centerY + 190);
    auto btnPong = std::make_unique<Button>(
        "PONG", _font, 24,
        sf::Vector2f(centerX - 100, pongButtonY),
        sf::Vector2f(200, 60),
        sf::Color(100, 0, 100),
        sf::Color(150, 0, 150)
    );
    btnPong->setCallback([this]() {
        _currentScreen = MenuScreen::PONG_CONNECT;
        _needsButtonRefresh = true;
    });
    _buttons.push_back(std::move(btnPong));

    if (isConnected) {
        auto btnDisconnect = std::make_unique<Button>(
            "DISCONNECT", _font, 24,
            sf::Vector2f(centerX - 100, centerY + 170),
            sf::Vector2f(200, 60),
            sf::Color(150, 50, 0),
            sf::Color(200, 100, 0)
        );
        btnDisconnect->setCallback([this]() {
            _networkManager.disconnect();
            _useCustomIp = false;
            _currentScreen = MenuScreen::MAIN_MENU;
            _needsButtonRefresh = true;
        });
        _buttons.push_back(std::move(btnDisconnect));
    }

    float quitButtonY = isConnected ? centerY + 240 : (_useCustomIp ? centerY + 270 : centerY + 270);
    auto btnQuit = std::make_unique<Button>(
        "QUIT", _font, 24,
        sf::Vector2f(centerX - 100, quitButtonY),
        sf::Vector2f(200, 60),
        sf::Color(100, 0, 0),
        sf::Color(150, 0, 0)
    );
    btnQuit->setCallback([this]() {
        _windowManager.close();
    });
    _buttons.push_back(std::move(btnQuit));
}

void MenuState::createHostLobbyButtons() {
    auto windowSize = _windowManager.getSize();
    float centerX = windowSize.x * 0.5f;
    float centerY = windowSize.y * 0.5f;

    if (!_ipTextField || !_ipTextField->isValid()) {
        _ipTextField = std::make_unique<TextField>(
            _font, 20,
            sf::Vector2f(centerX - 150, centerY - 120),
            sf::Vector2f(300, 40),
            sf::Color(30, 30, 30),
            sf::Color::White,
            sf::Color(150, 150, 150)
        );
        _ipTextField->setText("192.168.1.1");
    } else {
        _ipTextField->setPosition(sf::Vector2f(centerX - 150, centerY - 120));
    }

    if (!_pseudoTextField || !_pseudoTextField->isValid()) {
        _pseudoTextField = std::make_unique<TextField>(
            _font, 20,
            sf::Vector2f(centerX - 150, centerY - 60),
            sf::Vector2f(300, 40),
            sf::Color(30, 30, 30),
            sf::Color::White,
            sf::Color(150, 150, 150)
        );
        _pseudoTextField->setText("Player");
    } else {
        _pseudoTextField->setPosition(sf::Vector2f(centerX - 150, centerY - 60));
    }

    if (!_lobbyNameTextField || !_lobbyNameTextField->isValid()) {
        _lobbyNameTextField = std::make_unique<TextField>(
            _font, 20,
            sf::Vector2f(centerX - 150, centerY),
            sf::Vector2f(300, 40),
            sf::Color(30, 30, 30),
            sf::Color::White,
            sf::Color(150, 150, 150)
        );
        _lobbyNameTextField->setText("Mon Lobby");
    } else {
        _lobbyNameTextField->setPosition(sf::Vector2f(centerX - 150, centerY));
    }

    auto btnVisibility = std::make_unique<Button>(
        _lobbyIsPublic ? "VISIBILITY: PUBLIC" : "VISIBILITY: PRIVATE", _font, 18,
        sf::Vector2f(centerX - 150, centerY + 60),
        sf::Vector2f(300, 40),
        _lobbyIsPublic ? sf::Color(0, 100, 0) : sf::Color(100, 0, 0),
        _lobbyIsPublic ? sf::Color(0, 150, 0) : sf::Color(150, 0, 0)
    );
    btnVisibility->setCallback([this]() {
        _lobbyIsPublic = !_lobbyIsPublic;
        _needsButtonRefresh = true;
    });
    _buttons.push_back(std::move(btnVisibility));

    std::string createButtonText = _currentLobbyCode.empty() ? "CREATE LOBBY" : "GO TO LOBBY";
    auto btnCreate = std::make_unique<Button>(
        createButtonText, _font, 24,
        sf::Vector2f(centerX - 100, centerY + 120),
        sf::Vector2f(200, 60),
        sf::Color(0, 100, 0),
        sf::Color(0, 150, 0)
    );
    btnCreate->setCallback([this]() {
        if (!_currentLobbyCode.empty() && _networkManager.isConnected()) {
            if (onConnect) {
                onConnect();
            }
            return;
        }

        std::string serverIp = _ipTextField ? _ipTextField->getText() : "127.0.0.1";
        if (serverIp.empty()) serverIp = "127.0.0.1";
        std::string playerName = _pseudoTextField ? _pseudoTextField->getText() : "Player";
        if (playerName.empty()) playerName = "Player";
        std::string lobbyName = _lobbyNameTextField ? _lobbyNameTextField->getText() : "Mon Lobby";
        if (lobbyName.empty()) lobbyName = "Mon Lobby";

        _pendingPlayerName = playerName;
        _pendingLobbyName = lobbyName;
        _pendingLobbyIsPublic = _lobbyIsPublic;
        _pendingLobbyCreation = true;

        _networkManager.connect(serverIp, 4242, playerName);
    });
    _buttons.push_back(std::move(btnCreate));

    auto btnBack = std::make_unique<Button>(
        "BACK", _font, 24,
        sf::Vector2f(centerX - 100, centerY + 200),
        sf::Vector2f(200, 60),
        sf::Color(100, 100, 100),
        sf::Color(150, 150, 150)
    );
    btnBack->setCallback([this]() {
        _currentScreen = MenuScreen::MAIN_MENU;
        _needsButtonRefresh = true;
    });
    _buttons.push_back(std::move(btnBack));
}

void MenuState::createJoinLobbyButtons() {
    auto windowSize = _windowManager.getSize();
    float centerX = windowSize.x * 0.5f;
    float centerY = windowSize.y * 0.5f;

    _lobbyListButtons.clear();

    if (!_ipTextField || !_ipTextField->isValid()) {
        _ipTextField = std::make_unique<TextField>(
            _font, 20,
            sf::Vector2f(centerX - 150, centerY - 200),
            sf::Vector2f(300, 40),
            sf::Color(30, 30, 30),
            sf::Color::White,
            sf::Color(150, 150, 150)
        );
        _ipTextField->setText("192.168.1.1");
    } else {
        _ipTextField->setPosition(sf::Vector2f(centerX - 150, centerY - 200));
    }

    if (!_pseudoTextField || !_pseudoTextField->isValid()) {
        _pseudoTextField = std::make_unique<TextField>(
            _font, 20,
            sf::Vector2f(centerX - 150, centerY - 140),
            sf::Vector2f(300, 40),
            sf::Color(30, 30, 30),
            sf::Color::White,
            sf::Color(150, 150, 150)
        );
        _pseudoTextField->setText("Player");
    } else {
        _pseudoTextField->setPosition(sf::Vector2f(centerX - 150, centerY - 140));
    }

    auto btnRefresh = std::make_unique<Button>(
        "REFRESH LIST", _font, 18,
        sf::Vector2f(centerX - 100, centerY - 80),
        sf::Vector2f(200, 40),
        sf::Color(50, 50, 150),
        sf::Color(100, 100, 200)
    );
    btnRefresh->setCallback([this]() {
        if (_networkManager.isConnected()) {
            _networkManager.listLobbies();
        } else {
            std::string serverIp = _ipTextField ? _ipTextField->getText() : "127.0.0.1";
            if (serverIp.empty()) serverIp = "127.0.0.1";
            std::string playerName = _pseudoTextField ? _pseudoTextField->getText() : "Player";
            if (playerName.empty()) playerName = "Player";
            _networkManager.connect(serverIp, 4242, playerName);
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            _networkManager.listLobbies();
        }
    });
    _buttons.push_back(std::move(btnRefresh));

    float listY = centerY + 10;
    for (size_t i = 0; i < _publicLobbies.size() && i < 5; ++i) {
        const auto& lobby = _publicLobbies[i];

        auto lobbyInfoButton = std::make_unique<Button>(
            lobby.lobbyName + " (" + std::to_string(lobby.playerCount) + "/" +
            std::to_string(lobby.maxPlayers) + ")", _font, 16,
            sf::Vector2f(centerX - 250, listY + i * 35),
            sf::Vector2f(300, 30),
            sf::Color(50, 50, 50),
            sf::Color(80, 80, 80)
        );
        lobbyInfoButton->setCallback([this, i]() {
            _selectedLobbyIndex = static_cast<int>(i);
            _needsButtonRefresh = true;
        });
        _lobbyListButtons.push_back(std::move(lobbyInfoButton));

        uint32_t lobbyId = lobby.lobbyId;
        auto joinButton = std::make_unique<Button>(
            "JOIN", _font, 16,
            sf::Vector2f(centerX + 60, listY + i * 35),
            sf::Vector2f(80, 30),
            sf::Color(0, 100, 0),
            sf::Color(0, 150, 0)
        );
        joinButton->setCallback([this, lobbyId]() {
            std::string serverIp = _ipTextField ? _ipTextField->getText() : "127.0.0.1";
            if (serverIp.empty()) serverIp = "127.0.0.1";
            std::string playerName = _pseudoTextField ? _pseudoTextField->getText() : "Player";
            if (playerName.empty()) playerName = "Player";

            _pendingPlayerName = playerName;
            _pendingLobbyId = lobbyId;
            _pendingLobbyJoin = true;

            _networkManager.connect(serverIp, 4242, playerName);
        });
        _lobbyListButtons.push_back(std::move(joinButton));
    }

    if (!_lobbyCodeTextField || !_lobbyCodeTextField->isValid()) {
        _lobbyCodeTextField = std::make_unique<TextField>(
            _font, 20,
            sf::Vector2f(centerX - 150, centerY + 180),
            sf::Vector2f(300, 40),
            sf::Color(30, 30, 30),
            sf::Color::White,
            sf::Color(150, 150, 150)
        );
        _lobbyCodeTextField->setText("");
    } else {
        _lobbyCodeTextField->setPosition(sf::Vector2f(centerX - 150, centerY + 180));
    }

    auto btnJoinByCode = std::make_unique<Button>(
        "JOIN BY CODE", _font, 20,
        sf::Vector2f(centerX - 100, centerY + 240),
        sf::Vector2f(200, 50),
        sf::Color(100, 0, 100),
        sf::Color(150, 0, 150)
    );
    btnJoinByCode->setCallback([this]() {
        std::string serverIp = _ipTextField ? _ipTextField->getText() : "127.0.0.1";
        if (serverIp.empty()) serverIp = "127.0.0.1";
        std::string playerName = _pseudoTextField ? _pseudoTextField->getText() : "Player";
        if (playerName.empty()) playerName = "Player";
        std::string code = _lobbyCodeTextField ? _lobbyCodeTextField->getText() : "";

        if (!code.empty()) {
            _pendingPlayerName = playerName;
            _pendingLobbyCode = code;
            _pendingLobbyJoin = true;

            _networkManager.connect(serverIp, 4242, playerName);
        }
    });
    _buttons.push_back(std::move(btnJoinByCode));

    auto btnBack = std::make_unique<Button>(
        "BACK", _font, 24,
        sf::Vector2f(centerX - 100, centerY + 310),
        sf::Vector2f(200, 60),
        sf::Color(100, 100, 100),
        sf::Color(150, 150, 150)
    );
    btnBack->setCallback([this]() {
        _currentScreen = MenuScreen::MAIN_MENU;
        _needsButtonRefresh = true;
    });
    _buttons.push_back(std::move(btnBack));
}

void MenuState::createPongConnectButtons() {
    auto windowSize = _windowManager.getSize();
    float centerX = windowSize.x * 0.5f;
    float centerY = windowSize.y * 0.5f;

    // Create IP text field
    if (!_ipTextField || !_ipTextField->isValid()) {
        _ipTextField = std::make_unique<TextField>(
            _font, 20,
            sf::Vector2f(centerX - 150, centerY - 80),
            sf::Vector2f(300, 40),
            sf::Color(30, 30, 30),
            sf::Color::White,
            sf::Color(150, 150, 150)
        );
        _ipTextField->setText("127.0.0.1");
    } else {
        _ipTextField->setPosition(sf::Vector2f(centerX - 150, centerY - 80));
    }

    // Create Pseudo text field
    if (!_pseudoTextField || !_pseudoTextField->isValid()) {
        _pseudoTextField = std::make_unique<TextField>(
            _font, 20,
            sf::Vector2f(centerX - 150, centerY),
            sf::Vector2f(300, 40),
            sf::Color(30, 30, 30),
            sf::Color::White,
            sf::Color(150, 150, 150)
        );
        _pseudoTextField->setText("PongPlayer");
    } else {
        _pseudoTextField->setPosition(sf::Vector2f(centerX - 150, centerY));
    }

    // Connect button
    auto btnConnect = std::make_unique<Button>(
        "CONNECT TO PONG", _font, 24,
        sf::Vector2f(centerX - 125, centerY + 80),
        sf::Vector2f(250, 60),
        sf::Color(0, 100, 0),
        sf::Color(0, 150, 0)
    );
    btnConnect->setCallback([this]() {
        std::string serverIp = _ipTextField ? _ipTextField->getText() : "127.0.0.1";
        if (serverIp.empty()) serverIp = "127.0.0.1";
        std::string playerName = _pseudoTextField ? _pseudoTextField->getText() : "PongPlayer";
        if (playerName.empty()) playerName = "PongPlayer";

        if (_networkManager.isConnected()) {
            _networkManager.disconnect();
        }

        _networkManager.connect(serverIp, 4242, playerName, 1);

        if (onConnectPong) {
            onConnectPong();
        }
    });
    _buttons.push_back(std::move(btnConnect));

    // Back button
    auto btnBack = std::make_unique<Button>(
        "BACK", _font, 24,
        sf::Vector2f(centerX - 100, centerY + 160),
        sf::Vector2f(200, 60),
        sf::Color(100, 100, 100),
        sf::Color(150, 150, 150)
    );
    btnBack->setCallback([this]() {
        _currentScreen = MenuScreen::MAIN_MENU;
        _needsButtonRefresh = true;
    });
    _buttons.push_back(std::move(btnBack));
}

} // namespace client

