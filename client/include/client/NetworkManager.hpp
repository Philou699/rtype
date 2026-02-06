/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** NetworkManager header
*/

#pragma once

#include <asio.hpp>
#include <atomic>
#include <functional>
#include <map>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

namespace client {

// Forward declaration for lobby info
struct LobbyInfo {
  uint32_t lobbyId;
  std::string lobbyName;
  uint8_t playerCount;
  uint8_t maxPlayers;
  bool isPublic;
};

class NetworkManager {
public:
  NetworkManager();
  ~NetworkManager();

  /**
   * @brief Connect to the server
   * @param host Server hostname or IP
   * @param port Server port
   * @param playerName Player name (default: "Player")
   * @param gameMode Game mode (0=R-Type, 1=Pong, default: 0)
   */
  void connect(const std::string &host, unsigned short port, const std::string &playerName = "Player", uint8_t gameMode = 0);

  /**
   * @brief Disconnect from the server
   */
  void disconnect();

  /**
   * @brief Send input flags to the server
   * @param inputFlags Bitmask of input flags
   */
  void sendInput(uint8_t inputFlags);

  /**
   * @brief Check if connected
   * @return true if connected
   */
  bool isConnected() const;

  /**
   * @brief Get list of connected players
   * @return Map of client ID to player name
   */
  std::map<uint32_t, std::string> getPlayerList() const;

  /**
   * @brief Get ready status of players
   * @return Map of client ID to ready status
   */
  std::map<uint32_t, bool> getPlayerReadyList() const;

  /**
   * @brief Get player colors
   * @return Map of client ID to color index
   */
  std::map<uint32_t, uint8_t> getPlayerColors() const;

  /**
   * @brief Get the client ID assigned by the server
   * @return The client ID
   */
  uint32_t getClientId() const { return _clientId; }

  /**
   * @brief Process received packets
   */
  void processPackets();

  /**
   * @brief Process pending spawn messages (called when callback is set)
   */
  void processPendingSpawns();

  /**
   * @brief Clear all pending spawn messages (useful when resetting game state)
   */
  void clearPendingSpawns();

  /**
   * @brief Callback for entity updates from server
   */
  std::function<void(uint32_t entityId, float x, float y, float vx, float vy,
                     uint8_t state)>
      onEntityUpdate;

  /**
   * @brief Callback for entity spawn from server
   */
  std::function<void(uint32_t entityId, uint8_t entityType, float x, float y,
                     const std::string &enemyId)>
      onEntitySpawn;

  /**
   * @brief Callback for entity destruction from server
   */
  std::function<void(uint32_t entityId)> onEntityDestroy;

  /**
   * @brief Callback when the game is started by the server
   */
  std::function<void()> onStartGame;

  /**
   * @brief Send ready state to the server
   * @param ready Ready state
   */
  void sendReady(bool ready);

  /**
   * @brief Send color selection to the server
   * @param colorIndex Color index (0-4)
   */
  void sendColorSelection(uint8_t colorIndex);

  /**
   * @brief Callback for color update from server
   * @param clientId Client ID
   * @param colorIndex Color index
   * @param success Whether the color was accepted
   */
  std::function<void(uint32_t clientId, uint8_t colorIndex, bool success)>
      onColorUpdate;

  std::function<void(uint32_t clientId, int currentHealth, int maxHealth)>
      onHealthUpdate;

  /**
   * @brief Callback for level transition from server
   * @param nextLevelNumber Next level number (or -1 if game complete)
   * @param levelName Name of the next level
   * @param transitionDuration Duration of transition in seconds
   */
  std::function<void(int nextLevelNumber, const std::string &levelName,
                     float transitionDuration)>
      onLevelTransition;

  /**
   * @brief Callback for ready state update from server
   * @param clientId Client ID
   * @param ready Whether the client is ready
   */
  std::function<void(uint32_t clientId, bool ready)> onReadyUpdate;

  /**
   * @brief Callback when a player leaves the game
   * @param clientId Client ID of the player who left
   */
  std::function<void(uint32_t clientId)> onPlayerLeft;

