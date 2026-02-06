/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Server - Message Handlers Implementation
*/

#include "ServerCommon.hpp"
#include "ServerGameplay.hpp"
#include "ClientManager.hpp"
#include "LobbyManager.hpp"
#include "Protocol.hpp"
#include "UdpServer.hpp"
#include "MessageQueue.hpp"
#include "count_point.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/GameFactory.hpp"
#include "engine/World.hpp"
#include "engine/components/Player.hpp"
#include "engine/components/Enemy.hpp"
#include "engine/components/Bullet.hpp"
#include "engine/components/Collision.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/systems/WeaponSystem.hpp"
#include "engine/systems/CollisionSystem.hpp"
#include <iostream>
#include <cstring>
#include <algorithm>
#include <functional>

using namespace rtype;
using namespace rtype::protocol;

void processMessage(const NetworkMessage &msg, UdpServer &server,
                    ClientManager &client_mgr, rtype::LobbyManager &lobby_mgr,
                    uint32_t &sequence, engine::World &world,
                    engine::WeaponSystem &weaponSystem,
                    const nlohmann::json &bulletConfig,
                    std::function<void(uint8_t)> onStartGame,
                    const engine::GameConfigLoader &configLoader) {
  try {
    // Deserialize packet
    Packet packet = Packet::deserialize(msg.data);
    // Validate packet
    if (!packet.validate()) {
      std::cerr << "[Protocol] Invalid packet from " << msg.sender << std::endl;
      return;
    }

    MessageType type = packet.getType();
    std::cout << "[Protocol] Received " << messageTypeToString(type) << " from "
              << msg.sender << std::endl;

    // Handle message based on type
    switch (type) {
    case MessageType::CONNECT:
      handleConnect(packet, msg.sender, server, client_mgr, sequence, world,
                    configLoader);
      break;

    case MessageType::DISCONNECT:
      handleDisconnect(packet, msg.sender, server, client_mgr, lobby_mgr,
                       sequence, world);
      break;

    case MessageType::INPUT:
      handleInput(packet, msg.sender, client_mgr, world, weaponSystem, server,
                  sequence, bulletConfig);
      break;

    case MessageType::HEARTBEAT:
      handleHeartbeat(packet, msg.sender, server, client_mgr, sequence);
      break;

    case MessageType::READY:
      handleReady(packet, msg.sender, server, client_mgr, sequence,
                  onStartGame);
      break;

    case MessageType::COLOR_SELECT:
      handleColorSelect(packet, msg.sender, server, client_mgr, sequence);
      break;

    case MessageType::CREATE_LOBBY:
      handleCreateLobby(packet, msg.sender, server, lobby_mgr, client_mgr,
                        sequence);
      break;

    case MessageType::JOIN_LOBBY:
      handleJoinLobby(packet, msg.sender, server, lobby_mgr, client_mgr,
                      sequence, world, configLoader);
      break;

    case MessageType::LIST_LOBBIES:
      handleListLobbies(packet, msg.sender, server, lobby_mgr, sequence);
      break;

    default:
      std::cerr << "[Protocol] Unhandled message type: "
                << messageTypeToString(type) << std::endl;
      break;
    }
  } catch (const std::exception &e) {
    std::cerr << "[Protocol] Error processing message: " << e.what()
              << std::endl;
  }
}

/**
 * @brief Handle CONNECT message
 */
