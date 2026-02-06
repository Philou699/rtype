/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** RenderSystemWrapper - ECS System wrapper for RenderSystem interface
*/

#pragma once

#include "engine/ISystem.hpp"
#include "engine/systems/RenderSystem.hpp"
#include <memory>

namespace engine::systems {

    /**
     * @brief RenderSystemWrapper - Wraps a RenderSystem implementation as an ECS System
     *
     * This class bridges the gap between the abstract RenderSystem interface
     * and the ECS ISystem interface, allowing any RenderSystem implementation
     * to be used as an ECS system in the World.
     */
    class RenderSystemWrapper : public ISystem {
    public:
        /**
         * @brief Constructor
         * @param renderSystem Reference to the RenderSystem implementation to wrap
         */
        explicit RenderSystemWrapper(RenderSystem& renderSystem);

        /**
         * @brief Destructor
         */
        ~RenderSystemWrapper() override = default;

        /**
         * @brief Update the render system (called each frame)
         * @param registry The ECS registry containing all entities
         * @param deltaTime Time elapsed since last frame (in seconds)
         *
         * This method calls the wrapped RenderSystem's render() method
         * to render all entities with Position and Sprite components.
         */
        void update(entt::registry& registry, float deltaTime) override;

    private:
        RenderSystem& _renderSystem;
    };

} // namespace engine::systems


