/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** RenderSystemWrapper implementation
*/

#include "engine/systems/RenderSystemWrapper.hpp"

namespace engine::systems {

    RenderSystemWrapper::RenderSystemWrapper(RenderSystem& renderSystem)
        : _renderSystem(renderSystem)
    {
    }

    void RenderSystemWrapper::update(entt::registry& registry, float deltaTime)
    {
        // Call the wrapped RenderSystem's render method
        _renderSystem.render(registry, deltaTime);
    }

} // namespace engine::systems