void handleConnect(const Packet &packet, const asio::ip::udp::endpoint &sender,
                   UdpServer &server, ClientManager &client_mgr,
                   uint32_t &sequence, engine::World &world,
                   const engine::GameConfigLoader &configLoader) {
  try {
    auto msg = packet.getPayload<ConnectMessage>();

    std::cout << "[Protocol] CONNECT from " << sender
              << " (player: " << msg.player_name << ")" << std::endl;

    // Add client
    uint32_t client_id = client_mgr.addClient(sender, msg.player_name, msg.game_mode);

    // Load player config from JSON
    PlayerConfig playerConfig = loadPlayerConfig(configLoader);

    // Create entity
    auto entity = world.createEntity();
    world.getRegistry().emplace<engine::components::Position>(entity, 100.0f,
                                                              100.0f);
    world.getRegistry().emplace<engine::components::Velocity>(entity, 0.0f,
                                                              0.0f);
    world.getRegistry().emplace<engine::components::Player>(
        entity, playerConfig.speed, playerConfig.health);
    world.getRegistry().emplace<engine::components::Collision>(entity, 50.0f,
                                                               50.0f, 1);
    client_mgr.setEntityId(client_id, entity);

    std::cout << "[Protocol] Created player with speed=" << playerConfig.speed
              << ", health=" << playerConfig.health << std::endl;
    // Send CONNECT_ACK
    Packet ack_packet(MessageType::CONNECT_ACK, sequence++);
    ConnectAckMessage ack;
    ack.client_id = client_id;
    ack.success = 1;
    std::snprintf(ack.message, sizeof(ack.message), "Welcome %s!",
                  msg.player_name);
    ack_packet.setPayload(ack);

    sendPacket(server, ack_packet, sender);
    // Notify other clients
    Packet joined_packet(MessageType::PLAYER_JOINED, sequence++);
    PlayerJoinedMessage joined;
    joined.client_id = client_id;
    std::strncpy(joined.player_name, msg.player_name,
                 sizeof(joined.player_name) - 1);
    joined_packet.setPayload(joined);
    // Send to all OTHER clients in SAME GAME MODE
    auto clients = client_mgr.getAllClients();
    for (const auto &client : clients) {
      if (client.id != client_id && client.game_mode == msg.game_mode) {
        // Notify existing client about new player
        sendPacket(server, joined_packet, client.endpoint);

        // Notify new player about existing client
        Packet existing_packet(MessageType::PLAYER_JOINED, sequence++);
        PlayerJoinedMessage existing;
        existing.client_id = client.id;
        std::strncpy(existing.player_name, client.player_name.c_str(),
                     sizeof(existing.player_name) - 1);
        existing_packet.setPayload(existing);
        sendPacket(server, existing_packet, sender);

        // Notify new player about existing client's color
        uint8_t existingColor = client.color_index;
        if (existingColor != 255) {
          Packet color_packet(MessageType::COLOR_UPDATE, sequence++);
          ColorUpdateMessage color_msg;
          color_msg.client_id = client.id;
          color_msg.color_index = existingColor;
          color_msg.success = 1;
          color_packet.setPayload(color_msg);
          sendPacket(server, color_packet, sender);
          std::cout << "[Server] Sent existing color " << (int)existingColor
                    << " for player " << client.id << " to new player "
                    << client_id << std::endl;
        }
      }
    }

    // Synchronize existing enemies
    constexpr uint32_t ENEMY_ID_OFFSET = 20000;
    auto &registry = world.getRegistry();
    auto enemyView =
        registry
            .view<engine::components::Enemy, engine::components::Position>();
    for (auto entity : enemyView) {
      auto &enemy = enemyView.get<engine::components::Enemy>(entity);
      auto &pos = enemyView.get<engine::components::Position>(entity);

      Packet spawn_packet(MessageType::SPAWN_ENTITY, sequence++);
      SpawnEntityMessage spawn;
      spawn.entity_id =
          ENEMY_ID_OFFSET + static_cast<uint32_t>(entt::to_integral(entity));
      spawn.entity_type = 1; // Enemy
      spawn.pos_x = pos.x;
      spawn.pos_y = pos.y;
      std::strncpy(spawn.enemy_id, enemy.templateId.c_str(),
                   sizeof(spawn.enemy_id) - 1);
      spawn.enemy_id[sizeof(spawn.enemy_id) - 1] = '\0';
      spawn_packet.setPayload(spawn);

      sendPacket(server, spawn_packet, sender);
    }

    // Synchronize existing bullets
    constexpr uint32_t BULLET_ID_OFFSET = 10000;
    auto bulletView =
        registry
            .view<engine::components::Bullet, engine::components::Position>();
    for (auto entity : bulletView) {
      auto &pos = bulletView.get<engine::components::Position>(entity);

      Packet spawn_packet(MessageType::SPAWN_ENTITY, sequence++);
      SpawnEntityMessage spawn;
      spawn.entity_id =
          BULLET_ID_OFFSET + static_cast<uint32_t>(entt::to_integral(entity));
      spawn.entity_type = 2; // Bullet
      spawn.pos_x = pos.x;
      spawn.pos_y = pos.y;
      spawn.enemy_id[0] = '\0'; // No template ID for bullets
      spawn_packet.setPayload(spawn);

      sendPacket(server, spawn_packet, sender);
    }
  } catch (const std::exception &e) {
    std::cerr << "[Protocol] Error handling CONNECT: " << e.what() << std::endl;
  }
}

