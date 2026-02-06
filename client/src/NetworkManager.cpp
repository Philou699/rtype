/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** NetworkManager implementation
*/

#include "client/NetworkManager.hpp"
#include "../../server/src/Protocol.hpp" // Sharing protocol with server
#include <chrono>
#include <iostream>

#ifdef _WIN32
#include <mstcpip.h>
#include <winsock2.h>
#endif

namespace client {

using namespace rtype::protocol;

NetworkManager::NetworkManager()
    : _socket(_ioContext), _connected(false), _running(false), _clientId(0),
      _sequence(0), _heartbeatTimer(_ioContext) {
  _recvBuffer.resize(1024);
}

NetworkManager::~NetworkManager() { disconnect(); }

void NetworkManager::connect(const std::string &host, unsigned short port, const std::string &playerName, uint8_t gameMode) {
  try {
    // Reset io_context if it was stopped (from previous disconnect)
    if (_ioContext.stopped()) {
      _ioContext.restart();
      std::cout << "[Network] IO context restarted for reconnection"
                << std::endl;
    }

    asio::ip::udp::resolver resolver(_ioContext);
    _serverEndpoint =
        *resolver.resolve(asio::ip::udp::v4(), host, std::to_string(port))
             .begin();

    _socket.open(asio::ip::udp::v4());

#ifdef _WIN32
    try {
      BOOL newBehavior = FALSE;
      DWORD bytesReturned = 0;
      WSAIoctl(_socket.native_handle(), SIO_UDP_CONNRESET, &newBehavior,
               sizeof(newBehavior), NULL, 0, &bytesReturned, NULL, NULL);
    } catch (const std::exception &e) {
      std::cerr << "[Network] Warning: Failed to apply Windows UDP fix: "
                << e.what() << std::endl;
    }
#endif

    _running = true;

    // Start IO thread
    _ioThread = std::thread([this]() {
      asio::executor_work_guard<asio::io_context::executor_type> workGuard(
          _ioContext.get_executor());
      _ioContext.run();
    });

    startReceive();

    // Send CONNECT packet
    Packet packet(MessageType::CONNECT, _sequence++);
    ConnectMessage msg;
    // Copy player name, ensuring null termination and respecting buffer size
    std::strncpy(msg.player_name, playerName.c_str(), sizeof(msg.player_name) - 1);
    msg.player_name[sizeof(msg.player_name) - 1] = '\0'; // Ensure null termination
    msg.game_mode = gameMode; // Set game mode
    packet.setPayload(msg);

    sendPacket(packet.serialize());

    std::cout << "[Network] Connecting to " << host << ":" << port << "..."
              << std::endl;
    std::cout << "[Network] Resolved endpoint: "
              << _serverEndpoint.address().to_string() << ":"
              << _serverEndpoint.port() << std::endl;

  } catch (const std::exception &e) {
    std::cerr << "[Network] Connection error: " << e.what() << std::endl;
    std::cerr << "[Network] Failed to connect to " << host << ":" << port
              << std::endl;
    std::cerr << "[Network] Please check:" << std::endl;
    std::cerr << "  - Server is running" << std::endl;
    std::cerr << "  - IP address is correct" << std::endl;
    std::cerr << "  - Firewall allows UDP port " << port << std::endl;
    std::cerr << "  - Both PCs are on the same network" << std::endl;
  }
}

void NetworkManager::disconnect() {
  std::cout << "[Network] disconnect() called, was connected: "
            << (_connected ? "true" : "false") << std::endl;

  if (_connected) {
    Packet packet(MessageType::DISCONNECT, _sequence++);
    sendPacket(packet.serialize());
  }

  _running = false;
  _connected = false;

  if (_socket.is_open()) {
    _socket.close();
  }

  _ioContext.stop();
  if (_ioThread.joinable()) {
    _ioThread.join();
  }

  // Clear all session data for clean reconnection
  {
    std::lock_guard<std::mutex> lock(_playersMutex);
    _players.clear();
    _playerReady.clear();
    _playerColors.clear();
  }
  {
    std::lock_guard<std::mutex> lock(_pendingSpawnsMutex);
    _pendingSpawns.clear();
  }
  {
    std::lock_guard<std::mutex> lock(_queueMutex);
    while (!_packetQueue.empty()) {
      _packetQueue.pop();
    }
  }

  _clientId = 0;
  _sequence = 0;

  std::cout << "[Network] Session data cleared for clean reconnection"
            << std::endl;
}

void NetworkManager::sendInput(uint8_t inputFlags) {
  if (!_connected)
    return;

  Packet packet(MessageType::INPUT, _sequence++);
  InputMessage msg;
  msg.client_id = _clientId;
  msg.input_flags = inputFlags;
  packet.setPayload(msg);

  sendPacket(packet.serialize());
}

void NetworkManager::sendReady(bool ready) {
  if (!_connected) {
    std::cout << "[Network] sendReady failed: not connected" << std::endl;
    return;
  }

  std::cout << "[Network] Sending READY: clientId=" << _clientId
            << ", ready=" << (ready ? "true" : "false") << std::endl;

  Packet packet(MessageType::READY, _sequence++);
  ReadyMessage msg;
  msg.client_id = _clientId;
  msg.ready = ready ? 1 : 0;
  packet.setPayload(msg);

  sendPacket(packet.serialize());

  // Also update local state immediately for responsiveness
  {
    std::lock_guard<std::mutex> lock(_playersMutex);
    _playerReady[_clientId] = ready;
  }
}

void NetworkManager::sendColorSelection(uint8_t colorIndex) {
  if (!_connected)
    return;

  Packet packet(MessageType::COLOR_SELECT, _sequence++);
  ColorSelectMessage msg;
  msg.client_id = _clientId;
  msg.color_index = colorIndex;
  packet.setPayload(msg);

  sendPacket(packet.serialize());

  std::cout << "[NetworkManager] Sent color selection: " << (int)colorIndex
            << std::endl;
}

bool NetworkManager::isConnected() const {
  bool connected = _connected;
  // Debug: only log occasionally to avoid spam
  static int checkCount = 0;
  if (++checkCount % 100 == 0) {
    std::cout << "[Network] isConnected check: "
              << (connected ? "true" : "false") << std::endl;
  }
  return connected;
}

std::map<uint32_t, std::string> NetworkManager::getPlayerList() const {
  std::lock_guard<std::mutex> lock(_playersMutex);
  return _players;
}

std::map<uint32_t, bool> NetworkManager::getPlayerReadyList() const {
  std::lock_guard<std::mutex> lock(_playersMutex);
  return _playerReady;
}

std::map<uint32_t, uint8_t> NetworkManager::getPlayerColors() const {
  std::lock_guard<std::mutex> lock(_playersMutex);
  return _playerColors;
}

void NetworkManager::processPackets() {
  std::lock_guard<std::mutex> lock(_queueMutex);
  while (!_packetQueue.empty()) {
    handlePacket(_packetQueue.front());
    _packetQueue.pop();
  }
}

void NetworkManager::startReceive() {
  _socket.async_receive_from(
      asio::buffer(_recvBuffer), _serverEndpoint,
      [this](const std::error_code &error, std::size_t bytes_transferred) {
        handleReceive(error, bytes_transferred);
      });
}

void NetworkManager::handlePacket(const std::vector<uint8_t> &packetData) {
  // Basic protocol handling
  try {
    Packet packet = Packet::deserialize(packetData);
    if (packet.getType() == MessageType::CONNECT_ACK) {
      auto msg = packet.getPayload<ConnectAckMessage>();
      _clientId = msg.client_id;
      _connected = true;
      std::cout << "[Network] Connected! Client ID: " << _clientId << std::endl;

      // Add self to player list
      {
        std::lock_guard<std::mutex> lock(_playersMutex);
        _players[_clientId] = "Me";
      }

      // Start heartbeat
      startHeartbeat();
    } else if (packet.getType() == MessageType::PLAYER_JOINED) {
      auto msg = packet.getPayload<PlayerJoinedMessage>();
      std::lock_guard<std::mutex> lock(_playersMutex);
      _players[msg.client_id] = msg.player_name;
      std::cout << "[Network] Player joined: " << msg.player_name << " ("
                << msg.client_id << ")" << std::endl;
    } else if (packet.getType() == MessageType::PLAYER_LEFT) {
      auto msg = packet.getPayload<PlayerLeftMessage>();
      uint32_t leftClientId = msg.client_id;
      {
        std::lock_guard<std::mutex> lock(_playersMutex);
        _players.erase(leftClientId);
      }
      std::cout << "[Network] Player left: " << leftClientId << std::endl;
      
      // Notify listeners that a player has left
      if (onPlayerLeft) {
        onPlayerLeft(leftClientId);
      }
    } else if (packet.getType() == MessageType::UPDATE_ENTITY) {
      auto msg = packet.getPayload<UpdateEntityMessage>();
      std::cout << "[Network] Received UPDATE_ENTITY: id=" << msg.entity_id 
                << " pos=(" << msg.pos_x << "," << msg.pos_y << ")" << std::endl;
      // Store entity update for GameplayState to process
      if (onEntityUpdate) {
        onEntityUpdate(msg.entity_id, msg.pos_x, msg.pos_y, msg.vel_x,
                       msg.vel_y, msg.state);
      }
    } else if (packet.getType() == MessageType::SPAWN_ENTITY) {
      auto msg = packet.getPayload<SpawnEntityMessage>();
      std::string enemyId = msg.enemy_id;
      // Notify about new entity spawn
      if (onEntitySpawn) {
        onEntitySpawn(msg.entity_id, msg.entity_type, msg.pos_x, msg.pos_y,
                      enemyId);
      } else {
        // Store pending spawn if callback is not set yet
        std::lock_guard<std::mutex> lock(_pendingSpawnsMutex);
        _pendingSpawns.push_back(
            {msg.entity_id, msg.entity_type, msg.pos_x, msg.pos_y, enemyId});
      }
    } else if (packet.getType() == MessageType::DESTROY_ENTITY) {
      auto msg = packet.getPayload<DestroyEntityMessage>();
      // Notify about entity destruction
      if (onEntityDestroy) {
        onEntityDestroy(msg.entity_id);
      }
    } else if (packet.getType() == MessageType::START_GAME) {
      std::cout << "[Network] Game started by server!" << std::endl;
      if (onStartGame) {
        onStartGame();
      }
    } else if (packet.getType() == MessageType::READY) {
      auto msg = packet.getPayload<ReadyMessage>();
      {
        std::lock_guard<std::mutex> lock(_playersMutex);
        _playerReady[msg.client_id] = (msg.ready != 0);
      }
      std::cout << "[Network] Player " << msg.client_id << " is now "
                << (msg.ready ? "READY" : "NOT READY") << std::endl;

      // Notify callback about ready state change
      if (onReadyUpdate) {
        onReadyUpdate(msg.client_id, msg.ready != 0);
      }
    } else if (packet.getType() == MessageType::COLOR_UPDATE) {
      auto msg = packet.getPayload<ColorUpdateMessage>();
      std::cout << "[Network] Color update for player " << msg.client_id
                << ": color " << (int)msg.color_index
                << (msg.success ? " (accepted)" : " (rejected)") << std::endl;

      // Store color in NetworkManager
      if (msg.success) {
        std::lock_guard<std::mutex> lock(_playersMutex);
        _playerColors[msg.client_id] = msg.color_index;
      }

      // Also call the callback
      if (onColorUpdate) {
        onColorUpdate(msg.client_id, msg.color_index, msg.success != 0);
      }
    } else if (packet.getType() == MessageType::HEARTBEAT_ACK) {
      // Calculate latency based on time difference (RTT: Round Trip Time)
      auto now = std::chrono::high_resolution_clock::now();
      auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
          now - _lastHeartbeatSent);
      // Convert to milliseconds with better precision
      int latency = static_cast<int>((elapsed.count() + 500) /
                                     1000); // Round to nearest ms
      _latencyMs = latency;

      // Debug: log latency every 5 seconds (only if > 0 to avoid spam)
      static int ackCount = 0;
      if (++ackCount % 5 == 0) {
        std::cout << "[Network] Latence mesurée: " << latency
                  << " ms (RTT - inclut traitement serveur)" << std::endl;
      }
    } else if (packet.getType() == MessageType::HEALTH_UPDATE) {
      auto msg = packet.getPayload<HealthUpdateMessage>();
      if (onHealthUpdate) {
        onHealthUpdate(msg.client_id, msg.current_health, msg.max_health);
      }
    } else if (packet.getType() == MessageType::PONG_GAME_END) {
      auto msg = packet.getPayload<PongGameEndMessage>();
      std::cout << "[Network] Pong game ended! Winner: " << msg.winner_client_id 
                << " Score: " << (int)msg.your_score << " - " << (int)msg.opponent_score << std::endl;
      if (onPongGameEnd) {
        onPongGameEnd(msg.winner_client_id, msg.your_score, msg.opponent_score);
      }
    } else if (packet.getType() == MessageType::PONG_SCORE_UPDATE) {
      auto msg = packet.getPayload<PongScoreUpdateMessage>();
      std::cout << "[Network] Pong score update: " << (int)msg.score1 << " - " << (int)msg.score2 << std::endl;
      if (onPongScoreUpdate) {
        onPongScoreUpdate(msg.score1, msg.score2);
      }
    } else if (packet.getType() == MessageType::LEVEL_TRANSITION) {
      auto msg = packet.getPayload<LevelTransitionMessage>();
      std::string levelName = msg.level_name;
      std::cout << "[Network] Level transition: Next level = "
                << msg.next_level_number << " (" << levelName << ")"
                << std::endl;
      if (onLevelTransition) {
        onLevelTransition(msg.next_level_number, levelName,
                          msg.transition_duration);
      }
    } else if (packet.getType() == MessageType::LOBBY_CREATED) {
      auto msg = packet.getPayload<LobbyCreatedMessage>();
      std::string code = msg.lobby_code;
      std::string message = msg.message;
      std::cout << "[Network] Lobby created: ID=" << msg.lobby_id
                << ", code=" << code << ", success=" << (int)msg.success
                << std::endl;
      if (onLobbyCreated) {
        onLobbyCreated(msg.lobby_id, code, msg.success != 0, message);
      }
    } else if (packet.getType() == MessageType::LOBBY_JOINED) {
      auto msg = packet.getPayload<LobbyJoinedMessage>();
      std::string message = msg.message;
      std::cout << "[Network] Lobby joined: ID=" << msg.lobby_id
                << ", client_id=" << msg.client_id
                << ", success=" << (int)msg.success << std::endl;
      if (msg.success) {
        _clientId = msg.client_id;
        _connected = true;
        startHeartbeat();
      }
      if (onLobbyJoined) {
        onLobbyJoined(msg.lobby_id, msg.client_id, msg.success != 0, message);
      }
    } else if (packet.getType() == MessageType::LOBBY_LIST) {
      auto msg = packet.getPayload<LobbyListMessage>();
      std::vector<LobbyInfo> lobbies;
      for (uint8_t i = 0; i < msg.lobby_count; ++i) {
        LobbyInfo info;
        info.lobbyId = msg.lobbies[i].lobby_id;
        info.lobbyName = msg.lobbies[i].lobby_name;
        info.playerCount = msg.lobbies[i].player_count;
        info.maxPlayers = msg.lobbies[i].max_players;
        info.isPublic = msg.lobbies[i].is_public != 0;
        lobbies.push_back(info);
      }
      std::cout << "[Network] Received lobby list: " << (int)msg.lobby_count
                << " lobbies" << std::endl;
      if (onLobbyList) {
        onLobbyList(lobbies);
      }
    } else if (packet.getType() == MessageType::LOBBY_ERROR) {
      auto msg = packet.getPayload<LobbyErrorMessage>();
      std::string message = msg.message;
      std::cout << "[Network] Lobby error: code=" << (int)msg.error_code
                << ", message=" << message << std::endl;
      if (onLobbyError) {
        onLobbyError(msg.error_code, message);
      }
    } else if (packet.getType() == MessageType::SCORE_UPDATE) {
      auto msg = packet.getPayload<ScoreUpdateMessage>();
      if (onScoreUpdate) {
        onScoreUpdate(msg.score);
      }
    }
  } catch (...) {
    // Ignore malformed packets for now
  }
}

