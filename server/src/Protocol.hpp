#pragma once

#include <chrono>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace rtype::protocol {

// ============================================================================
// Message Types
// ============================================================================

enum class MessageType : uint8_t {
  // Client → Server
  CONNECT = 1,
  
  DISCONNECT = 2,
  INPUT = 3,
  HEARTBEAT = 4,

  // Server → Client
  CONNECT_ACK = 10,
  DISCONNECT_ACK = 11,
  UPDATE_ENTITY = 12,
  SPAWN_ENTITY = 13,
  DESTROY_ENTITY = 14,
  PLAYER_JOINED = 15,
  PLAYER_LEFT = 16,
  HEARTBEAT_ACK = 17,
  SPAWN_ENTITY_DETAILED = 18, // Spawn entity with full sprite info
  READY = 19,                 // Client → Server: Toggle ready state
  START_GAME = 20,            // Server → Client: Start the game
  COLOR_SELECT = 21,          // Client → Server: Select player color
  COLOR_UPDATE = 22,          // Server → Client: Broadcast color selection
    HEALTH_UPDATE = 23,         // Server → Client: Player health changed
  PONG_GAME_END = 24,         // Server → Client: Pong game ended (winner/loser)
  PONG_SCORE_UPDATE = 25,     // Server → Client: Pong score update
  LEVEL_TRANSITION = 26,      // Server → Client: Level transition notification

  // Lobby system
  CREATE_LOBBY = 27,          // Client → Server: Create a new lobby
  JOIN_LOBBY = 28,            // Client → Server: Join a lobby (by ID or code)
  LIST_LOBBIES = 29,          // Client → Server: Request list of public lobbies
  LOBBY_CREATED = 30,         // Server → Client: Lobby created successfully
  LOBBY_JOINED = 31,          // Server → Client: Successfully joined a lobby
  LOBBY_LIST = 32,            // Server → Client: List of public lobbies
  LOBBY_ERROR = 33,           // Server → Client: Lobby operation error
  SCORE_UPDATE = 34,          // Server → Client: Score update
};

// ============================================================================
// Packet Header (fixed size: 12 bytes)
// ============================================================================

#pragma pack(push, 1) // Disable padding for network transmission

struct PacketHeader {
  uint8_t type;          // MessageType
  uint8_t version;       // Protocol version (currently 1)
  uint16_t payload_size; // Size of payload in bytes
  uint32_t sequence;     // Sequence number for ordering
  uint32_t timestamp;    // Unix timestamp (seconds since epoch)

  PacketHeader()
      : type(0), version(1), payload_size(0), sequence(0), timestamp(0) {}

  PacketHeader(MessageType msg_type, uint16_t size, uint32_t seq)
      : type(static_cast<uint8_t>(msg_type)), version(1), payload_size(size),
        sequence(seq), timestamp(getCurrentTimestamp()) {}

  static uint32_t getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::seconds>(duration).count();
  }
};

// ============================================================================
// Message Payloads
// ============================================================================

// Client → Server: CONNECT
struct ConnectMessage {
  char player_name[32]; // Player name (null-terminated)
  uint8_t client_version;
  uint8_t game_mode; // 0 = R-Type, 1 = Pong

  ConnectMessage() : client_version(1), game_mode(0) {
    std::memset(player_name, 0, sizeof(player_name));
  }
};

// Server → Client: CONNECT_ACK
struct ConnectAckMessage {
  uint32_t client_id; // Assigned client ID
  uint8_t success;    // 1 = success, 0 = failure
  char message[64];   // Optional message

  ConnectAckMessage() : client_id(0), success(0) {
    std::memset(message, 0, sizeof(message));
  }
};

// Client → Server: INPUT
struct InputMessage {
  uint32_t client_id;
  uint8_t input_flags; // Bitfield: UP=1, DOWN=2, LEFT=4, RIGHT=8, SHOOT=16

  InputMessage() : client_id(0), input_flags(0) {}
};

// Server → Client: UPDATE_ENTITY
struct UpdateEntityMessage {
  uint32_t entity_id;
  float pos_x;
  float pos_y;
  float vel_x;
  float vel_y;
  uint8_t state; // Entity state (alive, dead, etc.)

  UpdateEntityMessage()
      : entity_id(0), pos_x(0), pos_y(0), vel_x(0), vel_y(0), state(0) {}
};

