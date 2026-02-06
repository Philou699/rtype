/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay State - Input Handling Implementation
*/

#include "client/GameplayState.hpp"
#include "client/AudioManager.hpp"
#include "engine/components/Velocity.hpp"
#include <SFML/Window/Keyboard.hpp>
#include <iostream>

namespace client {

void GameplayState::handleInput(float deltaTime) {
  if (!_networkManager.isConnected()) {
    return;
  }

  // Only handle input if the window has focus
  if (!_windowManager.getWindow().hasFocus()) {
    // Send empty input to stop player movement when window loses focus
    _networkManager.sendInput(0);
    return;
  }

  uint8_t inputFlags = 0;

  // Check keyboard input and build input flags
  // UP=1, DOWN=2, LEFT=4, RIGHT=8, SHOOT=16
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::W) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Up)) {
    inputFlags |= 1; // UP
  }
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::S) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Down)) {
    inputFlags |= 2; // DOWN
  }
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) {
    inputFlags |= 4; // LEFT
  }
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) {
    inputFlags |= 8; // RIGHT
  }

  // Handle shooting input with sound
  bool currentShootState = sf::Keyboard::isKeyPressed(sf::Keyboard::Space);
  if (currentShootState) {
    inputFlags |= 16; // SHOOT

    // Play sound only when key is first pressed (not held)
    if (!_previousShootState) {
      AudioManager &audioManager = AudioManager::getInstance();
      audioManager.playSound("pew");
    }
  }
  _previousShootState = currentShootState;

  // Handle charged shooting (Shift + Space with 5s cooldown)
  bool isShiftPressed = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) ||
                        sf::Keyboard::isKeyPressed(sf::Keyboard::RShift);

  // Update cooldown timer (always counting up from last use)
  if (_lastChargedShotTime >= 0.0f &&
      _lastChargedShotTime < _chargedShotCooldown) {
    _lastChargedShotTime += deltaTime;
  }

  // Check if charged shot is available (cooldown finished)
  bool canUseChargedShot = (_lastChargedShotTime < 0.0f) ||
                           (_lastChargedShotTime >= _chargedShotCooldown);

  // Check if player wants to use charged shot and it's available
  if (isShiftPressed && currentShootState && canUseChargedShot) {
    inputFlags |= 32;            // CHARGED_SHOOT flag
    _lastChargedShotTime = 0.0f; // Reset cooldown timer
  }

  // Handle F3 key toggle for latency display
  bool currentF3State = sf::Keyboard::isKeyPressed(sf::Keyboard::F3);
  if (currentF3State && !_previousF3State) {
    _showLatency = !_showLatency;
  }
  _previousF3State = currentF3State;

  // ============================================================
  // CLIENT-SIDE PREDICTION (pour améliorer la réactivité)
  // ============================================================
  // IMPORTANT: Les inputs sont TOUJOURS envoyés au serveur
  // Le serveur reste l'autorité absolue pour éviter la triche
  // La prédiction locale est juste pour améliorer l'expérience utilisateur
  // ============================================================

  // Appliquer la prédiction locale immédiatement (avant l'envoi au serveur)
  if (_hasLocalPlayer && _world.isValid(_localPlayerEntity)) {
    auto &worldRegistry = _world.getRegistry();
    auto *vel = worldRegistry.template try_get<engine::components::Velocity>(
        _localPlayerEntity);
    if (vel) {
      // Stocker l'input dans l'historique pour la réconciliation
      static float inputTimestamp = 0.0f;
      inputTimestamp += deltaTime;

      InputState inputState;
      inputState.inputFlags = inputFlags;
      inputState.timestamp = inputTimestamp;
      _inputHistory.push_back(inputState);

      // Garder seulement les 60 derniers inputs (environ 1 seconde à 60fps)
      if (_inputHistory.size() > 60) {
        _inputHistory.erase(_inputHistory.begin());
      }

      // Appliquer l'input localement immédiatement (prédiction)
      applyInputToPlayer(inputFlags, *vel);
    }
  }

  // ============================================================
  // ENVOI AU SERVEUR (OBLIGATOIRE - autorité serveur)
  // ============================================================
  // Les inputs sont TOUJOURS envoyés au serveur pour validation
  // Le serveur calcule les positions et les renvoie via UPDATE_ENTITY
  // Le client réconcilie ensuite avec les mises à jour serveur
  // ============================================================
  _networkManager.sendInput(inputFlags);
}

void GameplayState::applyInputToPlayer(uint8_t inputFlags,
                                       engine::components::Velocity &vel) {
  // Reset velocity first (same as server)
  vel.vx = 0.0f;
  vel.vy = 0.0f;

  // Apply movement based on input flags using speed from JSON config
  if (inputFlags & 1)
    vel.vy = -_playerSpeed; // UP
  if (inputFlags & 2)
    vel.vy = _playerSpeed; // DOWN
  if (inputFlags & 4)
    vel.vx = -_playerSpeed; // LEFT
  if (inputFlags & 8)
    vel.vx = _playerSpeed; // RIGHT
}

