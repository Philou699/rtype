/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Game State Management System
*/

#pragma once

#include <memory>
#include <entt/entt.hpp>

namespace engine {

    enum class GameStateType {
        MENU,
        OPTIONS,
        GAME,
        PAUSE,
        GAME_OVER
    };

    class GameState {
    public:
        virtual ~GameState() = default;

        virtual void enter(entt::registry& registry) = 0;
        virtual void exit(entt::registry& registry) = 0;
        virtual void update(entt::registry& registry, float deltaTime) = 0;
        virtual GameStateType getType() const = 0;
    };

    class GameStateManager {
    public:
        GameStateManager() = default;
        ~GameStateManager() = default;

        void pushState(std::unique_ptr<GameState> state);
        void popState();
        void changeState(std::unique_ptr<GameState> state);

        void update(entt::registry& registry, float deltaTime);

        GameState* getCurrentState() const;
        bool hasState() const;

    private:
        std::vector<std::unique_ptr<GameState>> _states;
    };

} // namespace engine
