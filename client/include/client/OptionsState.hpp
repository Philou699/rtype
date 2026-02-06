/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Options State Header
*/

#pragma once

#include "engine/GameState.hpp"
#include "client/Renderer.hpp"
#include "client/WindowManager.hpp"
#include "client/Button.hpp"
#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

namespace client {

    class OptionsState : public engine::GameState {
    private:
        Renderer& _renderer;
        WindowManager& _windowManager;
        sf::Font _font;
        std::vector<std::unique_ptr<Button>> _buttons;
        float _backgroundScrollSpeed = 80.0f;

        // Settings variables
        int _volumeLevel = 4;       // 0-4 corresponding to 0%, 25%, 50%, 75%, 100%
        int _resolutionIndex = 0;   // Index in resolution array
        bool _showingControls = false; // Toggle for controls display

        void createButtons();
        void cycleVolume();
        void cycleResolution();
        void toggleControlsDisplay();
        void createScrollingBackground(entt::registry& registry);
        void handleInput(const sf::Event& event, entt::registry& registry);

    public:
        OptionsState(Renderer& renderer, WindowManager& windowManager);
        ~OptionsState() = default;

        void enter(entt::registry& registry) override;
        void exit(entt::registry& registry) override;
        void update(entt::registry& registry, float deltaTime) override;
        engine::GameStateType getType() const override;
        void onWindowResize(entt::registry& registry);

        // Method for rendering buttons (called by renderer)
        void drawButtons(sf::RenderWindow& window);

        // Callback to return to main menu
        std::function<void()> onBackToMenu;
    };

} // namespace client
