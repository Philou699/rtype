/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** WindowManager implementation
*/

#include "client/WindowManager.hpp"
#include <iostream>

namespace client {

    WindowManager::WindowManager()
        : _width(800), _height(600), _title("R-Type Client"), _style(sf::Style::Default) {
    }

    WindowManager::WindowManager(unsigned int width, unsigned int height, 
                               const std::string& title, sf::Uint32 style)
        : _width(width), _height(height), _title(title), _style(style), _isFullscreen(false) {
        create(width, height, title, style);
    }

    bool WindowManager::create(unsigned int width, unsigned int height, 
                             const std::string& title, sf::Uint32 style) {
        _width = width;
        _height = height;
        _title = title;
        _style = style;

        try {
            _window.create(sf::VideoMode({width, height}), title, style);
            
            // Register default resize handler
            registerEventCallback(sf::Event::Resized, 
                [this](const sf::Event& event) { _handleResize(event); });
                
            return true;
        } catch (const std::exception& e) {
            std::cerr << "Failed to create window: " << e.what() << std::endl;
            return false;
        }
    }

    void WindowManager::close() {
        _window.close();
    }

    bool WindowManager::isOpen() const {
        return _window.isOpen();
    }

    void WindowManager::processEvents() {
        sf::Event event;
        while (_window.pollEvent(event)) {
            // Call registered callbacks for this event type
            auto it = _eventCallbacks.find(event.type);
            if (it != _eventCallbacks.end()) {
                for (const auto& callback : it->second) {
                    callback(event);
                }
            }
        }
    }

    void WindowManager::clear(const sf::Color& color) {
        _window.clear(color);
    }

    void WindowManager::display() {
        _window.display();
    }

    void WindowManager::setFramerateLimit(unsigned int limit) {
        _window.setFramerateLimit(limit);
    }

    void WindowManager::setVerticalSyncEnabled(bool enabled) {
        _window.setVerticalSyncEnabled(enabled);
    }

    sf::Vector2u WindowManager::getSize() const {
        return _window.getSize();
    }

    float WindowManager::getAspectRatio() const {
        const auto size = getSize();
        return static_cast<float>(size.x) / static_cast<float>(size.y);
    }

    size_t WindowManager::registerEventCallback(sf::Event::EventType eventType, EventCallback callback) {
        _eventCallbacks[eventType].push_back(callback);
        return _eventCallbacks[eventType].size() - 1; // Return index as ID
    }
    
    void WindowManager::clearEventCallbacks(sf::Event::EventType eventType) {
        _eventCallbacks[eventType].clear();
    }

    void WindowManager::draw(const sf::Drawable& drawable, const sf::RenderStates& states) {
        _window.draw(drawable, states);
    }

    void WindowManager::_handleResize(const sf::Event& event) {
        // Update window view to maintain aspect ratio
        sf::FloatRect visibleArea(0, 0, static_cast<float>(event.size.width), 
                                          static_cast<float>(event.size.height));
        _window.setView(sf::View(visibleArea));
        
        // Update stored dimensions
        _width = event.size.width;
        _height = event.size.height;
    }

    void WindowManager::toggleFullscreen() {
        _isFullscreen = !_isFullscreen;
        
        if (_isFullscreen) {
            // Switch to fullscreen
            _window.create(sf::VideoMode::getDesktopMode(), _title, sf::Style::Fullscreen);
        } else {
            // Switch back to windowed mode
            _window.create(sf::VideoMode(_width, _height), _title, _style);
        }
        
        // Re-register resize callback since window was recreated
        registerEventCallback(sf::Event::Resized, 
            [this](const sf::Event& event) { _handleResize(event); });
    }

} // namespace client