// Server → Client: SPAWN_ENTITY
struct SpawnEntityMessage {
  uint32_t entity_id;
  uint8_t entity_type; // 0=player, 1=enemy, 2=missile, etc.
  float pos_x;
  float pos_y;
  char enemy_id[64]; // Enemy template ID (e.g., "enemy_basic_1",
                     // "enemy_strong_1")

  SpawnEntityMessage() : entity_id(0), entity_type(0), pos_x(0), pos_y(0) {
    enemy_id[0] = '\0';
  }
};

// Server → Client: DESTROY_ENTITY
struct DestroyEntityMessage {
  uint32_t entity_id;

  DestroyEntityMessage() : entity_id(0) {}
};

// Server → Client: SPAWN_ENTITY_DETAILED (with sprite info)
struct SpawnEntityDetailedMessage {
  uint32_t entity_id;
  uint8_t entity_type; // 0=player, 1=enemy, 2=missile, etc.
  float pos_x;
  float pos_y;
  float vel_x;
  float vel_y;
  // Sprite info
  char texture_id[32]; // Texture identifier
  int16_t src_rect_x;  // Source rectangle X
  int16_t src_rect_y;  // Source rectangle Y
  int16_t src_rect_w;  // Source rectangle width
  int16_t src_rect_h;  // Source rectangle height
  float scale_x;
  float scale_y;
  uint8_t animated; // Whether sprite is animated (bool as uint8_t)
  int8_t layer;     // Render layer

  SpawnEntityDetailedMessage()
      : entity_id(0), entity_type(0), pos_x(0), pos_y(0), vel_x(0), vel_y(0),
        src_rect_x(0), src_rect_y(0), src_rect_w(0), src_rect_h(0),
        scale_x(1.0f), scale_y(1.0f), animated(0), layer(1) {
    std::memset(texture_id, 0, sizeof(texture_id));
  }
};

// Server → Client: PLAYER_JOINED
struct PlayerJoinedMessage {
  uint32_t client_id;
  char player_name[32];

  PlayerJoinedMessage() : client_id(0) {
    std::memset(player_name, 0, sizeof(player_name));
  }
};

// Server → Client: PLAYER_LEFT
struct PlayerLeftMessage {
  uint32_t client_id;

  PlayerLeftMessage() : client_id(0) {}
};

// Bidirectional: HEARTBEAT
struct HeartbeatMessage {
  uint32_t client_id;
  uint32_t timestamp;

  HeartbeatMessage() : client_id(0), timestamp(0) {}
};

// Client → Server: READY
struct ReadyMessage {
  uint32_t client_id;
  uint8_t ready; // 1 = ready, 0 = not ready

  ReadyMessage() : client_id(0), ready(0) {}
};

// Client → Server: COLOR_SELECT
struct ColorSelectMessage {
  uint32_t client_id;
  uint8_t color_index; // 0-4: color selection

  ColorSelectMessage() : client_id(0), color_index(0) {}
};

// Server → Client: COLOR_UPDATE
struct ColorUpdateMessage {
  uint32_t client_id;
  uint8_t color_index; // 0-4: color selection
  uint8_t success;     // 1 = color accepted, 0 = color already taken

  ColorUpdateMessage() : client_id(0), color_index(0), success(0) {}
};

// Server → Client: HEALTH_UPDATE
struct HealthUpdateMessage {
  uint32_t client_id;
  int32_t current_health;
  int32_t max_health;

  HealthUpdateMessage() : client_id(0), current_health(0), max_health(0) {}
};

// Pong game end message (winner/loser notification)
struct PongGameEndMessage {
  uint32_t winner_client_id;  // Client ID of the winner
  uint8_t your_score;         // Receiver's score
  uint8_t opponent_score;     // Opponent's score
  
  PongGameEndMessage() : winner_client_id(0), your_score(0), opponent_score(0) {}
};

// Pong score update message
struct PongScoreUpdateMessage {
  uint8_t score1;  // Player 1 (left) score
  uint8_t score2;  // Player 2 (right) score
  
  PongScoreUpdateMessage() : score1(0), score2(0) {}
};

// Server → Client: LEVEL_TRANSITION
struct LevelTransitionMessage {
  int32_t next_level_number; // Level number (or -1 if game complete)
  char level_name[64];       // Level name (null-terminated)
  float transition_duration; // Duration of transition in seconds

  LevelTransitionMessage() : next_level_number(-1), transition_duration(2.0f) {
    std::memset(level_name, 0, sizeof(level_name));
  }
};

// Client → Server: CREATE_LOBBY
struct CreateLobbyMessage {
  char player_name[32]; // Player name (null-terminated)
  uint8_t is_public;    // 1 = public, 0 = private
  char lobby_name[64];  // Lobby name (null-terminated)