void GameplayState::reconcileWithServer(uint32_t entityId, float serverX,
                                        float serverY, float serverVx,
                                        float serverVy) {
  if (!_hasLocalPlayer || !_world.isValid(_localPlayerEntity)) {
    return;
  }

  auto &registry = _world.getRegistry();
  auto *pos = registry.template try_get<engine::components::Position>(
      _localPlayerEntity);
  auto *vel = registry.template try_get<engine::components::Velocity>(
      _localPlayerEntity);

  if (!pos || !vel) {
    return;
  }

  // IMPORTANT: Le serveur est l'autorité absolue
  // On calcule la différence entre notre prédiction et la position serveur
  float diffX = std::abs(pos->x - serverX);
  float diffY = std::abs(pos->y - serverY);

  // Threshold pour la réconciliation (si différence trop grande, snap vers
  // serveur)
  const float RECONCILE_THRESHOLD = 50.0f; // pixels

  if (diffX > RECONCILE_THRESHOLD || diffY > RECONCILE_THRESHOLD) {
    // Grande différence: le serveur a la priorité absolue
    // On snap vers la position serveur et on nettoie l'historique
    pos->x = serverX;
    pos->y = serverY;
    vel->vx = serverVx;
    vel->vy = serverVy;
    _inputHistory.clear();

    // Log seulement si différence vraiment importante (éviter spam)
    if (diffX > 100.0f || diffY > 100.0f) {
      std::cout
          << "[GameplayState] Réconciliation: snap vers position serveur ("
          << serverX << ", " << serverY << ") - diff: (" << diffX << ", "
          << diffY << ")" << std::endl;
    }
  } else {
    // Petite différence: correction douce pour éviter les saccades
    // On interpole progressivement vers la position serveur
    const float CORRECTION_FACTOR =
        0.3f; // 30% correction par frame (plus rapide)
    pos->x += (serverX - pos->x) * CORRECTION_FACTOR;
    pos->y += (serverY - pos->y) * CORRECTION_FACTOR;

    // La vélocité doit toujours correspondre au serveur (autorité)
    vel->vx = serverVx;
    vel->vy = serverVy;
  }

  // Note: Le serveur reste toujours l'autorité finale
  // La prédiction côté client est juste pour améliorer la réactivité
  // mais le serveur peut toujours corriger si nécessaire
}

void GameplayState::applyLocalPrediction(uint8_t inputFlags, float deltaTime) {
  // Cette méthode est appelée automatiquement via handleInput et le
  // MovementSystem Elle est maintenue pour compatibilité mais le vrai travail
  // est fait dans applyInputToPlayer
}

void GameplayState::interpolateEntities(float deltaTime) {
  auto &registry = _world.getRegistry();
  constexpr uint32_t BULLET_ID_OFFSET = 10000;
  constexpr uint32_t ENEMY_ID_OFFSET = 20000;

  // Interpolate only remote players (not enemies or bullets - they update
  // directly)
  uint32_t myClientId = _networkManager.getClientId();

  for (auto it = _interpolationData.begin(); it != _interpolationData.end();) {
    uint32_t entityId = it->first;
    auto &interpData = it->second;

    // Skip local player (uses reconciliation instead)
    if (entityId == myClientId) {
      ++it;
      continue;
    }

    // Skip enemies and bullets (they update directly, no interpolation)
    if (entityId >= ENEMY_ID_OFFSET || entityId >= BULLET_ID_OFFSET) {
      it = _interpolationData.erase(it);
      continue;
    }

    // Find entity in registry
    auto entityIt = _networkEntities.find(entityId);
    if (entityIt == _networkEntities.end() ||
        !_world.isValid(entityIt->second)) {
      it = _interpolationData.erase(it);
      continue;
    }

    auto *pos = registry.template try_get<engine::components::Position>(
        entityIt->second);
    auto *vel = registry.template try_get<engine::components::Velocity>(
        entityIt->second);

    if (!pos || !vel) {
      ++it;
      continue;
    }

    // Update interpolation timer
    interpData.interpolationTime += deltaTime;

    // Calculate interpolation factor (0.0 = prev position, 1.0 = next position)
    // Reduce delay for more responsive movement (was 0.05f, now 0.033f for ~30
    // FPS sync)
    float delay = InterpolationData::INTERPOLATION_DELAY;
    float interpolationFactor =
        std::min(1.0f, (interpData.interpolationTime - delay) / 0.033f);
    interpolationFactor = std::max(0.0f, interpolationFactor);

    // Interpolate position
    pos->x = interpData.prevX +
             (interpData.nextX - interpData.prevX) * interpolationFactor;
    pos->y = interpData.prevY +
             (interpData.nextY - interpData.prevY) * interpolationFactor;

    // Velocity is always set to next velocity (no interpolation needed)
    vel->vx = interpData.nextVx;
    vel->vy = interpData.nextVy;

    // Clean up old interpolation data if we've reached the target
    if (interpolationFactor >= 1.0f && interpData.interpolationTime > 0.2f) {
      // Keep data for a bit longer in case of network issues
      if (interpData.interpolationTime > 1.0f) {
        it = _interpolationData.erase(it);
        continue;
      }
    }

    ++it;
  }
}

} // namespace client

