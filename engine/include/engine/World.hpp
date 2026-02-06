/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** World - Main ECS manager
*/

#pragma once

#include <entt/entt.hpp>
#include <vector>
#include <memory>
#include "engine/Entity.hpp"
#include "engine/ISystem.hpp"

namespace engine {

    /**
     * @brief World class - Main ECS manager
     *
     * The World class manages the ECS registry and provides
     * methods to create and manage entities, register systems,
     * and execute the game loop (update/render).
     */
    class World {
    public:
        World();
        ~World();

        /**
         * @brief Create a new entity
         * @return The newly created entity
         */
        Entity createEntity();

        /**
         * @brief Destroy an entity and all its components
         * @param entity The entity to destroy
         */
        void destroyEntity(Entity entity);

        /**
         * @brief Check if an entity is valid
         * @param entity The entity to check
         * @return true if the entity exists, false otherwise
         */
        bool isValid(Entity entity) const;

        /**
         * @brief Get access to the underlying EnTT registry
         * @return Reference to the registry
         */
        entt::registry& getRegistry();
        const entt::registry& getRegistry() const;

        /**
         * @brief Register a system to be executed each frame
         * @param system Unique pointer to the system to register
         *
         * Systems are executed in the order they are registered.
         * The World takes ownership of the system.
         */
        void registerSystem(std::unique_ptr<ISystem> system);

        /**
         * @brief Set the render system (separate from update systems)
         * @param renderSystemWrapper Unique pointer to the render system wrapper
         *
         * The render system is called separately in render() method.
         * This allows separation between game logic (update) and rendering.
         */
        void setRenderSystem(std::unique_ptr<ISystem> renderSystemWrapper);

        /**
         * @brief Update all registered systems
         * @param deltaTime Time elapsed since last frame (in seconds)
         *
         * This method executes all registered systems in order.
         * Should be called once per frame.
         */
        void update(float deltaTime);

        /**
         * @brief Render all entities (client-side only)
         * @param deltaTime Time elapsed since last frame (in seconds)
         *
         * This method calls the RenderSystemWrapper if registered as a system.
         * The RenderSystemWrapper will use the RenderSystem implementation
         * to render all entities with Position and Sprite components.
         */
        void render(float deltaTime = 0.0f);

    private:
        entt::registry _registry;
        std::vector<std::unique_ptr<ISystem>> _systems;
        std::unique_ptr<ISystem> _renderSystem;  // Separate render system
    };
}