void NetworkManager::handleReceive(const std::error_code &error,
                                   std::size_t bytes_transferred) {
  if (!error) {
    std::vector<uint8_t> packetData(_recvBuffer.begin(),
                                    _recvBuffer.begin() + bytes_transferred);

    {
      std::lock_guard<std::mutex> lock(_queueMutex);
      _packetQueue.push(std::move(packetData));
    }

    startReceive();
  } else if (_running) {

    // Ignore commonly harmless errors or log them
    if (error != asio::error::operation_aborted) {
      std::cerr << "[Network] Receive error: " << error.message() << std::endl;
      // CRITICAL: Restart receive loop even on error!
      startReceive();
    }
  }
}

void NetworkManager::sendPacket(const std::vector<uint8_t> &packet) {
  auto packetData = std::make_shared<std::vector<uint8_t>>(packet);
  _socket.async_send_to(asio::buffer(*packetData), _serverEndpoint,
                        [packetData](const std::error_code & /*error*/,
                                     std::size_t /*bytes_transferred*/) {
                          // packetData is kept alive by the lambda capture
                        });
}

void NetworkManager::startHeartbeat() {
  if (!_connected)
    return;

  _heartbeatTimer.expires_after(std::chrono::seconds(1));
  _heartbeatTimer.async_wait([this](const std::error_code &error) {
    if (!error && _connected) {
      // Record time before sending heartbeat
      _lastHeartbeatSent = std::chrono::high_resolution_clock::now();

      Packet packet(MessageType::HEARTBEAT, _sequence++);
      HeartbeatMessage msg;
      msg.client_id = _clientId;
      msg.timestamp = PacketHeader::getCurrentTimestamp();
      packet.setPayload(msg);

      sendPacket(packet.serialize());

      startHeartbeat();
    }
  });
}