  CreateLobbyMessage() : is_public(1) {
    std::memset(player_name, 0, sizeof(player_name));
    std::memset(lobby_name, 0, sizeof(lobby_name));
  }
};

// Client → Server: JOIN_LOBBY
struct JoinLobbyMessage {
  char player_name[32]; // Player name (null-terminated)
  uint32_t lobby_id;    // Lobby ID (0 if using code)
  char lobby_code[6];   // Lobby code (5 digits + null terminator)

  JoinLobbyMessage() : lobby_id(0) {
    std::memset(player_name, 0, sizeof(player_name));
    std::memset(lobby_code, 0, sizeof(lobby_code));
  }
};

// Client → Server: LIST_LOBBIES
struct ListLobbiesMessage {
  // Empty payload, just request the list
  ListLobbiesMessage() {}
};

// Server → Client: LOBBY_CREATED
struct LobbyCreatedMessage {
  uint32_t lobby_id; // Assigned lobby ID
  char
      lobby_code[6]; // Lobby code (5 digits + null terminator, empty if public)
  uint8_t success;   // 1 = success, 0 = failure
  char message[64];  // Optional message

  LobbyCreatedMessage() : lobby_id(0), success(0) {
    std::memset(lobby_code, 0, sizeof(lobby_code));
    std::memset(message, 0, sizeof(message));
  }
};

// Server → Client: LOBBY_JOINED
struct LobbyJoinedMessage {
  uint32_t lobby_id;  // Lobby ID
  uint32_t client_id; // Assigned client ID
  uint8_t success;    // 1 = success, 0 = failure
  char message[64];   // Optional message

  LobbyJoinedMessage() : lobby_id(0), client_id(0), success(0) {
    std::memset(message, 0, sizeof(message));
  }
};

// Server → Client: LOBBY_LIST (single lobby entry)
struct LobbyInfo {
  uint32_t lobby_id;
  char lobby_name[64];
  uint8_t player_count;
  uint8_t max_players;
  uint8_t is_public;

  LobbyInfo() : lobby_id(0), player_count(0), max_players(4), is_public(1) {
    std::memset(lobby_name, 0, sizeof(lobby_name));
  }
};

// Server → Client: LOBBY_LIST (response with multiple lobbies)
struct LobbyListMessage {
  uint8_t lobby_count;   // Number of lobbies in the list
  LobbyInfo lobbies[10]; // Max 10 lobbies per response

  LobbyListMessage() : lobby_count(0) {}
};

// Server → Client: LOBBY_ERROR
struct LobbyErrorMessage {
  uint8_t error_code; // Error code (1=not found, 2=full, 3=invalid code, etc.)
  char message[64];   // Error message

  LobbyErrorMessage() : error_code(0) {
    std::memset(message, 0, sizeof(message));
  }
};

// Server → Client: SCORE_UPDATE
struct ScoreUpdateMessage {
  uint32_t score;

  ScoreUpdateMessage() : score(0) {}
};

#pragma pack(pop) // Restore default padding

// ============================================================================
// Serialization / Deserialization
// ============================================================================

class Packet {
public:
  PacketHeader header;
  std::vector<uint8_t> payload;

  Packet() = default;

  Packet(MessageType type, uint32_t sequence = 0) : header(type, 0, sequence) {}

  // Serialize packet to bytes
  std::vector<uint8_t> serialize() const {
    std::vector<uint8_t> buffer;
    buffer.reserve(sizeof(PacketHeader) + payload.size());

    // Serialize header
    const uint8_t *header_ptr = reinterpret_cast<const uint8_t *>(&header);
    buffer.insert(buffer.end(), header_ptr, header_ptr + sizeof(PacketHeader));

    // Serialize payload
    buffer.insert(buffer.end(), payload.begin(), payload.end());

    return buffer;
  }

