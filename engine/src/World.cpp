/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** World implementation
*/

#include "engine/World.hpp"

namespace engine {

    World::World()
    {
    }

    World::~World()
    {
        // Systems will be automatically destroyed via unique_ptr
    }

    Entity World::createEntity()
    {
        return _registry.create();
    }

    void World::destroyEntity(Entity entity)
    {
        _registry.destroy(entity);
    }

    bool World::isValid(Entity entity) const
    {
        return _registry.valid(entity);
    }

    entt::registry& World::getRegistry()
    {
        return _registry;
    }

    const entt::registry& World::getRegistry() const
    {
        return _registry;
    }

    void World::registerSystem(std::unique_ptr<ISystem> system)
    {
        if (system) {
            _systems.push_back(std::move(system));
        }
    }

    void World::update(float deltaTime)
    {
        // Execute all registered systems in order
        for (auto& system : _systems) {
            if (system) {
                system->update(_registry, deltaTime);
            }
        }
    }

    void World::setRenderSystem(std::unique_ptr<ISystem> renderSystemWrapper)
    {
        _renderSystem = std::move(renderSystemWrapper);
    }

    void World::render(float deltaTime)
    {
        // Execute only the render system if it exists
        if (_renderSystem) {
            _renderSystem->update(_registry, deltaTime);
        }
    }

} // namespace engine