/**
 * @brief Handle DISCONNECT message
 */
void handleDisconnect(const Packet &packet,
                      const asio::ip::udp::endpoint &sender, UdpServer &server,
                      ClientManager &client_mgr, rtype::LobbyManager &lobby_mgr,
                      uint32_t &sequence, engine::World &world) {
  auto client_id_opt = client_mgr.getClientIdByEndpoint(sender);
  if (!client_id_opt) {
    return;
  }

  uint32_t client_id = *client_id_opt;
  std::cout << "[Protocol] DISCONNECT from client " << client_id << std::endl;

  // Remove client from lobby
  lobby_mgr.removeClient(client_id);

  // Destroy entity
  auto client = client_mgr.getClient(client_id);
  if (client && world.isValid(client->entity_id)) {
    world.destroyEntity(client->entity_id);
  }

  // Remove client
  uint8_t game_mode = client->game_mode;
  client_mgr.removeClient(client_id);

  // Reset Pong game state if a Pong player disconnects
  if (game_mode == 1) {
    std::lock_guard<std::mutex> lock(pongMutex);
    if (pongState.active &&
        (client_id == pongState.player1ClientId || client_id == pongState.player2ClientId)) {
      std::cout << "[Pong] Player " << client_id << " disconnected, resetting Pong game state" << std::endl;

      // Destroy Pong entities
      auto& registry = world.getRegistry();
      if (pongState.paddle1 != entt::null && registry.valid(pongState.paddle1)) {
        registry.destroy(pongState.paddle1);
      }
      if (pongState.paddle2 != entt::null && registry.valid(pongState.paddle2)) {
        registry.destroy(pongState.paddle2);
      }
      if (pongState.ball != entt::null && registry.valid(pongState.ball)) {
        registry.destroy(pongState.ball);
      }

      // Reset state
      pongState.active = false;
      pongState.paddle1 = entt::null;
      pongState.paddle2 = entt::null;
      pongState.ball = entt::null;
      pongState.score1 = 0;
      pongState.score2 = 0;
      pongState.player1ClientId = 0;
      pongState.player2ClientId = 0;

      std::cout << "[Pong] Game state reset, ready for new game" << std::endl;
    }
  }

  // Notify other clients in same mode
  Packet left_packet(MessageType::PLAYER_LEFT, sequence++);
  PlayerLeftMessage left;
  left.client_id = client_id;
  left_packet.setPayload(left);

  broadcastPacket(server, left_packet, client_mgr, game_mode);
}

/**
 * @brief Handle INPUT message
 */
