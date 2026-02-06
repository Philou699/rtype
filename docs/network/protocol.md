# Network Protocol Documentation

Complete documentation of the R-Type network protocol for real-time multiplayer gameplay.

## Table of Contents

1. [General Architecture](#general-architecture)
2. [Communication Protocol](#communication-protocol)
3. [Message Types](#message-types)
4. [Packet Structure](#packet-structure)
5. [Communication Flow](#communication-flow)
6. [Server Components](#server-components)
7. [Client Components](#client-components)
8. [Synchronization Mechanisms](#synchronization-mechanisms)

---

## General Architecture

The R-Type network system uses **UDP** (User Datagram Protocol) for communication between client and server. This architecture provides:

- **Low latency**: UDP is faster than TCP as it has no retransmission mechanism
- **Simplicity**: No complex connection management
- **Efficiency**: Perfect for real-time games where stale data can be ignored

### Main Components

```
┌─────────────┐                    ┌─────────────┐
│   Client    │◄────── UDP ───────►│   Server    │
│             │                    │             │
│ NetworkMgr  │                    │ UdpServer   │
│             │                    │ ClientMgr   │
│             │                    │ MessageQ    │
└─────────────┘                    └─────────────┘
```

---

## Communication Protocol

### Protocol Version

The current protocol is **version 1**. The version is included in each packet header to allow future updates.

### Packet Format

Each network packet follows a fixed structure:

```
┌─────────────────────────────────────┐
│         Header (12 bytes)           │
├─────────────────────────────────────┤
│  type          : 1 byte             │
│  version       : 1 byte             │
│  payload_size  : 2 bytes            │
│  sequence      : 4 bytes           │
│  timestamp     : 4 bytes           │
├─────────────────────────────────────┤
│         Payload (variable)          │
└─────────────────────────────────────┘
```

---

## Packet Structure

### Packet Header (PacketHeader)

```cpp
struct PacketHeader {
    uint8_t type;           // Message type (MessageType)
    uint8_t version;        // Protocol version (currently 1)
    uint16_t payload_size;  // Payload size in bytes
    uint32_t sequence;      // Sequence number for ordering
    uint32_t timestamp;     // Unix timestamp (seconds since epoch)
};
```

**Total size**: 12 bytes (with `#pragma pack(push, 1)` to avoid padding)

### Sequence Numbers

Each packet contains a sequence number that allows:
- Detection of lost or duplicated packets
- Message ordering if necessary
- State synchronization between client and server

---

## Message Types

### Client → Server Messages

| Type | Value | Description |
|------|-------|-------------|
| `CONNECT` | 1 | Connection request to server |
| `DISCONNECT` | 2 | Disconnection notification |
| `INPUT` | 3 | User input transmission |
| `HEARTBEAT` | 4 | Keep-alive signal |
| `READY` | 19 | Toggle ready state |
| `COLOR_SELECT` | 21 | Select player color |
| `CREATE_LOBBY` | 27 | Create a new lobby |
| `JOIN_LOBBY` | 28 | Join a lobby (by ID or code) |
| `LIST_LOBBIES` | 29 | Request list of public lobbies |

### Server → Client Messages

| Type | Value | Description |
|------|-------|-------------|
| `CONNECT_ACK` | 10 | Connection acknowledgment |
| `DISCONNECT_ACK` | 11 | Disconnection acknowledgment |
| `UPDATE_ENTITY` | 12 | Update of an existing entity |
| `SPAWN_ENTITY` | 13 | Creation of a new entity |
| `DESTROY_ENTITY` | 14 | Entity removal |
| `PLAYER_JOINED` | 15 | Notification that a player joined |
| `PLAYER_LEFT` | 16 | Notification that a player left |
| `HEARTBEAT_ACK` | 17 | Heartbeat acknowledgment |
| `SPAWN_ENTITY_DETAILED` | 18 | Spawn entity with full sprite info |
| `START_GAME` | 20 | Start the game |
| `COLOR_UPDATE` | 22 | Broadcast color selection |
| `HEALTH_UPDATE` | 23 | Player health changed |
| `PONG_GAME_END` | 24 | Pong game ended (winner/loser) |
| `PONG_SCORE_UPDATE` | 25 | Pong score update |
| `LEVEL_TRANSITION` | 26 | Level transition notification |
| `LOBBY_CREATED` | 30 | Lobby created successfully |
| `LOBBY_JOINED` | 31 | Successfully joined a lobby |
| `LOBBY_LIST` | 32 | List of public lobbies |
| `LOBBY_ERROR` | 33 | Lobby operation error |
| `SCORE_UPDATE` | 34 | Score update |

---

## Message Details

### CONNECT (Client → Server)

**Payload**: `ConnectMessage`

```cpp
struct ConnectMessage {
    char player_name[32];  // Player name (null-terminated)
    uint8_t client_version; // Client version
    uint8_t game_mode;     // 0 = R-Type, 1 = Pong
};
```

**Size**: 34 bytes

**Usage**: Sent by the client during initial connection.

---

### CONNECT_ACK (Server → Client)

**Payload**: `ConnectAckMessage`

```cpp
struct ConnectAckMessage {
    uint32_t client_id;     // Client ID assigned by server
    uint8_t success;        // 1 = success, 0 = failure
    char message[64];       // Optional message
};
```

**Size**: 69 bytes

**Usage**: Server response to a connection request. Contains the assigned client ID.

---

### INPUT (Client → Server)

**Payload**: `InputMessage`

```cpp
struct InputMessage {
    uint32_t client_id;
    uint8_t input_flags;    // Bitfield: UP=1, DOWN=2, LEFT=4, RIGHT=8, SHOOT=16
};
```

**Size**: 5 bytes

**Input flags**:
- `UP = 1` (bit 0)
- `DOWN = 2` (bit 1)
- `LEFT = 4` (bit 2)
- `RIGHT = 8` (bit 3)
- `SHOOT = 16` (bit 4)

**Example**: `input_flags = 9` means UP (1) + RIGHT (8)

---

### UPDATE_ENTITY (Server → Client)

**Payload**: `UpdateEntityMessage`

```cpp
struct UpdateEntityMessage {
    uint32_t entity_id;
    float pos_x;
    float pos_y;
    float vel_x;
    float vel_y;
    uint8_t state;          // Entity state (alive, dead, etc.)
};
```

**Size**: 21 bytes

**Usage**: Update of position and velocity of an existing entity.

---

### SPAWN_ENTITY (Server → Client)

**Payload**: `SpawnEntityMessage`

```cpp
struct SpawnEntityMessage {
    uint32_t entity_id;
    uint8_t entity_type;    // 0=player, 1=enemy, 2=missile, etc.
    float pos_x;
    float pos_y;
    char enemy_id[64];      // Enemy template ID
};
```

**Size**: 77 bytes

**Entity types**:
- `0`: Player
- `1`: Enemy
- `2`: Missile
- `3+`: Other entity types

---

### SPAWN_ENTITY_DETAILED (Server → Client)

**Payload**: `SpawnEntityDetailedMessage`

```cpp
struct SpawnEntityDetailedMessage {
    uint32_t entity_id;
    uint8_t entity_type;
    float pos_x;
    float pos_y;
    float vel_x;
    float vel_y;
    char texture_id[32];    // Texture identifier
    int16_t src_rect_x;     // Source rectangle X
    int16_t src_rect_y;     // Source rectangle Y
    int16_t src_rect_w;     // Source rectangle width
    int16_t src_rect_h;     // Source rectangle height
    float scale_x;
    float scale_y;
    uint8_t animated;       // Whether sprite is animated
    int8_t layer;           // Render layer
};
```

**Size**: Variable (approximately 70+ bytes)

**Usage**: Spawn entity with complete sprite information for rendering.

---

### DESTROY_ENTITY (Server → Client)

**Payload**: `DestroyEntityMessage`

```cpp
struct DestroyEntityMessage {
    uint32_t entity_id;
};
```

**Size**: 4 bytes

**Usage**: Notification of entity removal from the game.

---

### PLAYER_JOINED (Server → Client)

**Payload**: `PlayerJoinedMessage`

```cpp
struct PlayerJoinedMessage {
    uint32_t client_id;
    char player_name[32];
};
```

**Size**: 36 bytes

**Usage**: Notification to all clients that a new player joined the game.

---

### PLAYER_LEFT (Server → Client)

**Payload**: `PlayerLeftMessage`

```cpp
struct PlayerLeftMessage {
    uint32_t client_id;
};
```

**Size**: 4 bytes

**Usage**: Notification to all clients that a player left the game.

---

### HEARTBEAT / HEARTBEAT_ACK (Bidirectional)

**Payload**: `HeartbeatMessage`

```cpp
struct HeartbeatMessage {
    uint32_t client_id;
    uint32_t timestamp;
};
```

**Size**: 8 bytes

**Usage**: Keep-alive signal sent periodically to maintain active connection and detect disconnections.

---

## Communication Flow

### 1. Connection

```
Client                          Server
  |                                |
  |─── CONNECT ────────────────────>|
  |   (player_name, version)        |
  |                                | [Process connection]
  |                                | [Create ClientInfo]
  |                                | [Assign client_id]
  |<── CONNECT_ACK ─────────────────|
  |   (client_id, success)          |
  |                                |
  |─── HEARTBEAT ──────────────────>|
  |                                |
  |<── HEARTBEAT_ACK ───────────────|
  |                                |
  |<── PLAYER_JOINED ───────────────|
  |   (client_id, player_name)      |
```

### 2. During Gameplay

```
Client                          Server
  |                                |
  |─── INPUT ──────────────────────>|
  |   (client_id, input_flags)      |
  |                                | [Process inputs]
  |                                | [Update world]
  |<── UPDATE_ENTITY ───────────────|
  |   (entity_id, pos, vel)         |
  |                                |
  |<── SPAWN_ENTITY ────────────────|
  |   (entity_id, type, pos)        |
  |                                |
  |<── DESTROY_ENTITY ──────────────|
  |   (entity_id)                   |
```

### 3. Disconnection

```
Client                          Server
  |                                |
  |─── DISCONNECT ─────────────────>|
  |                                | [Remove ClientInfo]
  |<── DISCONNECT_ACK ──────────────|
  |                                |
  |                                | [Send PLAYER_LEFT]
  |                                |   to all clients]
```

---

## Server Components

### UdpServer

**File**: `server/src/UdpServer.hpp` / `server/src/UdpServer.cpp`

**Responsibilities**:
- UDP socket management
- Asynchronous message reception
- Asynchronous message sending
- Integration with `MessageQueue` for thread-safe communication

**Features**:
- Non-blocking socket (`non_blocking(true)`)
- Uses ASIO for asynchronous operations
- 1024 bytes reception buffer
- Supports callback or message queue

**Main methods**:
- `start()`: Starts listening on port
- `send(data, endpoint)`: Sends data to an endpoint
- `poll()`: Processes asynchronous operations without blocking
- `setMessageQueue(queue)`: Configures message queue

---

### ClientManager

**File**: `server/src/ClientManager.hpp`

**Responsibilities**:
- Management of connected clients
- Timeout detection (inactive clients)
- Client ↔ game entity association
- Thread-safe with mutex

**ClientInfo Structure**:
```cpp
struct ClientInfo {
    uint32_t id;                    // Unique client ID
    asio::ip::udp::endpoint endpoint; // Network endpoint
    std::string player_name;         // Player name
    std::chrono::steady_clock::time_point last_heartbeat; // Last heartbeat
    engine::Entity entity_id;        // Associated entity in game
    bool connected;                 // Connection state
};
```

**Main methods**:
- `addClient(endpoint, name)`: Adds a new client
- `removeClient(client_id)`: Removes a client
- `updateHeartbeat(client_id)`: Updates heartbeat timestamp
- `checkTimeouts()`: Returns list of expired clients
- `getClient(client_id)`: Retrieves client information
- `setEntityId(client_id, entity_id)`: Associates an entity to a client

**Default timeout**: 10 seconds

---

### MessageQueue

**File**: `server/src/MessageQueue.hpp`

**Responsibilities**:
- Thread-safe queue for network messages
- Communication between network thread and game thread
- Supports blocking and non-blocking operations

**NetworkMessage Structure**:
```cpp
struct NetworkMessage {
    std::vector<uint8_t> data;      // Binary data
    asio::ip::udp::endpoint sender;  // Sender
};
```

**Main methods**:
- `push(message)`: Adds a message to the queue
- `tryPop()`: Retrieves a message without blocking (returns `nullopt` if empty)
- `pop()`: Retrieves a message by blocking until one is available
- `empty()`: Checks if queue is empty
- `size()`: Returns number of messages in queue

**Typical usage**:
```cpp
// Network thread
message_queue.push(NetworkMessage(data, endpoint));

// Game thread
while (!message_queue.empty()) {
    auto msg = message_queue.tryPop();
    if (msg) {
        // Process message
    }
}
```

---

## Client Components

### NetworkManager

**File**: `client/include/client/NetworkManager.hpp` / `client/src/NetworkManager.cpp`

**Responsibilities**:
- Server connection management
- User input transmission
- Reception and processing of server updates
- Automatic heartbeat management
- Separate thread for network operations (ASIO)

**Public methods**:
- `connect(host, port)`: Connects to server
- `disconnect()`: Disconnects from server
- `sendInput(inputFlags)`: Sends user input
- `isConnected()`: Checks connection state
- `getPlayerList()`: Retrieves list of connected players
- `processPackets(handler)`: Processes received packets

**Callbacks**:
- `onEntityUpdate(entityId, x, y, vx, vy, state)`: Called on entity update
- `onEntitySpawn(entityId, type, x, y)`: Called on entity creation

**Reception mechanism**:
- Uses separate thread for ASIO `io_context`
- Asynchronous reception with `async_receive_from`
- Received packets stored in thread-safe queue

**Heartbeat**:
- Automatically sent every second
- Uses `asio::steady_timer` for periodicity
- Automatically stopped on disconnection

---

## Synchronization Mechanisms

### Heartbeat

**Objective**: Maintain active connection and detect disconnections.

**Functioning**:
1. Client sends `HEARTBEAT` every second
2. Server responds with `HEARTBEAT_ACK`
3. Server updates `last_heartbeat` in `ClientInfo`
4. Server periodically checks timeouts

**Advantages**:
- Fast disconnection detection (10 seconds max)
- Maintains NAT connection open
- Latency measurement possible (via timestamp)

---

### Timeout Management

**Implementation**: `ClientManager::checkTimeouts()`

**Process**:
1. Iterates through all connected clients
2. Calculates elapsed time since last heartbeat
3. If time exceeds timeout (10s by default), client is considered disconnected
4. Returns list of expired clients for processing

**Typical usage**:
```cpp
// In game loop
auto timed_out = client_manager.checkTimeouts();
for (const auto& client : timed_out) {
    // Clean up client entity
    // Send PLAYER_LEFT to all other clients
    // Free resources
}
```

---

### Sequence Numbers

**Objective**: Allow ordering and detection of lost packets.

**Implementation**:
- Each packet contains a `sequence` (uint32_t)
- Client increments sequence number on each send
- Server can use this number to:
  - Detect duplicated packets
  - Reorder packets if necessary
  - Measure packet loss

**Note**: Currently, sequence numbers are generated but not yet used for server-side validation.

---

### Thread Safety

**Problem**: Network operations are asynchronous and can occur in different threads.

**Solutions**:
- **MessageQueue**: Uses `std::mutex` and `std::condition_variable` for synchronization
- **ClientManager**: All methods protected by `std::mutex`
- **NetworkManager**: Uses mutexes to protect shared data structures (`_players`, `_packetQueue`)

**Thread-safe architecture**:
```
Network Thread          Game Thread
     |                      |
     |─── MessageQueue ────>|
     |   (thread-safe)      |
     |                      | [Process messages]
```

---

## Serialization / Deserialization

### Packet Class

**File**: `server/src/Protocol.hpp`

**Responsibilities**:
- Packet serialization to bytes
- Byte deserialization to packets
- Packet validation
- Header and payload management

**Main methods**:
- `serialize()`: Converts packet to `vector<uint8_t>`
- `deserialize(buffer)`: Creates packet from buffer
- `setPayload<T>(data)`: Sets payload from structure
- `getPayload<T>()`: Retrieves payload as structure
- `validate()`: Validates packet (version, size, type)

**Usage example**:
```cpp
// Creation and sending
Packet packet(MessageType::INPUT, sequence++);
InputMessage msg;
msg.client_id = client_id;
msg.input_flags = flags;
packet.setPayload(msg);
auto data = packet.serialize();
socket.send(data, endpoint);

// Reception and processing
auto buffer = receive();
Packet packet = Packet::deserialize(buffer);
if (packet.validate() && packet.getType() == MessageType::UPDATE_ENTITY) {
    auto msg = packet.getPayload<UpdateEntityMessage>();
    // Process message
}
```

---

## Best Practices

### Server Side

1. **Validation**: Always validate packets with `packet.validate()`
2. **Error handling**: Gracefully handle malformed packets
3. **Timeout**: Regularly check timeouts (in game loop)
4. **Broadcast**: Use loops to send to all clients
5. **Thread safety**: Always use `ClientManager` to access clients

### Client Side

1. **Heartbeat**: Do not disable automatic heartbeat
2. **Reconnection**: Implement reconnection logic on failure
3. **Interpolation**: Use updates to interpolate positions
4. **Queue**: Regularly process packet queue in game loop
5. **Callbacks**: Define callbacks before connection

---

## Limitations and Future Improvements

### Current Limitations

1. **No retransmission**: UDP does not guarantee delivery
2. **No encryption**: Data sent in plain text
3. **No compression**: Packets are not compressed
4. **No sequence validation**: Sequence numbers are not verified
5. **No rate limiting**: No bandwidth limitation

### Possible Improvements

1. **Reliable UDP**: Implement retransmission system for critical messages
2. **Encryption**: Add DTLS or custom encryption
3. **Compression**: Compress payloads to reduce bandwidth
4. **Rate limiting**: Limit packets per second
5. **Lag compensation**: Implement latency compensation for shooting
6. **Client-side prediction**: Predict movements client-side
7. **Server reconciliation**: Correct predictions with server updates

---

## Code Examples

### Server: Processing CONNECT Message

```cpp
auto msg = message_queue.tryPop();
if (msg) {
    Packet packet = Packet::deserialize(msg->data);
    if (packet.validate() && packet.getType() == MessageType::CONNECT) {
        auto connect_msg = packet.getPayload<ConnectMessage>();

        // Add client
        uint32_t client_id = client_manager.addClient(
            msg->sender,
            std::string(connect_msg.player_name)
        );

        // Send CONNECT_ACK
        Packet ack(MessageType::CONNECT_ACK, packet.header.sequence);
        ConnectAckMessage ack_msg;
        ack_msg.client_id = client_id;
        ack_msg.success = 1;
        std::strcpy(ack_msg.message, "Welcome!");
        ack.setPayload(ack_msg);

        udp_server.send(ack.serialize(), msg->sender);

        // Notify other clients
        broadcastPlayerJoined(client_id, connect_msg.player_name);
    }
}
```

### Client: Sending Input

```cpp
void GameplayState::handleInput() {
    uint8_t flags = 0;
    if (isKeyPressed(UP)) flags |= 1;
    if (isKeyPressed(DOWN)) flags |= 2;
    if (isKeyPressed(LEFT)) flags |= 4;
    if (isKeyPressed(RIGHT)) flags |= 8;
    if (isKeyPressed(SHOOT)) flags |= 16;

    if (flags != 0) {
        network_manager.sendInput(flags);
    }
}
```

### Client: Processing Entity Updates

```cpp
network_manager.onEntityUpdate = [this](uint32_t id, float x, float y,
                                         float vx, float vy, uint8_t state) {
    // Update entity in local world
    auto entity = world.getEntity(id);
    if (entity != entt::null) {
        auto& pos = world.getComponent<Position>(entity);
        auto& vel = world.getComponent<Velocity>(entity);

        pos.x = x;
        pos.y = y;
        vel.x = vx;
        vel.y = vy;
    }
};
```

---

## Conclusion

This network protocol provides a solid foundation for real-time multiplayer games. It is designed to be:

- **Simple**: Clear and easy to understand packet structure
- **Efficient**: Uses UDP for low latency
- **Extensible**: Protocol versioning for future updates
- **Robust**: Timeout and heartbeat management for disconnection detection

For questions or improvements, refer to source files in `server/src/` and `client/src/`.

