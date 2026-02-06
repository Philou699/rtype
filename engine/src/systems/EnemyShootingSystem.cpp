/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** EnemyShootingSystem implementation
*/

#include "engine/systems/EnemyShootingSystem.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/Player.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/Collision.hpp"
#include "engine/components/Sprite.hpp"
#include "engine/components/BossBehavior.hpp"
#include <nlohmann/json.hpp>
#include <entt/entt.hpp>
#include <cmath>
#include <limits>

using engine::components::Position;
using engine::components::Velocity;
using engine::components::Enemy;
using engine::components::Player;
using engine::components::Bullet;
using engine::components::Collision;
using engine::components::Sprite;
using engine::components::BossBehavior;
using engine::components::BossAttackPattern;

namespace engine {

    EnemyShootingSystem::EnemyShootingSystem() {
        // Default bullet config
        _bulletConfig = nlohmann::json::object();
    }

    void EnemyShootingSystem::setBulletConfig(const nlohmann::json& bulletConfig) {
        _bulletConfig = bulletConfig;
    }

    void EnemyShootingSystem::update(entt::registry& registry, float deltaTime) {
        // Get all enemies
        auto enemyView = registry.view<Position, Enemy>();

        for (auto enemyEntity : enemyView) {
            auto& enemyPos = enemyView.get<Position>(enemyEntity);
            auto& enemy = enemyView.get<Enemy>(enemyEntity);

            // Check if this enemy is a boss with special behavior
            auto* bossBehavior = registry.try_get<BossBehavior>(enemyEntity);
            
            // Handle rapid fire pattern (needs continuous updates)
            if (bossBehavior && bossBehavior->attackPattern == BossAttackPattern::RAPID_FIRE) {
                if (bossBehavior->rapidFireShotsRemaining > 0) {
                    bossBehavior->rapidFireTimer += deltaTime;
                    if (bossBehavior->rapidFireTimer >= bossBehavior->rapidFireDelay) {
                        const Position* nearestPlayer = findNearestPlayer(registry, enemyPos);
                        if (nearestPlayer) {
                            auto direction = calculateDirection(enemyPos, *nearestPlayer);
                            float bulletSpeed = _bulletConfig.contains("speed")
                                                ? _bulletConfig["speed"].get<float>()
                                                : 500.0f;
                            createEnemyBullet(registry, enemyEntity, enemyPos, direction, bulletSpeed);
                            bossBehavior->rapidFireShotsRemaining--;
                            bossBehavior->rapidFireTimer = 0.0f;
                        }
                    }
                    continue; // Skip normal shooting logic for rapid fire
                }
            }

            // Update shoot timer
            enemy.shootTimer += deltaTime;

            // Check if it's time to shoot
            if (enemy.shootTimer >= enemy.shootInterval) {
                // Find nearest player
                const Position* nearestPlayer = findNearestPlayer(registry, enemyPos);

                if (nearestPlayer) {
                    // Calculate direction to player
                    auto direction = calculateDirection(enemyPos, *nearestPlayer);

                    // Get bullet speed from config or use default
                    float bulletSpeed = _bulletConfig.contains("speed")
                                        ? _bulletConfig["speed"].get<float>()
                                        : 500.0f;

                    // Handle boss special attacks
                    if (bossBehavior && bossBehavior->attackPattern != BossAttackPattern::NORMAL) {
                        handleBossAttack(registry, enemyEntity, enemyPos, direction, bulletSpeed, *bossBehavior, deltaTime);
                    } else {
                        // Normal enemy shooting
                        createEnemyBullet(registry, enemyEntity, enemyPos, direction, bulletSpeed);
                    }

                    // Reset timer
                    enemy.shootTimer = 0.0f;
                }
            }
        }
    }

