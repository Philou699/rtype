/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Server - Common definitions and global variables
*/

#include "ServerCommon.hpp"
#include <iostream>
#include <csignal>

// Global flag for graceful shutdown
std::atomic<bool> running(true);

// Lag compensation
std::map<uint32_t, std::deque<PositionSnapshot>> playerPositionHistory;
std::mutex positionHistoryMutex;

// Maximum history duration: 500ms (for lag compensation)
const std::chrono::milliseconds MAX_HISTORY_DURATION(500);
const std::chrono::milliseconds SNAPSHOT_INTERVAL(16); // ~60 FPS

// Pong game constants
const float PONG_SCREEN_WIDTH = 1920.0f;
const float PONG_SCREEN_HEIGHT = 1080.0f;
const float PONG_PADDLE_WIDTH = 20.0f;
const float PONG_PADDLE_HEIGHT = 120.0f;
const float PONG_BALL_SIZE = 20.0f;
const float PONG_PADDLE_SPEED = 400.0f;
const float PONG_BALL_SPEED = 300.0f;
const float PONG_PADDLE_MARGIN = 50.0f;
const int PONG_WIN_SCORE = 10;  // Score needed to win

// Pong entity IDs (offset to avoid conflicts)
constexpr uint32_t PONG_ENTITY_OFFSET = 50000;
const uint32_t PONG_PADDLE1_ID = PONG_ENTITY_OFFSET + 1;
const uint32_t PONG_PADDLE2_ID = PONG_ENTITY_OFFSET + 2;
const uint32_t PONG_BALL_ID = PONG_ENTITY_OFFSET + 3;

// Pong game state
PongGameState pongState;
std::mutex pongMutex;

// Signal handler
void signalHandler(int signal) {
  std::cout << "\n[Main] Received signal " << signal << ", shutting down..."
            << std::endl;
  running = false;
}

// Network thread
void networkThread(UdpServer &server) {
  std::cout << "[NetworkThread] Started" << std::endl;

  try {
    server.run();
  } catch (const std::exception &e) {
    std::cerr << "[NetworkThread] Exception: " << e.what() << std::endl;
  }

  std::cout << "[NetworkThread] Stopped" << std::endl;
}

// Send a packet to a client
void sendPacket(UdpServer &server, const Packet &packet,
                const asio::ip::udp::endpoint &endpoint) {
  auto data = packet.serialize();
  std::string str_data(data.begin(), data.end());
  server.send(str_data, endpoint);
}

// Broadcast a packet to clients (optionally filtered by game mode)
void broadcastPacket(UdpServer &server, const Packet &packet,
                     const ClientManager &client_mgr, std::optional<uint8_t> game_mode) {
  auto clients = client_mgr.getAllClients();
  for (const auto &client : clients) {
    if (!game_mode.has_value() || client.game_mode == game_mode.value()) {
      sendPacket(server, packet, client.endpoint);
    }
  }
}