void handleInput(const Packet &packet, const asio::ip::udp::endpoint &sender,
                 ClientManager &client_mgr, engine::World &world,
                 engine::WeaponSystem &weaponSystem, UdpServer &server,
                 uint32_t &sequence, const nlohmann::json &bulletConfig) {
  try {
    auto msg = packet.getPayload<InputMessage>();
    // Verify client exists
    auto client_id_opt = client_mgr.getClientIdByEndpoint(sender);
    if (!client_id_opt) {
      std::cerr << "[Protocol] INPUT from unknown client" << std::endl;
      return;
    }

    // Update heartbeat
    client_mgr.updateHeartbeat(*client_id_opt);

    auto client = client_mgr.getClient(*client_id_opt);
    if (!client) {
      return;
    }

    // Check if this is a Pong client
    if (client->game_mode == 1) {
      handlePongInput(*client_id_opt, msg.input_flags, world);
      return;
    }

    // R-Type mode - need valid entity
    if (!world.isValid(client->entity_id)) {
      return;
    }

    auto &registry = world.getRegistry();
    auto &vel = registry.get<engine::components::Velocity>(client->entity_id);
    auto *player =
        registry.try_get<engine::components::Player>(client->entity_id);

    // Get player speed from component (loaded from JSON)
    float playerSpeed = player ? player->speed : 200.0f; // Default fallback

    vel.vx = 0.0f;
    vel.vy = 0.0f;

    // Handle movement using speed from Player component
    if (msg.input_flags & 1)
      vel.vy = -playerSpeed; // UP
    if (msg.input_flags & 2)
      vel.vy = playerSpeed; // DOWN
    if (msg.input_flags & 4)
      vel.vx = -playerSpeed; // LEFT
    if (msg.input_flags & 8)
      vel.vx = playerSpeed; // RIGHT

    // Handle shooting (SHOOT flag = 16, CHARGED_SHOOT flag = 32)
    // Use edge detection: only shoot on transition from not-pressed to pressed
    static thread_local std::map<uint32_t, bool> lastShootState;
    bool isShooting = (msg.input_flags & 16) != 0;
    bool isChargedShooting = (msg.input_flags & 32) != 0;
    bool wasShooting =
        lastShootState.find(*client_id_opt) != lastShootState.end()
            ? lastShootState[*client_id_opt]
            : false;
    bool shootPressed = isShooting && !wasShooting;
    lastShootState[*client_id_opt] = isShooting;

    if (shootPressed) {
      // Check if player can shoot (cooldown)
      if (weaponSystem.canShoot(registry, client->entity_id)) {
        auto *pos =
            registry.try_get<engine::components::Position>(client->entity_id);
        if (!pos) {
          return;
        }

        // Lag compensation: Estimate client latency (RTT/2)
        // For now, use a fixed estimate of 50ms (can be improved with actual
        // RTT measurement) In a real implementation, you'd measure RTT from
        // heartbeat messages
        float estimatedLagMs = 50.0f; // Default: 50ms one-way latency

        // Get player position at the time they actually shot (accounting for
        // lag)
        engine::components::Position compensatedPos =
            getPlayerPositionAtTime(*client_id_opt, estimatedLagMs);

        // Use compensated position if available, otherwise use current position
        if (compensatedPos.x == 0.0f && compensatedPos.y == 0.0f) {
          compensatedPos = *pos; // Fallback to current position
        }

        // Create bullet using lag-compensated position
        auto bulletEntity = createBullet(world, client->entity_id,
                                         compensatedPos, bulletConfig);

        // Reset cooldown
        weaponSystem.resetCooldown(registry, client->entity_id);

        // Notify all clients about the new bullet
        auto *bulletPos =
            registry.try_get<engine::components::Position>(bulletEntity);
        if (bulletPos) {
          constexpr uint32_t BULLET_ID_OFFSET = 10000;
          Packet spawn_packet(MessageType::SPAWN_ENTITY, sequence++);
          SpawnEntityMessage spawn;
          // Use offset to avoid conflicts with client IDs
          spawn.entity_id =
              BULLET_ID_OFFSET +
              static_cast<uint32_t>(entt::to_integral(bulletEntity));
          // entity_type: 2 = normal bullet, 3 = charged bullet
          spawn.entity_type = isChargedShooting ? 3 : 2;
          spawn.pos_x = bulletPos->x;
          spawn.pos_y = bulletPos->y;
          spawn_packet.setPayload(spawn);

          broadcastPacket(server, spawn_packet, client_mgr, 0); // Bullets currently only for R-Type

          std::cout << "[Protocol] Player " << *client_id_opt << " shot a "
                    << (isChargedShooting ? "CHARGED" : "normal")
                    << " bullet (entity " << spawn.entity_id
                    << ", type=" << (int)spawn.entity_type << ")" << std::endl;
        }
      }
    }
  } catch (const std::exception &e) {
    std::cerr << "[Protocol] Error handling INPUT: " << e.what() << std::endl;
  }
}