    const Position* EnemyShootingSystem::findNearestPlayer(
        entt::registry& registry,
        const Position& enemyPos) const {
        
        auto playerView = registry.view<Position, Player>();
        
        const Position* nearest = nullptr;
        float minDistance = std::numeric_limits<float>::max();

        for (auto playerEntity : playerView) {
            const auto& playerPos = playerView.get<Position>(playerEntity);
            
            // Calculate distance
            float dx = playerPos.x - enemyPos.x;
            float dy = playerPos.y - enemyPos.y;
            float distance = std::sqrt(dx * dx + dy * dy);

            if (distance < minDistance) {
                minDistance = distance;
                nearest = &playerPos;
            }
        }

        return nearest;
    }

    std::pair<float, float> EnemyShootingSystem::calculateDirection(
        const Position& from,
        const Position& to) const {
        
        float dx = to.x - from.x;
        float dy = to.y - from.y;
        
        // Calculate distance
        float distance = std::sqrt(dx * dx + dy * dy);
        
        // Normalize (avoid division by zero)
        if (distance > 0.001f) {
            dx /= distance;
            dy /= distance;
        } else {
            // If too close, shoot left (towards player's general direction)
            dx = -1.0f;
            dy = 0.0f;
        }

        return {dx, dy};
    }

    void EnemyShootingSystem::createEnemyBullet(
        entt::registry& registry,
        entt::entity enemyEntity,
        const Position& enemyPos,
        const std::pair<float, float>& direction,
        float bulletSpeed) {
        
        // Create bullet entity
        auto bulletEntity = registry.create();

        // Get owner ID
        uint32_t ownerId = static_cast<uint32_t>(entt::to_integral(enemyEntity));

        // Get bullet properties from config with defaults
        float bulletLifetime = _bulletConfig.contains("lifetime")
                               ? _bulletConfig["lifetime"].get<float>()
                               : 5.0f;
        int bulletDamage = _bulletConfig.contains("damage")
                           ? _bulletConfig["damage"].get<int>()
                           : 10;

        // Get offset from config (for enemy bullets, we might want to shoot from center)
        float offsetX = _bulletConfig.contains("offsetX")
                        ? _bulletConfig["offsetX"].get<float>()
                        : 0.0f;
        float offsetY = _bulletConfig.contains("offsetY")
                        ? _bulletConfig["offsetY"].get<float>()
                        : 0.0f;

        // Position: at enemy position with offset
        float bulletX = enemyPos.x + offsetX;
        float bulletY = enemyPos.y + offsetY;

        // Velocity: in direction of player
        float vx = direction.first * bulletSpeed;
        float vy = direction.second * bulletSpeed;

        // Add components
        registry.emplace<Position>(bulletEntity, bulletX, bulletY);
        registry.emplace<Velocity>(bulletEntity, vx, vy);
        registry.emplace<Bullet>(
            bulletEntity, bulletDamage, bulletLifetime, ownerId, bulletSpeed, false); // false = enemy bullet

        // Add collision component from config
        if (_bulletConfig.contains("collision")) {
            const auto& collisionConfig = _bulletConfig["collision"];
            float width = collisionConfig.contains("width")
                          ? collisionConfig["width"].get<float>()
                          : 10.0f;
            float height = collisionConfig.contains("height")
                           ? collisionConfig["height"].get<float>()
                           : 10.0f;
            int layer = collisionConfig.contains("layer")
                        ? collisionConfig["layer"].get<int>()
                        : 2;
            registry.emplace<Collision>(bulletEntity, width, height, layer);
        } else {
            registry.emplace<Collision>(bulletEntity, 10.0f, 10.0f, 2);
        }

        // Add sprite component from config
        Sprite bulletSprite;
        if (_bulletConfig.contains("sprite")) {
            const auto& spriteConfig = _bulletConfig["sprite"];

            // Texture
            if (spriteConfig.contains("texture")) {
                bulletSprite.textureId = spriteConfig["texture"].get<std::string>();
            } else if (spriteConfig.contains("textureId")) {
                bulletSprite.textureId = spriteConfig["textureId"].get<std::string>();
            } else {
                bulletSprite.textureId = "bullet";
            }

            // Source rectangle
            if (spriteConfig.contains("rect")) {
                const auto& rect = spriteConfig["rect"];
                int x = rect.contains("x") ? rect["x"].get<int>() : 0;
                int y = rect.contains("y") ? rect["y"].get<int>() : 0;
                int width = rect.contains("width") ? rect["width"].get<int>() : 10;
                int height = rect.contains("height") ? rect["height"].get<int>() : 10;
                bulletSprite.sourceRect = Sprite::Rectangle(x, y, width, height);
            }

            // Scale
            if (spriteConfig.contains("scaleX")) {
                bulletSprite.scaleX = spriteConfig["scaleX"].get<float>();
            }
            if (spriteConfig.contains("scaleY")) {
                bulletSprite.scaleY = spriteConfig["scaleY"].get<float>();
            }

            // Layer
            if (spriteConfig.contains("layer")) {
                bulletSprite.layer = spriteConfig["layer"].get<int>();
            }

            // Visibility
            if (spriteConfig.contains("visible")) {
                bulletSprite.visible = spriteConfig["visible"].get<bool>();
            }
        } else {
            bulletSprite.textureId = "bullet";
        }

        registry.emplace<Sprite>(bulletEntity, bulletSprite);
    }

