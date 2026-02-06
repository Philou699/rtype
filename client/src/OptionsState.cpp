/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Options State Implementation
*/

#include "client/OptionsState.hpp"
#include "client/Button.hpp"
#include "client/AudioManager.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/Sprite.hpp"
#include <iostream>
#include <random>

namespace client {

    OptionsState::OptionsState(Renderer& renderer, WindowManager& windowManager)
        : _renderer(renderer), _windowManager(windowManager) {
        
        _font.loadFromFile("assets/fonts/font.ttf");
    }

    void OptionsState::enter(entt::registry& registry) {
        
        // Clear any existing entities
        registry.clear();
        
        // Create scrolling background (same as menu)
        createScrollingBackground(registry);
        
        // Create SFML buttons
        createButtons();
        
        // Register input callbacks
        _windowManager.registerEventCallback(sf::Event::KeyPressed, 
            [this, &registry](const sf::Event& event) {
                handleInput(event, registry);
            });
    }

    void OptionsState::exit(entt::registry& registry) {
        _buttons.clear();
    }

    void OptionsState::update(entt::registry& registry, float deltaTime) {
        // Update scrolling background (same logic as MenuState)
        auto starView = registry.view<engine::components::Position, engine::components::Sprite>();
        auto windowSize = _windowManager.getSize();
        
        // Setup random distribution for repositioning stars
        static std::random_device rd;
        static std::mt19937 gen(rd());
        std::uniform_real_distribution<float> resetPosY(-10.0f, windowSize.y + 10.0f);
        
        for (auto entity : starView) {
            auto& position = starView.get<engine::components::Position>(entity);
            auto& sprite = starView.get<engine::components::Sprite>(entity);
            
            // Move star to the left (only for small sprites that are stars)
            if (sprite.sourceRect.width <= 5 && sprite.sourceRect.height <= 5) {
                position.x -= _backgroundScrollSpeed * deltaTime;
                
                // Reset position for infinite scroll - simple wraparound with small randomization
                if (position.x < -50.0f) {
                    position.x = windowSize.x + 20.0f; // Just off the right edge
                    position.y = resetPosY(gen); // Randomize Y to avoid patterns
                }
            }
        }
        
        // Update buttons
        for (auto& button : _buttons) {
            button->update(_windowManager.getWindow(), deltaTime);
        }
    }

    engine::GameStateType OptionsState::getType() const {
        return engine::GameStateType::OPTIONS;
    }

    void OptionsState::onWindowResize(entt::registry& registry) {
        // Clear all entities and recreate
        registry.clear();
        
        // Recreate scrolling background with new window size
        createScrollingBackground(registry);
        
        // Recreate buttons with new positions
        createButtons();
    }

    void OptionsState::createButtons() {
        auto windowSize = _windowManager.getSize();
        float centerX = windowSize.x * 0.5f;
        float centerY = windowSize.y * 0.5f;
        
        // Clear existing buttons
        _buttons.clear();
        
        // Get current volume percentage
        const std::vector<std::string> volumeLabels = {"0%", "25%", "50%", "75%", "100%"};
        std::string volumeText = "VOLUME: " + volumeLabels[_volumeLevel];
        
        // Get current resolution
        const std::vector<std::string> resolutions = {"800x600", "1024x768", "1280x720", "1920x1080"};
        std::string resolutionText = "RESOLUTION: " + resolutions[_resolutionIndex];
        
        // Controls text
        std::string controlsText = _showingControls ? "HIDE CONTROLS" : "SHOW CONTROLS";
        
        // Create Volume button
        auto btnVolume = std::make_unique<Button>(
            volumeText, _font, 22, 
            sf::Vector2f(centerX - 120, centerY - 80), 
            sf::Vector2f(240, 50),
            sf::Color(0, 0, 100), // Bleu foncé
            sf::Color(0, 0, 150)  // Bleu clair
        );
        btnVolume->setCallback([this]() {
            cycleVolume();
        });
        
        // Create Resolution button
        auto btnResolution = std::make_unique<Button>(
            resolutionText, _font, 18,
            sf::Vector2f(centerX - 120, centerY - 20),
            sf::Vector2f(240, 50),
            sf::Color(100, 0, 100), // Violet foncé
            sf::Color(150, 0, 150)  // Violet clair
        );
        btnResolution->setCallback([this]() {
            cycleResolution();
        });
        
        // Create Controls button
        auto btnControls = std::make_unique<Button>(
            controlsText, _font, 20,
            sf::Vector2f(centerX - 120, centerY + 40),
            sf::Vector2f(240, 50),
            sf::Color(100, 50, 0), // Orange foncé
            sf::Color(150, 75, 0)  // Orange clair
        );
        btnControls->setCallback([this]() {
            toggleControlsDisplay();
        });
        
        // Create Back button (retour au menu)
        auto btnBack = std::make_unique<Button>(
            "BACK TO MENU", _font, 22,
            sf::Vector2f(centerX - 120, centerY + 100),
            sf::Vector2f(240, 50),
            sf::Color(100, 0, 0), // Rouge foncé
            sf::Color(150, 0, 0)  // Rouge clair
        );
        btnBack->setCallback([this]() {

            if (onBackToMenu) {
                onBackToMenu();
            }
        });
        
        _buttons.push_back(std::move(btnVolume));
        _buttons.push_back(std::move(btnResolution));
        _buttons.push_back(std::move(btnControls));
        _buttons.push_back(std::move(btnBack));
    }