/**
 * @brief Handle HEARTBEAT message
 */
void handleHeartbeat(const Packet &packet,
                     const asio::ip::udp::endpoint &sender, UdpServer &server,
                     ClientManager &client_mgr, uint32_t &sequence) {
  try {
    auto msg = packet.getPayload<HeartbeatMessage>();
    // Update heartbeat timestamp
    if (client_mgr.updateHeartbeat(msg.client_id)) {
      // Send HEARTBEAT_ACK
      Packet ack_packet(MessageType::HEARTBEAT_ACK, sequence++);
      HeartbeatMessage ack;
      ack.client_id = msg.client_id;
      ack.timestamp = PacketHeader::getCurrentTimestamp();
      ack_packet.setPayload(ack);

      sendPacket(server, ack_packet, sender);
    }
  } catch (const std::exception &e) {
    std::cerr << "[Protocol] Error handling HEARTBEAT: " << e.what()
              << std::endl;
  }
}

/**
 * @brief Handle READY message
 */
void handleReady(const Packet &packet, const asio::ip::udp::endpoint &sender,
                 UdpServer &server, ClientManager &client_mgr,
                 uint32_t &sequence, std::function<void(uint8_t)> onStartGame) {
  try {
    auto msg = packet.getPayload<ReadyMessage>();
    std::cout << "[Protocol] READY from client " << msg.client_id
              << " (ready: " << (int)msg.ready << ")" << std::endl;

    // Update ready state
    if (client_mgr.setReady(msg.client_id, msg.ready != 0)) {
      std::cout << "[Server] Client " << msg.client_id << " ready state set to "
                << (int)msg.ready << std::endl;
      // Broadcast ready status to clients in same mode
      auto client = client_mgr.getClient(msg.client_id);
      uint8_t game_mode = client ? client->game_mode : 0;

      Packet ready_broadcast(MessageType::READY, sequence++);
      ready_broadcast.setPayload(msg);
      broadcastPacket(server, ready_broadcast, client_mgr, game_mode);
      std::cout << "[Server] Broadcasted READY status to clients in mode " << (int)game_mode << std::endl;

      // Check if everyone in this mode is ready
      if (client_mgr.isEveryoneReady(game_mode)) {
        std::cout << "[Server] ALL PLAYERS READY in mode " << (int)game_mode << "! Broadcasting START_GAME..."
                  << std::endl;
        Packet start_packet(MessageType::START_GAME, sequence++);
        broadcastPacket(server, start_packet, client_mgr, game_mode);

        // Trigger game start logic (reset levels, etc.)
        if (onStartGame) {
          onStartGame(game_mode);
        }
      } else {
        // For Pong mode, check if we need 2 players
        if (game_mode == 1) {
          int pongPlayerCount = 0;
          auto clients = client_mgr.getAllClients();
          for (const auto& c : clients) {
            if (c.game_mode == 1) pongPlayerCount++;
          }
          if (pongPlayerCount < 2) {
            std::cout << "[Server] Pong requires 2 players! Currently " << pongPlayerCount << " player(s) in lobby." << std::endl;
          } else {
            std::cout << "[Server] Not everyone is ready yet in Pong mode" << std::endl;
          }
        } else {
          std::cout << "[Server] Not everyone is ready yet in mode " << (int)game_mode << std::endl;
        }
      }
    } else {
      std::cout << "[Server] Failed to set ready state for client "
                << msg.client_id << " (not found?)" << std::endl;
    }
  } catch (const std::exception &e) {
    std::cerr << "[Protocol] Error handling READY: " << e.what() << std::endl;
  }
}