  // Deserialize packet from bytes
  static Packet deserialize(const std::vector<uint8_t> &buffer) {
    if (buffer.size() < sizeof(PacketHeader)) {
      throw std::runtime_error("Buffer too small for packet header");
    }

    Packet packet;

    // Deserialize header
    std::memcpy(&packet.header, buffer.data(), sizeof(PacketHeader));

    // Validate payload size to prevent buffer overflow attacks
    // Maximum payload size: 1024 bytes (UDP buffer) - 12 bytes (header) = 1012
    // bytes
    constexpr uint16_t MAX_PAYLOAD_SIZE = 1012;
    if (packet.header.payload_size > MAX_PAYLOAD_SIZE) {
      throw std::runtime_error("Payload size exceeds maximum allowed size");
    }

    // Validate payload size matches buffer
    if (buffer.size() < sizeof(PacketHeader) + packet.header.payload_size) {
      throw std::runtime_error("Buffer too small for payload");
    }

    // Deserialize payload
    packet.payload.resize(packet.header.payload_size);
    if (packet.header.payload_size > 0) {
      std::memcpy(packet.payload.data(), buffer.data() + sizeof(PacketHeader),
                  packet.header.payload_size);
    }

    return packet;
  }

  // Helper: Set payload from a struct
  template <typename T> void setPayload(const T &data) {
    payload.resize(sizeof(T));
    std::memcpy(payload.data(), &data, sizeof(T));
    header.payload_size = sizeof(T);
  }

  // Helper: Get payload as a struct
  template <typename T> T getPayload() const {
    if (payload.size() < sizeof(T)) {
      throw std::runtime_error("Payload too small for requested type");
    }

    T data;
    std::memcpy(&data, payload.data(), sizeof(T));
    return data;
  }

  // Validate packet
  bool validate() const {
    // Check version
    if (header.version != 1) {
      return false;
    }

    // Check payload size doesn't exceed maximum (prevent buffer overflow
    // attacks)
    constexpr uint16_t MAX_PAYLOAD_SIZE = 1012;
    if (header.payload_size > MAX_PAYLOAD_SIZE) {
      return false;
    }

    // Check payload size matches
    if (payload.size() != header.payload_size) {
      return false;
    }

    // Check message type is valid
    uint8_t type_val = header.type;
    if (type_val < 1 || type_val > 34) {
      return false;
    }

    return true;
  }

  MessageType getType() const { return static_cast<MessageType>(header.type); }
};

// ============================================================================
// Helper Functions
// ============================================================================

inline std::string messageTypeToString(MessageType type) {
  switch (type) {
  case MessageType::CONNECT:
    return "CONNECT";
  case MessageType::DISCONNECT:
    return "DISCONNECT";
  case MessageType::INPUT:
    return "INPUT";
  case MessageType::HEARTBEAT:
    return "HEARTBEAT";
  case MessageType::CONNECT_ACK:
    return "CONNECT_ACK";
  case MessageType::DISCONNECT_ACK:
    return "DISCONNECT_ACK";
  case MessageType::UPDATE_ENTITY:
    return "UPDATE_ENTITY";
  case MessageType::SPAWN_ENTITY:
    return "SPAWN_ENTITY";
  case MessageType::DESTROY_ENTITY:
    return "DESTROY_ENTITY";
  case MessageType::PLAYER_JOINED:
    return "PLAYER_JOINED";
  case MessageType::PLAYER_LEFT:
    return "PLAYER_LEFT";
  case MessageType::HEARTBEAT_ACK:
    return "HEARTBEAT_ACK";
  case MessageType::SPAWN_ENTITY_DETAILED:
    return "SPAWN_ENTITY_DETAILED";
  case MessageType::READY:
    return "READY";
  case MessageType::START_GAME:
    return "START_GAME";
  case MessageType::COLOR_SELECT:
    return "COLOR_SELECT";
  case MessageType::COLOR_UPDATE:
    return "COLOR_UPDATE";
  case MessageType::HEALTH_UPDATE:
    return "HEALTH_UPDATE";
  case MessageType::PONG_GAME_END:
    return "PONG_GAME_END";
  case MessageType::PONG_SCORE_UPDATE:
    return "PONG_SCORE_UPDATE";
  case MessageType::LEVEL_TRANSITION:
    return "LEVEL_TRANSITION";
  case MessageType::CREATE_LOBBY:
    return "CREATE_LOBBY";
  case MessageType::JOIN_LOBBY:
    return "JOIN_LOBBY";
  case MessageType::LIST_LOBBIES:
    return "LIST_LOBBIES";
  case MessageType::LOBBY_CREATED:
    return "LOBBY_CREATED";
  case MessageType::LOBBY_JOINED:
    return "LOBBY_JOINED";
  case MessageType::LOBBY_LIST:
    return "LOBBY_LIST";
  case MessageType::LOBBY_ERROR:
    return "LOBBY_ERROR";
  case MessageType::SCORE_UPDATE:
    return "SCORE_UPDATE";
  default:
    return "UNKNOWN";
  }
}

} // namespace rtype::protocol