    void OptionsState::createScrollingBackground(entt::registry& registry) {
        // Same implementation as MenuState
        auto windowSize = _windowManager.getSize();
        float screenWidth = static_cast<float>(windowSize.x);
        float screenHeight = static_cast<float>(windowSize.y);
        
        // Create stars only across the visible screen area plus a small buffer
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> posX(-50.0f, screenWidth + 50.0f); // Small buffer on sides
        std::uniform_real_distribution<float> posY(-10.0f, screenHeight + 10.0f); // Small buffer top/bottom
        std::uniform_int_distribution<int> size(1, 4);
        std::uniform_real_distribution<float> alpha(0.4f, 1.0f);

        // Fixed number of stars based on screen area - simpler calculation
        int numStars = static_cast<int>(screenWidth * screenHeight / 4000.0f);
        numStars = std::max(150, std::min(400, numStars)); // Between 150-400 stars
        
        for (int i = 0; i < numStars; ++i) {
            auto star = registry.create();
            
            float x = posX(gen);
            float y = posY(gen);
            int starSize = size(gen);
            float starAlpha = alpha(gen);
            
            registry.emplace<engine::components::Position>(star, x, y);
            auto& starSprite = registry.emplace<engine::components::Sprite>(star);
            starSprite.textureId = "__fallback__";
            starSprite.sourceRect = {0, 0, starSize, starSize};
            starSprite.setColor(255, 255, 255, static_cast<unsigned char>(starAlpha * 255));
            starSprite.layer = 0;
        }
    }

    void OptionsState::handleInput(const sf::Event& event, entt::registry& registry) {
        // Handle ESC key to go back to menu
        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
            if (onBackToMenu) {
                onBackToMenu();
            }
        }
    }

    void OptionsState::drawButtons(sf::RenderWindow& window) {
        for (auto& button : _buttons) {
            button->draw(window);
        }
        
        // If showing controls, draw the controls text overlay
        if (_showingControls) {
            sf::Text controlsInfo;
            controlsInfo.setFont(_font);
            controlsInfo.setCharacterSize(18);
            controlsInfo.setFillColor(sf::Color::White);
            
            std::string controlsText = 
                "=== GAME CONTROLS ===\n\n"
                "MOVEMENT:\n"
                "  - Arrow Keys / WASD: Move ship\n"
                "  - Space: Shoot\n"
                "  - Shift: Special weapon\n\n"
                "MENU:\n"
                "  - Enter/Space: Select\n"
                "  - ESC: Back to menu\n"
                "  - F11: Toggle fullscreen\n\n"
                "Click HIDE CONTROLS to return";
            
            controlsInfo.setString(controlsText);
            
            // Position in center-left
            auto windowSize = _windowManager.getSize();
            controlsInfo.setPosition(50, windowSize.y * 0.2f);
            
            // Draw semi-transparent background
            sf::RectangleShape background;
            background.setSize(sf::Vector2f(windowSize.x - 100, windowSize.y * 0.6f));
            background.setPosition(25, windowSize.y * 0.15f);
            background.setFillColor(sf::Color(0, 0, 0, 150)); // Semi-transparent black
            
            window.draw(background);
            window.draw(controlsInfo);
        }
    }

    void OptionsState::cycleVolume() {
        _volumeLevel = (_volumeLevel + 1) % 5; // Cycle through 0-4
        const std::vector<int> volumeValues = {0, 25, 50, 75, 100};
        
        // Update audio manager volumes
        float newVolume = static_cast<float>(volumeValues[_volumeLevel]);
        AudioManager::getInstance().setMusicVolume(newVolume);
        AudioManager::getInstance().setSoundVolume(newVolume);
        
        // Recreate buttons to update text
        createButtons();
    }

    void OptionsState::cycleResolution() {
        const std::vector<std::string> resolutions = {"800x600", "1024x768", "1280x720", "1920x1080"};
        _resolutionIndex = (_resolutionIndex + 1) % resolutions.size();
        
        // Recreate buttons to update text
        createButtons();
    }

    void OptionsState::toggleControlsDisplay() {
        _showingControls = !_showingControls;
        
        // Recreate buttons to update text
        createButtons();
    }

} // namespace client
