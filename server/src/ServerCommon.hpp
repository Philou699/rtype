/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Server - Common Declarations
*/

#pragma once

// Forward declarations (before includes to avoid ambiguity)
namespace rtype {
struct NetworkMessage;  // Defined in MessageQueue.hpp
}
namespace engine {
class WeaponSystem;
}

#include "ClientManager.hpp"
#include "Protocol.hpp"
#include "UdpServer.hpp"
#include "MessageQueue.hpp"  // Include for NetworkMessage definition
#include "engine/World.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/components/Position.hpp"
#include <asio/ip/udp.hpp>
#include <atomic>
#include <chrono>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <nlohmann/json.hpp>

using namespace rtype;
using namespace rtype::protocol;

// Global flag for graceful shutdown
extern std::atomic<bool> running;

// Lag compensation
struct PositionSnapshot {
  float x, y;
  float vx, vy;
  std::chrono::steady_clock::time_point timestamp;
};

extern std::map<uint32_t, std::deque<PositionSnapshot>> playerPositionHistory;
extern std::mutex positionHistoryMutex;
extern const std::chrono::milliseconds MAX_HISTORY_DURATION;
extern const std::chrono::milliseconds SNAPSHOT_INTERVAL;

// Pong game constants and state (defined in main.cpp)
extern const float PONG_SCREEN_WIDTH;
extern const float PONG_SCREEN_HEIGHT;
extern const float PONG_PADDLE_WIDTH;
extern const float PONG_PADDLE_HEIGHT;
extern const float PONG_BALL_SIZE;
extern const float PONG_PADDLE_SPEED;
extern const float PONG_BALL_SPEED;
extern const float PONG_PADDLE_MARGIN;
extern const int PONG_WIN_SCORE;
extern const uint32_t PONG_PADDLE1_ID;
extern const uint32_t PONG_PADDLE2_ID;
extern const uint32_t PONG_BALL_ID;

struct PongGameState {
  bool active = false;
  entt::entity paddle1 = entt::null;
  entt::entity paddle2 = entt::null;
  entt::entity ball = entt::null;
  int score1 = 0;
  int score2 = 0;
  uint32_t player1ClientId = 0;
  uint32_t player2ClientId = 0;
};

extern PongGameState pongState;
extern std::mutex pongMutex;

// Utility functions
void sendPacket(UdpServer &server, const Packet &packet,
                const asio::ip::udp::endpoint &endpoint);
void broadcastPacket(UdpServer &server, const Packet &packet,
                     const ClientManager &client_mgr, std::optional<uint8_t> game_mode = std::nullopt);

// Network thread
void networkThread(UdpServer &server);

// Signal handler
void signalHandler(int signal);

// Position history
engine::components::Position getPlayerPositionAtTime(uint32_t client_id, float lagMs);

// Synchronization
void synchronizeEntities(UdpServer &server, const ClientManager &client_mgr,
                         engine::World &world, uint32_t &sequence);

// Pong functions
void initPongGame(engine::World &world, ClientManager &client_mgr,
                  UdpServer &server, uint32_t &sequence);
void updatePongGame(float deltaTime, engine::World &world,
                    UdpServer &server, ClientManager &client_mgr, uint32_t &sequence);
void syncPongEntities(UdpServer &server, ClientManager &client_mgr,
                      engine::World &world, uint32_t &sequence);
void handlePongInput(uint32_t client_id, uint8_t input_flags, engine::World &world);

// Forward declarations for gameplay functions
struct PlayerConfig;
class CountPoint;
namespace engine {
  class CollisionSystem;
  namespace components {
    struct Position;
  }
  using Entity = entt::entity;
}

// Gameplay utility functions
PlayerConfig loadPlayerConfig(const engine::GameConfigLoader &configLoader);
engine::Entity createBullet(engine::World &world, engine::Entity ownerEntity,
                            const engine::components::Position &ownerPos,
                            const nlohmann::json &bulletConfig);
void handleEntityDestructions(engine::CollisionSystem &collisionSystem,
                              engine::World &world, UdpServer &server,
                              const ClientManager &client_mgr,
                              uint32_t &sequence, bool &bossKilled,
                              CountPoint &scoreSystem);

// Message handlers
namespace rtype {
class LobbyManager;
}
void handleConnect(const Packet &packet, const asio::ip::udp::endpoint &sender,
                   UdpServer &server, ClientManager &client_mgr,
                   uint32_t &sequence, engine::World &world,
                   const engine::GameConfigLoader &configLoader);
void handleDisconnect(const Packet &packet,
                      const asio::ip::udp::endpoint &sender, UdpServer &server,
                      ClientManager &client_mgr, rtype::LobbyManager &lobby_mgr,
                      uint32_t &sequence, engine::World &world);
void handleInput(const Packet &packet, const asio::ip::udp::endpoint &sender,
                 ClientManager &client_mgr, engine::World &world,
                 engine::WeaponSystem &weaponSystem, UdpServer &server,
                 uint32_t &sequence, const nlohmann::json &bulletConfig);
void handleHeartbeat(const Packet &packet,
                     const asio::ip::udp::endpoint &sender, UdpServer &server,
                     ClientManager &client_mgr, uint32_t &sequence);
void handleReady(const Packet &packet, const asio::ip::udp::endpoint &sender,
                 UdpServer &server, ClientManager &client_mgr,
                 uint32_t &sequence, std::function<void(uint8_t)> onStartGame);
void handleColorSelect(const Packet &packet,
                       const asio::ip::udp::endpoint &sender, UdpServer &server,
                       ClientManager &client_mgr, uint32_t &sequence);
void handleCreateLobby(const Packet &packet,
                       const asio::ip::udp::endpoint &sender, UdpServer &server,
                       rtype::LobbyManager &lobby_mgr, ClientManager &client_mgr,
                       uint32_t &sequence);
void handleJoinLobby(const Packet &packet,
                     const asio::ip::udp::endpoint &sender, UdpServer &server,
                     rtype::LobbyManager &lobby_mgr, ClientManager &client_mgr,
                     uint32_t &sequence, engine::World &world,
                     const engine::GameConfigLoader &configLoader);
void handleListLobbies(const Packet &packet,
                       const asio::ip::udp::endpoint &sender, UdpServer &server,
                       rtype::LobbyManager &lobby_mgr, uint32_t &sequence);
void processMessage(const NetworkMessage &msg, UdpServer &server,
                    ClientManager &client_mgr, rtype::LobbyManager &lobby_mgr,
                    uint32_t &sequence, engine::World &world,
                    engine::WeaponSystem &weaponSystem,
                    const nlohmann::json &bulletConfig,
                    std::function<void(uint8_t)> onStartGame,
                    const engine::GameConfigLoader &configLoader);