void NetworkManager::processPendingSpawns() {
  std::lock_guard<std::mutex> lock(_pendingSpawnsMutex);
  if (!_pendingSpawns.empty() && onEntitySpawn) {
    std::cout << "[NetworkManager] Processing " << _pendingSpawns.size()
              << " pending spawn(s)" << std::endl;
    for (const auto &spawn : _pendingSpawns) {
      std::cout << "[NetworkManager] Processing pending spawn: entityId="
                << spawn.entityId
                << ", type=" << static_cast<int>(spawn.entityType) << ", pos=("
                << spawn.x << ", " << spawn.y << ")"
                << ", enemyId=" << spawn.enemyId << std::endl;
      onEntitySpawn(spawn.entityId, spawn.entityType, spawn.x, spawn.y,
                    spawn.enemyId);
    }
    _pendingSpawns.clear();
  }
}

void NetworkManager::clearPendingSpawns() {
  std::lock_guard<std::mutex> lock(_pendingSpawnsMutex);
  if (!_pendingSpawns.empty()) {
    std::cout << "[NetworkManager] Clearing " << _pendingSpawns.size()
              << " pending spawn(s)" << std::endl;
    _pendingSpawns.clear();
  }
}

int NetworkManager::getLatency() const { return _latencyMs.load(); }