/**
 * @brief Handle color selection from a client
 */
void handleColorSelect(const Packet &packet,
                       const asio::ip::udp::endpoint &sender, UdpServer &server,
                       ClientManager &client_mgr, uint32_t &sequence) {
  try {
    auto msg = packet.getPayload<ColorSelectMessage>();
    std::cout << "[Protocol] COLOR_SELECT from client " << msg.client_id
              << " (color: " << (int)msg.color_index << ")" << std::endl;

    // Validate color index
    if (msg.color_index > 4) {
      std::cerr << "[Server] Invalid color index " << (int)msg.color_index
                << " from client " << msg.client_id << std::endl;
      // Send rejection
      Packet reject_packet(MessageType::COLOR_UPDATE, sequence++);
      ColorUpdateMessage reject_msg;
      reject_msg.client_id = msg.client_id;
      reject_msg.color_index = msg.color_index;
      reject_msg.success = 0;
      reject_packet.setPayload(reject_msg);
      sendPacket(server, reject_packet, sender);
      return;
    }

    // Check if color is already taken
    if (client_mgr.setPlayerColor(msg.client_id, msg.color_index)) {
      std::cout << "[Server] Color " << (int)msg.color_index
                << " assigned to client " << msg.client_id << std::endl;

      // Broadcast color selection to all clients (including the sender)
      Packet color_broadcast(MessageType::COLOR_UPDATE, sequence++);
      ColorUpdateMessage broadcast_msg;
      broadcast_msg.client_id = msg.client_id;
      broadcast_msg.color_index = msg.color_index;
      broadcast_msg.success = 1;
      color_broadcast.setPayload(broadcast_msg);
      broadcastPacket(server, color_broadcast, client_mgr, 0); // Colors usually for R-Type lobby

      std::cout << "[Server] Broadcasted color selection to all clients"
                << std::endl;
    } else {
      std::cout << "[Server] Color " << (int)msg.color_index
                << " already taken, rejected for client " << msg.client_id
                << std::endl;

      // Send rejection to the requesting client only
      Packet reject_packet(MessageType::COLOR_UPDATE, sequence++);
      ColorUpdateMessage reject_msg;
      reject_msg.client_id = msg.client_id;
      reject_msg.color_index = msg.color_index;
      reject_msg.success = 0;
      reject_packet.setPayload(reject_msg);
      sendPacket(server, reject_packet, sender);
    }
  } catch (const std::exception &e) {
    std::cerr << "[Protocol] Error handling COLOR_SELECT: " << e.what()
              << std::endl;
  }
}

/**
 * @brief Handle CREATE_LOBBY message
 */
