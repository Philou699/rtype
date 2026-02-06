/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Game State Management System Implementation
*/

#include "engine/GameState.hpp"

namespace engine {

    void GameStateManager::pushState(std::unique_ptr<GameState> state) {
        _states.push_back(std::move(state));
    }

    void GameStateManager::popState() {
        if (!_states.empty()) {
            _states.pop_back();
        }
    }

    void GameStateManager::changeState(std::unique_ptr<GameState> state) {
        _states.clear();
        _states.push_back(std::move(state));
    }

    void GameStateManager::update(entt::registry& registry, float deltaTime) {
        if (!_states.empty()) {
            _states.back()->update(registry, deltaTime);
        }
    }

    GameState* GameStateManager::getCurrentState() const {
        return _states.empty() ? nullptr : _states.back().get();
    }

    bool GameStateManager::hasState() const {
        return !_states.empty();
    }

} // namespace engine