  /**
   * @brief Callback when Pong game ends
   * @param winnerId Client ID of the winner
   * @param yourScore Your final score
   * @param opponentScore Opponent's final score
   */
  std::function<void(uint32_t winnerId, uint8_t yourScore, uint8_t opponentScore)> onPongGameEnd;

  /**
   * @brief Callback when Pong score updates
   * @param score1 Player 1 (left) score
   * @param score2 Player 2 (right) score
   */
  std::function<void(uint8_t score1, uint8_t score2)> onPongScoreUpdate;

  /**
   * @brief Callback for score update from server
   * @param score New score
   */
  std::function<void(uint32_t score)> onScoreUpdate;

  /**
   * @brief Get the current latency in milliseconds
   * @return Latency in milliseconds, or -1 if not available
   */
  int getLatency() const;

  /**
   * @brief Create a new lobby
   * @param playerName Player name
   * @param lobbyName Lobby name
   * @param isPublic Whether the lobby is public (true) or private (false)
   */
  void createLobby(const std::string &playerName, const std::string &lobbyName,
                   bool isPublic);

  /**
   * @brief Join a lobby by ID
   * @param playerName Player name
   * @param lobbyId Lobby ID
   */
  void joinLobbyById(const std::string &playerName, uint32_t lobbyId);

  /**
   * @brief Join a lobby by code
   * @param playerName Player name
   * @param lobbyCode 5-digit lobby code
   */
  void joinLobbyByCode(const std::string &playerName,
                       const std::string &lobbyCode);

  /**
   * @brief Request list of public lobbies
   */
  void listLobbies();

  /**
   * @brief Callback when lobby is created
   * @param lobbyId Lobby ID
   * @param lobbyCode Lobby code (empty if public)
   * @param success Whether creation was successful
   * @param message Optional message
   */
  std::function<void(uint32_t lobbyId, const std::string &lobbyCode,
                     bool success, const std::string &message)>
      onLobbyCreated;

  /**
   * @brief Callback when lobby is joined
   * @param lobbyId Lobby ID
   * @param clientId Assigned client ID
   * @param success Whether join was successful
   * @param message Optional message
   */
  std::function<void(uint32_t lobbyId, uint32_t clientId, bool success,
                     const std::string &message)>
      onLobbyJoined;

  /**
   * @brief Callback when lobby list is received
   * @param lobbies Vector of lobby info
   */
  std::function<void(const std::vector<LobbyInfo> &lobbies)> onLobbyList;

  /**
   * @brief Callback when lobby error occurs
   * @param errorCode Error code
   * @param message Error message
   */
  std::function<void(uint8_t errorCode, const std::string &message)>
      onLobbyError;

private:
  void startReceive();
  void handlePacket(const std::vector<uint8_t> &packetData);
  void handleReceive(const std::error_code &error,
                     std::size_t bytes_transferred);
  void sendPacket(const std::vector<uint8_t> &packet);
  void startHeartbeat();

  asio::io_context _ioContext;
  asio::ip::udp::socket _socket;
  asio::ip::udp::endpoint _serverEndpoint;
  std::thread _ioThread;
  std::atomic<bool> _connected;
  std::atomic<bool> _running;

  asio::steady_timer _heartbeatTimer;

  std::vector<uint8_t> _recvBuffer;
  std::queue<std::vector<uint8_t>> _packetQueue;
  std::mutex _queueMutex;

  uint32_t _clientId;
  uint32_t _sequence;

  std::map<uint32_t, std::string> _players;
  std::map<uint32_t, bool> _playerReady;
  std::map<uint32_t, uint8_t> _playerColors; // Map of clientId -> colorIndex
  mutable std::mutex _playersMutex;

  // Pending spawn messages (in case callback is not set yet)
  struct PendingSpawn {
    uint32_t entityId;
    uint8_t entityType;
    float x;
    float y;
    std::string enemyId;
  };
  std::vector<PendingSpawn> _pendingSpawns;
  std::mutex _pendingSpawnsMutex;

  // Latency measurement
  std::chrono::high_resolution_clock::time_point _lastHeartbeatSent;
  std::atomic<int> _latencyMs{-1}; // -1 means not available
  mutable std::mutex _latencyMutex;
};

} // namespace client