void handleCreateLobby(const Packet &packet,
                       const asio::ip::udp::endpoint &sender, UdpServer &server,
                       rtype::LobbyManager &lobby_mgr, ClientManager &client_mgr,
                       uint32_t &sequence) {
  try {
    auto msg = packet.getPayload<CreateLobbyMessage>();
    std::cout << "[Protocol] CREATE_LOBBY from " << sender
              << " (player: " << msg.player_name
              << ", public: " << (int)msg.is_public << ")" << std::endl;

    // First, add the client (host) to ClientManager
    uint32_t client_id = client_mgr.addClient(sender, msg.player_name, 0);

    // Create the lobby
    auto lobby =
        lobby_mgr.createLobby(msg.lobby_name, msg.is_public != 0, client_id);

    if (lobby.has_value()) {
      // Send LOBBY_CREATED response
      Packet response(MessageType::LOBBY_CREATED, sequence++);
      LobbyCreatedMessage response_msg;
      response_msg.lobby_id = lobby->id;
      std::strncpy(response_msg.lobby_code, lobby->code.c_str(),
                   sizeof(response_msg.lobby_code) - 1);
      response_msg.lobby_code[sizeof(response_msg.lobby_code) - 1] = '\0';
      response_msg.success = 1;
      std::snprintf(response_msg.message, sizeof(response_msg.message),
                    "Lobby created successfully");
      response.setPayload(response_msg);
      sendPacket(server, response, sender);

      std::cout << "[Protocol] Lobby " << lobby->id << " created successfully"
                << std::endl;
    } else {
      // Send error response
      Packet error_response(MessageType::LOBBY_ERROR, sequence++);
      LobbyErrorMessage error_msg;
      error_msg.error_code = 1; // Generic error
      std::snprintf(error_msg.message, sizeof(error_msg.message),
                    "Failed to create lobby");
      error_response.setPayload(error_msg);
      sendPacket(server, error_response, sender);

      // Remove client if lobby creation failed
      client_mgr.removeClient(client_id);
    }
  } catch (const std::exception &e) {
    std::cerr << "[Protocol] Error handling CREATE_LOBBY: " << e.what()
              << std::endl;
  }
}

/**
 * @brief Handle JOIN_LOBBY message
 */
void handleJoinLobby(const Packet &packet,
                     const asio::ip::udp::endpoint &sender, UdpServer &server,
                     rtype::LobbyManager &lobby_mgr, ClientManager &client_mgr,
                     uint32_t &sequence, engine::World &world,
                     const engine::GameConfigLoader &configLoader) {
  try {
    auto msg = packet.getPayload<JoinLobbyMessage>();
    std::cout << "[Protocol] JOIN_LOBBY from " << sender
              << " (player: " << msg.player_name << ")" << std::endl;

    std::optional<rtype::Lobby> lobby;

    // Try to join by ID or code
    if (msg.lobby_id > 0) {
      // Join by ID
      uint32_t client_id = client_mgr.addClient(sender, msg.player_name, 0);
      lobby = lobby_mgr.joinLobbyById(msg.lobby_id, client_id);

      if (!lobby.has_value()) {
        client_mgr.removeClient(client_id);
      }
    } else if (std::strlen(msg.lobby_code) > 0) {
      // Join by code
      uint32_t client_id = client_mgr.addClient(sender, msg.player_name, 0);
      lobby = lobby_mgr.joinLobbyByCode(msg.lobby_code, client_id);

      if (!lobby.has_value()) {
        client_mgr.removeClient(client_id);
      }
    } else {
      // Invalid request
      Packet error_response(MessageType::LOBBY_ERROR, sequence++);
      LobbyErrorMessage error_msg;
      error_msg.error_code = 3; // Invalid code/ID
      std::snprintf(error_msg.message, sizeof(error_msg.message),
                    "Invalid lobby ID or code");
      error_response.setPayload(error_msg);
      sendPacket(server, error_response, sender);
      return;
    }

    if (lobby.has_value()) {
      // Get client ID from lobby
      uint32_t client_id = 0;
      for (uint32_t cid : lobby->client_ids) {
        auto client_info = client_mgr.getClient(cid);
        if (client_info.has_value() && client_info->endpoint == sender) {
          client_id = cid;
          break;
        }
      }

      if (client_id > 0) {
        // Load player config and create entity
        PlayerConfig playerConfig = loadPlayerConfig(configLoader);
        auto entity = world.createEntity();
        world.getRegistry().emplace<engine::components::Position>(
            entity, 100.0f, 100.0f);
        world.getRegistry().emplace<engine::components::Velocity>(entity, 0.0f,
                                                                  0.0f);
        world.getRegistry().emplace<engine::components::Player>(
            entity, playerConfig.speed, playerConfig.health);
        world.getRegistry().emplace<engine::components::Collision>(
            entity, 50.0f, 50.0f, 1);
        client_mgr.setEntityId(client_id, entity);

        // Send LOBBY_JOINED response
        Packet response(MessageType::LOBBY_JOINED, sequence++);
        LobbyJoinedMessage response_msg;
        response_msg.lobby_id = lobby->id;
        response_msg.client_id = client_id;
        response_msg.success = 1;
        std::snprintf(response_msg.message, sizeof(response_msg.message),
                      "Joined lobby successfully");
        response.setPayload(response_msg);
        sendPacket(server, response, sender);

        // Notify other clients in the lobby
        Packet joined_packet(MessageType::PLAYER_JOINED, sequence++);
        PlayerJoinedMessage joined;
        joined.client_id = client_id;
        std::strncpy(joined.player_name, msg.player_name,
                     sizeof(joined.player_name) - 1);
        joined.player_name[sizeof(joined.player_name) - 1] = '\0';
        joined_packet.setPayload(joined);

        // Broadcast to all clients in the lobby
        for (uint32_t cid : lobby->client_ids) {
          if (cid != client_id) {
            auto client_info = client_mgr.getClient(cid);
            if (client_info.has_value()) {
              sendPacket(server, joined_packet, client_info->endpoint);
            }
          }
        }

        std::cout << "[Protocol] Client " << client_id << " joined lobby "
                  << lobby->id << std::endl;
      }
    } else {
      // Send error response
      Packet error_response(MessageType::LOBBY_ERROR, sequence++);
      LobbyErrorMessage error_msg;
      error_msg.error_code = 1; // Not found or full
      std::snprintf(error_msg.message, sizeof(error_msg.message),
                    "Lobby not found or full");
      error_response.setPayload(error_msg);
      sendPacket(server, error_response, sender);
    }
  } catch (const std::exception &e) {
    std::cerr << "[Protocol] Error handling JOIN_LOBBY: " << e.what()
              << std::endl;
  }
}

