/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Pong Lobby State - Displays connected players for Pong game
*/

#pragma once

#include "engine/GameState.hpp"
#include "client/Renderer.hpp"
#include "client/WindowManager.hpp"
#include "client/NetworkManager.hpp"
#include "client/Button.hpp"
#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

namespace client {

    class PongLobbyState : public engine::GameState {
    public:
        PongLobbyState(Renderer& renderer, WindowManager& windowManager, NetworkManager& networkManager);
        ~PongLobbyState() override = default;

        void enter(entt::registry& registry) override;
        void exit(entt::registry& registry) override;
        void update(entt::registry& registry, float deltaTime) override;
        engine::GameStateType getType() const override;

        void drawButtons(sf::RenderWindow& window);

        // Callbacks
        std::function<void()> onLaunch;
        std::function<void()> onBack;

    private:
        void createButtons();
        void updatePlayerList();

    private:
        Renderer& _renderer;
        WindowManager& _windowManager;
        NetworkManager& _networkManager;

        sf::Font _font;
        std::vector<std::unique_ptr<Button>> _buttons;

        // Player list display
        sf::Text _titleText;
        std::vector<sf::Text> _playerNamesTexts;
        sf::Text _statusText;
        sf::Text _infoText;

        bool _isReady = false;

        // Delay before accepting clicks
        float _clickDelayTimer = 0.0f;
        static constexpr float CLICK_DELAY = 0.2f;

        // Flags to defer UI updates
        bool _needsButtonRefresh = false;
    };

} // namespace client
