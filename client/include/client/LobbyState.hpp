/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Lobby State - Displays connected players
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

    class LobbyState : public engine::GameState {
    public:
        LobbyState(Renderer& renderer, WindowManager& windowManager, NetworkManager& networkManager);
        ~LobbyState() override = default;

        void enter(entt::registry& registry) override;
        void exit(entt::registry& registry) override;
        void update(entt::registry& registry, float deltaTime) override;
        engine::GameStateType getType() const override;

        void drawButtons(sf::RenderWindow& window);

        // Callbacks
        std::function<void()> onLaunch;
        std::function<void()> onDisconnect;

        /**
         * @brief Get the map of player colors
         * @return Map of clientId -> colorIndex
         */
        const std::map<uint32_t, uint8_t>& getPlayerColors() const { return _playerColors; }

    private:
        void createButtons();
        void updatePlayerList();
        void createColorButtons();
        void assignDefaultColor();
        void updateColorDisplay();

    private:
        Renderer& _renderer;
        WindowManager& _windowManager;
        NetworkManager& _networkManager;

        sf::Font _font;
        std::vector<std::unique_ptr<Button>> _buttons;
        std::vector<std::unique_ptr<Button>> _colorButtons;

        // Player list display
        sf::Text _titleText;
        std::vector<sf::Text> _playerNamesTexts;
        sf::Text _colorSelectText;

        // Selected color index (0-4)
        uint8_t _selectedColorIndex = 255;

        // Map of client ID to their selected color
        std::map<uint32_t, uint8_t> _playerColors;

        bool _isReady = false;

        // Delay before accepting clicks (prevents accidental clicks from previous state)
        float _clickDelayTimer = 0.0f;
        static constexpr float CLICK_DELAY = 0.2f; // 200ms delay

        // Flags to defer UI updates from network callbacks (prevents crashes)
        bool _needsButtonRefresh = false;
        bool _needsColorButtonRefresh = false;
    };

} // namespace client