    void EnemyShootingSystem::handleBossAttack(
        entt::registry& registry,
        entt::entity enemyEntity,
        const engine::components::Position& enemyPos,
        const std::pair<float, float>& baseDirection,
        float bulletSpeed,
        engine::components::BossBehavior& bossBehavior,
        float deltaTime) {
        
        switch (bossBehavior.attackPattern) {
            case BossAttackPattern::SPREAD:
                createSpreadShot(registry, enemyEntity, enemyPos, baseDirection, bulletSpeed, bossBehavior);
                break;
            case BossAttackPattern::TRIPLE:
                createTripleShot(registry, enemyEntity, enemyPos, baseDirection, bulletSpeed, bossBehavior);
                break;
            case BossAttackPattern::SPIRAL:
                createSpiralShot(registry, enemyEntity, enemyPos, bulletSpeed, bossBehavior);
                break;
            case BossAttackPattern::WAVE:
                createWaveShot(registry, enemyEntity, enemyPos, baseDirection, bulletSpeed, bossBehavior);
                break;
            case BossAttackPattern::RAPID_FIRE:
                // Start rapid fire burst
                bossBehavior.rapidFireShotsRemaining = bossBehavior.rapidFireCount;
                bossBehavior.rapidFireTimer = 0.0f;
                // Fire first shot immediately
                createEnemyBullet(registry, enemyEntity, enemyPos, baseDirection, bulletSpeed);
                bossBehavior.rapidFireShotsRemaining--;
                break;
            default:
                // Fallback to normal shot
                createEnemyBullet(registry, enemyEntity, enemyPos, baseDirection, bulletSpeed);
                break;
        }
    }

    void EnemyShootingSystem::createSpreadShot(
        entt::registry& registry,
        entt::entity enemyEntity,
        const engine::components::Position& enemyPos,
        const std::pair<float, float>& baseDirection,
        float bulletSpeed,
        const engine::components::BossBehavior& bossBehavior) {
        
        int bulletCount = bossBehavior.spreadBulletCount;
        float totalAngle = bossBehavior.spreadAngle;
        
        // Calculate angle step
        float angleStep = totalAngle / (bulletCount - 1);
        float startAngle = -totalAngle / 2.0f;
        
        // Create bullets in fan pattern
        for (int i = 0; i < bulletCount; i++) {
            float angle = startAngle + (angleStep * i);
            auto direction = rotateDirection(baseDirection, angle);
            createEnemyBullet(registry, enemyEntity, enemyPos, direction, bulletSpeed);
        }
    }

