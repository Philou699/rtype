/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay State - Visual Effects Implementation
*/

#include "client/GameplayState.hpp"
#include "client/AudioManager.hpp"
#include "engine/components/Explosion.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/PowerUp.hpp"
#include "engine/components/PowerUpEffect.hpp"
#include "engine/components/Velocity.hpp"
#include <iostream>
#include <cstdlib>

namespace client {

void GameplayState::createExplosion(float x, float y, float scale) {
  auto &registry = _world.getRegistry();

  auto explosionEntity = _world.createEntity();

  registry.emplace<engine::components::Position>(explosionEntity, x, y);
  registry.emplace<engine::components::Explosion>(
      explosionEntity, engine::components::Explosion::Type::SMALL, 0.5f);

  auto &sprite = registry.emplace<engine::components::Sprite>(explosionEntity);
  sprite.textureId = "explosion";
  sprite.sourceRect = engine::components::Sprite::Rectangle(130, 0, 30, 35);
  sprite.scaleX = scale;
  sprite.scaleY = scale;
  sprite.visible = true;
  sprite.layer = 10;
  sprite.animated = true;

  auto &audioManager = AudioManager::getInstance();
  if (scale >= 3.5f) {
    audioManager.playSound("boom");
  } else {
    audioManager.playSound("destroy");
  }
}

void GameplayState::createBulletHitEffect(float x, float y) {
  auto &registry = _world.getRegistry();

  auto hitEntity = _world.createEntity();

  registry.emplace<engine::components::Position>(hitEntity, x, y);
  registry.emplace<engine::components::Explosion>(
      hitEntity, engine::components::Explosion::Type::BULLET_HIT, 0.15f);

  auto &sprite = registry.emplace<engine::components::Sprite>(hitEntity);
  sprite.textureId = "explosion";
  sprite.sourceRect = engine::components::Sprite::Rectangle(130, 0, 30, 35);
  sprite.scaleX = 0.8f;
  sprite.scaleY = 0.8f;
  sprite.visible = true;
  sprite.layer = 10;
  sprite.animated = false;

  auto &audioManager = AudioManager::getInstance();
  audioManager.playSound("pixel_explosion");
}

void GameplayState::createPowerUpEffect(
    engine::components::PowerUp::Type type) {
  if (!_hasLocalPlayer || !_world.isValid(_localPlayerEntity)) {
    return;
  }

  auto &registry = _world.getRegistry();

  engine::components::PowerUpEffect::Type effectType;
  if (type == engine::components::PowerUp::Type::SPEED) {
    effectType = engine::components::PowerUpEffect::Type::SPEED;
  } else if (type == engine::components::PowerUp::Type::FIRE_RATE) {
    effectType = engine::components::PowerUpEffect::Type::FIRE_RATE;
  } else {
    return;
  }

  auto *existingEffect =
      registry.try_get<engine::components::PowerUpEffect>(_localPlayerEntity);

  if (existingEffect && existingEffect->type == effectType) {
    existingEffect->lifetime = 5.0f;
    return;
  }

  registry.emplace_or_replace<engine::components::PowerUpEffect>(
      _localPlayerEntity, effectType, 5.0f);
}

void GameplayState::updatePowerUpEffects(entt::registry &registry,
                                         float deltaTime) {
  if (!_hasLocalPlayer || !_world.isValid(_localPlayerEntity)) {
    return;
  }

  auto *effect =
      registry.try_get<engine::components::PowerUpEffect>(_localPlayerEntity);
  if (!effect) {
    return;
  }

  effect->lifetime -= deltaTime;
  if (effect->lifetime <= 0.0f) {
    registry.remove<engine::components::PowerUpEffect>(_localPlayerEntity);
    return;
  }

  if (effect->type == engine::components::PowerUpEffect::Type::SPEED) {
    auto *pos =
        registry.try_get<engine::components::Position>(_localPlayerEntity);
    auto *vel =
        registry.try_get<engine::components::Velocity>(_localPlayerEntity);

    if (pos && vel) {
      static float particleSpawnTimer = 0.0f;
      particleSpawnTimer += deltaTime;

      if (particleSpawnTimer >= 0.05f &&
          effect->particleCount < effect->MAX_PARTICLES) {
        particleSpawnTimer = 0.0f;

        auto &particle = effect->particles[effect->particleCount];
        particle.x = -20.0f;
        particle.y = (std::rand() % 40) - 20.0f;
        particle.vx = -100.0f - (std::rand() % 100);
        particle.vy = (std::rand() % 40) - 20.0f;
        particle.life = 1.0f;
        effect->particleCount++;
      }

      for (int i = 0; i < effect->particleCount; ++i) {
        auto &particle = effect->particles[i];
        if (particle.life > 0.0f) {
          particle.x += particle.vx * deltaTime;
          particle.y += particle.vy * deltaTime;
          particle.life -= deltaTime * 2.0f;

          if (particle.life <= 0.0f) {
            std::swap(particle, effect->particles[effect->particleCount - 1]);
            effect->particleCount--;
            i--;
          }
        }
      }
    }
  }
}

void GameplayState::renderPowerUpEffects(entt::registry &registry) {
  if (!_hasLocalPlayer || !_world.isValid(_localPlayerEntity)) {
    return;
  }

  auto *effect =
      registry.try_get<engine::components::PowerUpEffect>(_localPlayerEntity);
  if (!effect) {
    return;
  }

  auto *pos =
      registry.try_get<engine::components::Position>(_localPlayerEntity);
  if (!pos) {
    return;
  }

  auto &window = _windowManager.getWindow();
  sf::View currentView = window.getView();

  if (effect->type == engine::components::PowerUpEffect::Type::SPEED) {
    for (int i = 0; i < effect->particleCount; ++i) {
      const auto &particle = effect->particles[i];
      if (particle.life > 0.0f) {
        float alpha = particle.life * 255.0f;
        sf::Color particleColor(100, 200, 255, static_cast<sf::Uint8>(alpha));

        sf::CircleShape particleShape(4.0f);
        particleShape.setPosition(pos->x + particle.x, pos->y + particle.y);
        particleShape.setFillColor(particleColor);
        window.draw(particleShape);
      }
    }
  }

  window.setView(currentView);
}

void GameplayState::renderPowerUpEffects() {
  auto &worldRegistry = _world.getRegistry();
  renderPowerUpEffects(worldRegistry);
}

} // namespace client

