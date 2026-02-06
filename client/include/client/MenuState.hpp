/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Menu State - Main menu with SFML buttons
*/

#pragma once

#include "engine/GameState.hpp"
#include "client/Renderer.hpp"
#include "client/WindowManager.hpp"
#include "client/Button.hpp"
#include "client/TextField.hpp"
#include "client/NetworkManager.hpp"
#include <SFML/Graphics.hpp>
#include <memory>

namespace client {

    enum class MenuScreen {
        MAIN_MENU,      // Écran principal avec choix Local/IP
        HOST_LOBBY,     // Écran pour créer un lobby
        JOIN_LOBBY,     // Écran pour rejoindre un lobby
        PONG_CONNECT    // Écran pour se connecter au Pong en réseau
    };

    class MenuState : public engine::GameState {
    public:
        MenuState(Renderer& renderer, WindowManager& windowManager, NetworkManager& networkManager);
        ~MenuState() override = default;

        void enter(entt::registry& registry) override;
        void exit(entt::registry& registry) override;
        void update(entt::registry& registry, float deltaTime) override;
        engine::GameStateType getType() const override;

        void drawButtons(sf::RenderWindow& window);

        // Callbacks
        std::function<void()> onOpenOptions;
        std::function<void()> onConnect;
        std::function<void()> onConnectPong;
    private:
        void createScrollingBackground(entt::registry& registry);
        void createButtons();
        void createMainMenuButtons();
        void createHostLobbyButtons();
        void createJoinLobbyButtons();
        void createPongConnectButtons();
        void createRainbowTitle();
        void updateRainbowTitle(float deltaTime);
        void handleInput(const sf::Event& event, entt::registry& registry);
        void processTextFieldEvents(); // Process TextField events safely

    public:
        void onWindowResize(entt::registry& registry);

    private:
        Renderer& _renderer;
        WindowManager& _windowManager;
        NetworkManager& _networkManager;

        // SFML Font and Buttons
        sf::Font _font;
        std::vector<std::unique_ptr<Button>> _buttons;
        std::vector<std::unique_ptr<Button>> _lobbyListButtons; // Buttons for lobby list
        std::unique_ptr<TextField> _ipTextField;
        std::unique_ptr<TextField> _pseudoTextField;
        std::unique_ptr<TextField> _lobbyNameTextField;
        std::unique_ptr<TextField> _lobbyCodeTextField;
        std::unique_ptr<Button> _connectionModeButton;
        std::unique_ptr<Button> _lobbyModeButton; // Host/Join toggle
        sf::Clock _clock;

        // Current screen
        MenuScreen _currentScreen = MenuScreen::MAIN_MENU;

        // Connection mode: true = IP personnalisée, false = Local
        bool _useCustomIp = false;

        // Lobby visibility: true = Public, false = Private
        bool _lobbyIsPublic = true;

        // Selected lobby index (for join screen)
        int _selectedLobbyIndex = -1;

        // List of public lobbies
        std::vector<LobbyInfo> _publicLobbies;

        // Current lobby code (for private lobbies)
        std::string _currentLobbyCode;

        // Pending lobby creation/join (waiting for connection)
        bool _pendingLobbyCreation = false;
        bool _pendingLobbyJoin = false;
        std::string _pendingPlayerName;
        std::string _pendingLobbyName;
        bool _pendingLobbyIsPublic;
        uint32_t _pendingLobbyId = 0;
        std::string _pendingLobbyCode;

        // Title rendering
        std::vector<sf::Text> _titleLetters;
        float _rainbowTime = 0.0f;

        // Background animation
        float _backgroundScrollSpeed = 50.0f;

        // Menu state
        int _selectedOption = 0;

        // Event callback ID for cleanup
        sf::Event::EventType _inputCallbackType = sf::Event::KeyPressed;

        // Flag to defer button refresh (prevents crashes from callbacks)
        bool _needsButtonRefresh = false;

        // Track if TextField callbacks are registered
        bool _textFieldCallbacksRegistered = false;

        // Flag to disable callbacks when MenuState is being destroyed
        bool _callbacksEnabled = true;
    };

} // namespace client
