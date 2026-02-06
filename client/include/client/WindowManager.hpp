/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** WindowManager - SFML Window wrapper and event handler
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <string>
#include <functional>
#include <unordered_map>

namespace client {

    /**
     * @brief WindowManager class - Encapsulates SFML window management
     * 
     * This class provides a clean interface for window creation, event handling,
     * and basic window operations while abstracting SFML details.
     */
    class WindowManager {
    public:
        /**
         * @brief Event callback type for window events
         */
        using EventCallback = std::function<void(const sf::Event&)>;

        /**
         * @brief Construct WindowManager with default settings
         */
        WindowManager();

        /**
         * @brief Construct WindowManager with custom settings
         * @param width Window width
         * @param height Window height  
         * @param title Window title
         * @param style Window style flags
         */
        WindowManager(unsigned int width, unsigned int height, 
                     const std::string& title, 
                     sf::Uint32 style = sf::Style::Default);

        /**
         * @brief Destructor - automatically closes window
         */
        ~WindowManager() = default;

        /**
         * @brief Create and open the window
         * @param width Window width
         * @param height Window height
         * @param title Window title
         * @param style Window style flags
         * @return true if window created successfully
         */
        bool create(unsigned int width, unsigned int height, 
                   const std::string& title, 
                   sf::Uint32 style = sf::Style::Default);

        /**
         * @brief Close the window
         */
        void close();

        /**
         * @brief Check if window is open
         * @return true if window is open
         */
        bool isOpen() const;

        /**
         * @brief Poll and process window events
         * This method calls registered event callbacks
         */
        void processEvents();

        /**
         * @brief Clear window with specified color
         * @param color Clear color (default: black)
         */
        void clear(const sf::Color& color = sf::Color::Black);

        /**
         * @brief Display rendered content
         */
        void display();

        /**
         * @brief Set window framerate limit
         * @param limit FPS limit (0 = unlimited)
         */
        void setFramerateLimit(unsigned int limit);

        /**
         * @brief Enable or disable vertical sync
         * @param enabled VSync state
         */
        void setVerticalSyncEnabled(bool enabled);

        /**
         * @brief Get window size
         * @return Window size as Vector2u
         */
        sf::Vector2u getSize() const;

        /**
         * @brief Get aspect ratio
         * @return Width/Height ratio
         */
        float getAspectRatio() const;

        /**
         * @brief Register callback for specific event type
         * @param eventType SFML event type to listen for
         * @param callback Function to call when event occurs
         * @return ID that can be used to unregister the callback later
         */
        size_t registerEventCallback(sf::Event::EventType eventType, EventCallback callback);
        
        /**
         * @brief Clear all callbacks for a specific event type
         * @param eventType SFML event type to clear callbacks for
         */
        void clearEventCallbacks(sf::Event::EventType eventType);

        /**
         * @brief Get reference to underlying SFML window
         * @return Reference to sf::RenderWindow
         */
        sf::RenderWindow& getWindow() { return _window; }
        const sf::RenderWindow& getWindow() const { return _window; }

        /**
         * @brief Draw a drawable object to the window
         * @param drawable Object to draw
         * @param states Render states (optional)
         */
        void draw(const sf::Drawable& drawable, const sf::RenderStates& states = sf::RenderStates::Default);

        /**
         * @brief Toggle between fullscreen and windowed mode
         */
        void toggleFullscreen();

    private:
        sf::RenderWindow _window;
        std::unordered_map<sf::Event::EventType, std::vector<EventCallback>> _eventCallbacks;
        
        // Window properties
        unsigned int _width;
        unsigned int _height;
        std::string _title;
        sf::Uint32 _style;
        bool _isFullscreen;

        /**
         * @brief Handle window resize event
         * @param event Resize event
         */
        void _handleResize(const sf::Event& event);
    };

} // namespace client