    void EnemyShootingSystem::createTripleShot(
        entt::registry& registry,
        entt::entity enemyEntity,
        const engine::components::Position& enemyPos,
        const std::pair<float, float>& baseDirection,
        float bulletSpeed,
        const engine::components::BossBehavior& bossBehavior) {
        
        float spacing = bossBehavior.tripleSpacing;
        
        // Calculate perpendicular direction for spacing
        float perpX = -baseDirection.second;
        float perpY = baseDirection.first;
        
        // Create three bullets: center, top, bottom
        createEnemyBullet(registry, enemyEntity, enemyPos, baseDirection, bulletSpeed);
        
        // Top bullet
        Position topPos = enemyPos;
        topPos.y -= spacing;
        createEnemyBullet(registry, enemyEntity, topPos, baseDirection, bulletSpeed);
        
        // Bottom bullet
        Position bottomPos = enemyPos;
        bottomPos.y += spacing;
        createEnemyBullet(registry, enemyEntity, bottomPos, baseDirection, bulletSpeed);
    }

    void EnemyShootingSystem::createSpiralShot(
        entt::registry& registry,
        entt::entity enemyEntity,
        const engine::components::Position& enemyPos,
        float bulletSpeed,
        engine::components::BossBehavior& bossBehavior) {
        
        // Use spiral angle to create rotating pattern
        // Start with direction pointing left (towards player)
        std::pair<float, float> baseDir(-1.0f, 0.0f);
        auto direction = rotateDirection(baseDir, bossBehavior.spiralAngle);
        
        createEnemyBullet(registry, enemyEntity, enemyPos, direction, bulletSpeed);
        
        // Update spiral angle for next shot
        bossBehavior.spiralAngle += bossBehavior.spiralAngleIncrement;
        if (bossBehavior.spiralAngle >= 360.0f) {
            bossBehavior.spiralAngle -= 360.0f;
        }
    }

    void EnemyShootingSystem::createWaveShot(
        entt::registry& registry,
        entt::entity enemyEntity,
        const engine::components::Position& enemyPos,
        const std::pair<float, float>& baseDirection,
        float bulletSpeed,
        engine::components::BossBehavior& bossBehavior) {
        
        // Create wave pattern by adding perpendicular offset
        float waveOffset = bossBehavior.waveAmplitude * 
                          std::sin(bossBehavior.wavePhase * bossBehavior.waveFrequency);
        
        // Calculate perpendicular direction
        float perpX = -baseDirection.second;
        float perpY = baseDirection.first;
        
        // Apply wave offset to direction
        float waveX = baseDirection.first + (perpX * waveOffset * 0.1f);
        float waveY = baseDirection.second + (perpY * waveOffset * 0.1f);
        
        // Normalize
        float length = std::sqrt(waveX * waveX + waveY * waveY);
        if (length > 0.001f) {
            waveX /= length;
            waveY /= length;
        }
        
        std::pair<float, float> waveDirection(waveX, waveY);
        createEnemyBullet(registry, enemyEntity, enemyPos, waveDirection, bulletSpeed);
        
        // Update wave phase
        bossBehavior.wavePhase += 0.1f;
        const float TWO_PI = 2.0f * 3.14159265358979323846f;
        if (bossBehavior.wavePhase >= TWO_PI) {
            bossBehavior.wavePhase -= TWO_PI;
        }
    }

    std::pair<float, float> EnemyShootingSystem::rotateDirection(
        const std::pair<float, float>& direction,
        float angleDegrees) const {
        
        // Convert angle to radians
        const float PI = 3.14159265358979323846f;
        float angleRad = angleDegrees * PI / 180.0f;
        
        // Rotation matrix
        float cosA = std::cos(angleRad);
        float sinA = std::sin(angleRad);
        
        float rotatedX = direction.first * cosA - direction.second * sinA;
        float rotatedY = direction.first * sinA + direction.second * cosA;
        
        return {rotatedX, rotatedY};
    }

} // namespace engine