/**
 * @brief Handle LIST_LOBBIES message
 */
void handleListLobbies(const Packet &packet,
                       const asio::ip::udp::endpoint &sender, UdpServer &server,
                       rtype::LobbyManager &lobby_mgr, uint32_t &sequence) {
  try {
    std::cout << "[Protocol] LIST_LOBBIES from " << sender << std::endl;

    auto public_lobbies = lobby_mgr.getPublicLobbies();

    // Send LOBBY_LIST response
    Packet response(MessageType::LOBBY_LIST, sequence++);
    LobbyListMessage response_msg;
    response_msg.lobby_count =
        static_cast<uint8_t>(std::min(public_lobbies.size(), size_t(10)));

    for (size_t i = 0;
         i < response_msg.lobby_count && i < public_lobbies.size(); ++i) {
      const auto &lobby = public_lobbies[i];
      response_msg.lobbies[i].lobby_id = lobby.id;
      std::strncpy(response_msg.lobbies[i].lobby_name, lobby.name.c_str(),
                   sizeof(response_msg.lobbies[i].lobby_name) - 1);
      response_msg.lobbies[i]
          .lobby_name[sizeof(response_msg.lobbies[i].lobby_name) - 1] = '\0';
      response_msg.lobbies[i].player_count =
          static_cast<uint8_t>(lobby.getPlayerCount());
      response_msg.lobbies[i].max_players = lobby.max_players;
      response_msg.lobbies[i].is_public = lobby.is_public ? 1 : 0;
    }

    response.setPayload(response_msg);
    sendPacket(server, response, sender);

    std::cout << "[Protocol] Sent " << (int)response_msg.lobby_count
              << " public lobbies to " << sender << std::endl;
  } catch (const std::exception &e) {
    std::cerr << "[Protocol] Error handling LIST_LOBBIES: " << e.what()
              << std::endl;
  }
}

