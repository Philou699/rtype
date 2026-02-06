/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Menu State - Core Implementation
*/

#include "client/MenuState.hpp"
#include "client/AudioManager.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Sprite.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <random>

namespace client {

MenuState::MenuState(Renderer& renderer, WindowManager& windowManager, NetworkManager& networkManager)
    : _renderer(renderer), _windowManager(windowManager), _networkManager(networkManager) {

    // Charger notre police TTF
    _font.loadFromFile("assets/fonts/font.ttf");

    // Initialize audio
    AudioManager& audioManager = AudioManager::getInstance();
    audioManager.initialize();

    // Load audio files
    audioManager.loadBackgroundMusic("assets/sound/soundtrack.mp3");
    audioManager.loadSound("click", "assets/sound/click.wav");
    audioManager.loadSound("select", "assets/sound/select.wav");

    // Start background music
    audioManager.playBackgroundMusic();

    // Setup connection callback to create lobby after connection
    auto originalOnConnect = _networkManager.onLobbyCreated;

    // Setup lobby callbacks
    _networkManager.onLobbyCreated = [this, originalOnConnect](uint32_t lobbyId, const std::string& lobbyCode, bool success, const std::string& message) {
        _pendingLobbyCreation = false;
        if (success) {
            _currentLobbyCode = lobbyCode;
            std::cout << "[MenuState] Lobby created: ID=" << lobbyId << ", code=" << lobbyCode << " (empty=" << lobbyCode.empty() << ")" << std::endl;

            if (!lobbyCode.empty()) {
                std::cout << "[MenuState] Private lobby created, staying on HOST_LOBBY screen to display code" << std::endl;
            } else {
                if (onConnect) {
                    onConnect();
                }
            }
        } else {
            std::cerr << "[MenuState] Failed to create lobby: " << message << std::endl;
        }
        if (originalOnConnect) {
            originalOnConnect(lobbyId, lobbyCode, success, message);
        }
    };

    _networkManager.onLobbyJoined = [this](uint32_t lobbyId, uint32_t clientId, bool success, const std::string& message) {
        if (success) {
            std::cout << "[MenuState] Joined lobby: ID=" << lobbyId << ", client_id=" << clientId << std::endl;
            if (onConnect) {
                onConnect();
            }
        } else {
            std::cerr << "[MenuState] Failed to join lobby: " << message << std::endl;
        }
    };

    _networkManager.onLobbyList = [this](const std::vector<LobbyInfo>& lobbies) {
        _publicLobbies = lobbies;
        std::cout << "[MenuState] Received " << lobbies.size() << " public lobbies" << std::endl;
        if (_currentScreen == MenuScreen::JOIN_LOBBY) {
            _needsButtonRefresh = true;
        }
    };

    _networkManager.onLobbyError = [this](uint8_t errorCode, const std::string& message) {
        std::cerr << "[MenuState] Lobby error (" << (int)errorCode << "): " << message << std::endl;
    };
}

void MenuState::enter(entt::registry& registry) {
    registry.clear();

    createScrollingBackground(registry);
    createRainbowTitle();
    createButtons();

    static bool keyPressedCallbackRegistered = false;
    if (!keyPressedCallbackRegistered) {
        _windowManager.registerEventCallback(sf::Event::KeyPressed,
            [this, &registry](const sf::Event& event) {
                if (_callbacksEnabled) {
                    handleInput(event, registry);
                }
            });
        keyPressedCallbackRegistered = true;
    }

    _callbacksEnabled = true;

    _windowManager.registerEventCallback(sf::Event::MouseButtonPressed,
        [this](const sf::Event& event) {
            if (_callbacksEnabled && _ipTextField && _ipTextField->isValid()) {
                _ipTextField->handleEvent(event);
            }
            if (_callbacksEnabled && _pseudoTextField && _pseudoTextField->isValid()) {
                _pseudoTextField->handleEvent(event);
            }
            if (_callbacksEnabled && _lobbyNameTextField && _lobbyNameTextField->isValid()) {
                _lobbyNameTextField->handleEvent(event);
            }
            if (_callbacksEnabled && _lobbyCodeTextField && _lobbyCodeTextField->isValid()) {
                _lobbyCodeTextField->handleEvent(event);
            }
        });

    _windowManager.registerEventCallback(sf::Event::TextEntered,
        [this](const sf::Event& event) {
            if (_callbacksEnabled && _ipTextField && _ipTextField->isValid()) {
                _ipTextField->handleEvent(event);
            }
            if (_callbacksEnabled && _pseudoTextField && _pseudoTextField->isValid()) {
                _pseudoTextField->handleEvent(event);
            }
            if (_callbacksEnabled && _lobbyNameTextField && _lobbyNameTextField->isValid()) {
                _lobbyNameTextField->handleEvent(event);
            }
            if (_callbacksEnabled && _lobbyCodeTextField && _lobbyCodeTextField->isValid()) {
                _lobbyCodeTextField->handleEvent(event);
            }
        });
    _textFieldCallbacksRegistered = true;
}

void MenuState::exit(entt::registry& registry) {
    _callbacksEnabled = false;

    if (_textFieldCallbacksRegistered) {
        _windowManager.clearEventCallbacks(sf::Event::MouseButtonPressed);
        _windowManager.clearEventCallbacks(sf::Event::TextEntered);
        _textFieldCallbacksRegistered = false;
    }

    _buttons.clear();

    if (_ipTextField) {
        _ipTextField->invalidate();
    }
    if (_pseudoTextField) {
        _pseudoTextField->invalidate();
    }
    if (_lobbyNameTextField) {
        _lobbyNameTextField->invalidate();
    }
    if (_lobbyCodeTextField) {
        _lobbyCodeTextField->invalidate();
    }

    _ipTextField.reset();
    _pseudoTextField.reset();
    _lobbyNameTextField.reset();
    _lobbyCodeTextField.reset();
    _connectionModeButton.reset();
    _lobbyModeButton.reset();
}

void MenuState::update(entt::registry& registry, float deltaTime) {
    if (_needsButtonRefresh) {
        createButtons();
        _needsButtonRefresh = false;
    }

    processTextFieldEvents();

    if (_currentScreen == MenuScreen::HOST_LOBBY || _currentScreen == MenuScreen::JOIN_LOBBY || _currentScreen == MenuScreen::PONG_CONNECT) {
        if (_ipTextField && !_networkManager.isConnected()) {
            _ipTextField->update(deltaTime);
        }
        if (_pseudoTextField && !_networkManager.isConnected()) {
            _pseudoTextField->update(deltaTime);
        }
        if (_lobbyNameTextField && _currentScreen == MenuScreen::HOST_LOBBY && !_networkManager.isConnected()) {
            _lobbyNameTextField->update(deltaTime);
        }
        if (_lobbyCodeTextField && _currentScreen == MenuScreen::JOIN_LOBBY && !_networkManager.isConnected()) {
            _lobbyCodeTextField->update(deltaTime);
        }
    }

    updateRainbowTitle(deltaTime);

    // Update scrolling background
    auto starView = registry.view<engine::components::Position, engine::components::Sprite>();
    auto windowSize = _windowManager.getSize();

    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> resetPosY(-10.0f, windowSize.y + 10.0f);

    for (auto entity : starView) {
        auto& position = starView.get<engine::components::Position>(entity);
        auto& sprite = starView.get<engine::components::Sprite>(entity);

        if (sprite.sourceRect.width <= 5 && sprite.sourceRect.height <= 5) {
            position.x -= _backgroundScrollSpeed * deltaTime;

            if (position.x < -50.0f) {
                position.x = windowSize.x + 20.0f;
                position.y = resetPosY(gen);
            }
        }
    }

    for (auto& button : _buttons) {
        button->update(_windowManager.getWindow(), deltaTime);
    }
    for (auto& button : _lobbyListButtons) {
        button->update(_windowManager.getWindow(), deltaTime);
    }

    if (_ipTextField) {
        _ipTextField->update(deltaTime);
    }
    if (_pseudoTextField) {
        _pseudoTextField->update(deltaTime);
    }

    if (_pendingLobbyCreation && _networkManager.isConnected()) {
        std::cout << "[MenuState] Connection established, creating lobby..." << std::endl;
        _networkManager.createLobby(_pendingPlayerName, _pendingLobbyName, _pendingLobbyIsPublic);
        _pendingLobbyCreation = false;
    }
    if (_pendingLobbyJoin && _networkManager.isConnected()) {
        std::cout << "[MenuState] Connection established, joining lobby..." << std::endl;
        if (_pendingLobbyId > 0) {
            _networkManager.joinLobbyById(_pendingPlayerName, _pendingLobbyId);
        } else if (!_pendingLobbyCode.empty()) {
            _networkManager.joinLobbyByCode(_pendingPlayerName, _pendingLobbyCode);
        }
        _pendingLobbyJoin = false;
        _pendingLobbyId = 0;
        _pendingLobbyCode.clear();
    }
}

engine::GameStateType MenuState::getType() const {
    return engine::GameStateType::MENU;
}

void MenuState::onWindowResize(entt::registry& registry) {
    std::string savedIp;
    std::string savedPseudo;
    bool savedUseCustomIp = _useCustomIp;
    if (_ipTextField) {
        savedIp = _ipTextField->getText();
    }
    if (_pseudoTextField) {
        savedPseudo = _pseudoTextField->getText();
    }

    registry.clear();

    createScrollingBackground(registry);
    createRainbowTitle();

    _useCustomIp = savedUseCustomIp;

    createButtons();

    if (_ipTextField && !savedIp.empty()) {
        _ipTextField->setText(savedIp);
    }
    if (_pseudoTextField && !savedPseudo.empty()) {
        _pseudoTextField->setText(savedPseudo);
    }
}

void MenuState::handleInput(const sf::Event& event, entt::registry& registry) {
    // SFML buttons handle their own input
}

void MenuState::processTextFieldEvents() {
    // Process TextField events safely
}

} // namespace client