void NetworkManager::createLobby(const std::string &playerName,
                                 const std::string &lobbyName, bool isPublic) {
  if (!_connected) {
    std::cerr << "[Network] Cannot create lobby: not connected" << std::endl;
    return;
  }

  Packet packet(MessageType::CREATE_LOBBY, _sequence++);
  CreateLobbyMessage msg;
  std::strncpy(msg.player_name, playerName.c_str(),
               sizeof(msg.player_name) - 1);
  msg.player_name[sizeof(msg.player_name) - 1] = '\0';
  std::strncpy(msg.lobby_name, lobbyName.c_str(), sizeof(msg.lobby_name) - 1);
  msg.lobby_name[sizeof(msg.lobby_name) - 1] = '\0';
  msg.is_public = isPublic ? 1 : 0;
  packet.setPayload(msg);

  sendPacket(packet.serialize());
  std::cout << "[Network] Creating lobby: " << lobbyName
            << " (public: " << isPublic << ")" << std::endl;
}

void NetworkManager::joinLobbyById(const std::string &playerName,
                                   uint32_t lobbyId) {
  if (!_connected) {
    std::cerr << "[Network] Cannot join lobby: not connected" << std::endl;
    return;
  }

  Packet packet(MessageType::JOIN_LOBBY, _sequence++);
  JoinLobbyMessage msg;
  std::strncpy(msg.player_name, playerName.c_str(),
               sizeof(msg.player_name) - 1);
  msg.player_name[sizeof(msg.player_name) - 1] = '\0';
  msg.lobby_id = lobbyId;
  msg.lobby_code[0] = '\0';
  packet.setPayload(msg);

  sendPacket(packet.serialize());
  std::cout << "[Network] Joining lobby by ID: " << lobbyId << std::endl;
}

void NetworkManager::joinLobbyByCode(const std::string &playerName,
                                     const std::string &lobbyCode) {
  if (!_connected) {
    std::cerr << "[Network] Cannot join lobby: not connected" << std::endl;
    return;
  }

  Packet packet(MessageType::JOIN_LOBBY, _sequence++);
  JoinLobbyMessage msg;
  std::strncpy(msg.player_name, playerName.c_str(),
               sizeof(msg.player_name) - 1);
  msg.player_name[sizeof(msg.player_name) - 1] = '\0';
  msg.lobby_id = 0;
  std::strncpy(msg.lobby_code, lobbyCode.c_str(), sizeof(msg.lobby_code) - 1);
  msg.lobby_code[sizeof(msg.lobby_code) - 1] = '\0';
  packet.setPayload(msg);

  sendPacket(packet.serialize());
  std::cout << "[Network] Joining lobby by code: " << lobbyCode << std::endl;
}

void NetworkManager::listLobbies() {
  if (!_connected) {
    std::cerr << "[Network] Cannot list lobbies: not connected" << std::endl;
    return;
  }

  Packet packet(MessageType::LIST_LOBBIES, _sequence++);
  ListLobbiesMessage msg;
  packet.setPayload(msg);

  sendPacket(packet.serialize());
  std::cout << "[Network] Requesting lobby list" << std::endl;
}

} // namespace client
