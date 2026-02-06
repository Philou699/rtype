# Message Types Reference

Complete reference of all message types in the R-Type network protocol.

## Message Type Enumeration

All message types are defined in `server/src/Protocol.hpp`:

```cpp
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
  SPAWN_ENTITY_DETAILED = 18,
  READY = 19,
  START_GAME = 20,
  COLOR_SELECT = 21,
  COLOR_UPDATE = 22,
  HEALTH_UPDATE = 23,
  PONG_GAME_END = 24,
  PONG_SCORE_UPDATE = 25,
  LEVEL_TRANSITION = 26,
  CREATE_LOBBY = 27,
  JOIN_LOBBY = 28,
  LIST_LOBBIES = 29,
  LOBBY_CREATED = 30,
  LOBBY_JOINED = 31,
  LOBBY_LIST = 32,
  LOBBY_ERROR = 33,
  SCORE_UPDATE = 34,
};
```

## Quick Reference Table

### Client → Server

| Message Type | Value | Payload | Size | Description |
|--------------|-------|---------|------|-------------|
| `CONNECT` | 1 | `ConnectMessage` | 34 bytes | Initial connection request |
| `DISCONNECT` | 2 | None | 0 bytes | Disconnection notification |
| `INPUT` | 3 | `InputMessage` | 5 bytes | User input (movement, shooting) |
| `HEARTBEAT` | 4 | `HeartbeatMessage` | 8 bytes | Keep-alive signal |
| `READY` | 19 | `ReadyMessage` | 5 bytes | Toggle ready state in lobby |
| `COLOR_SELECT` | 21 | `ColorSelectMessage` | 5 bytes | Select player color |
| `CREATE_LOBBY` | 27 | `CreateLobbyMessage` | 98 bytes | Create new lobby |
| `JOIN_LOBBY` | 28 | `JoinLobbyMessage` | 42 bytes | Join existing lobby |
| `LIST_LOBBIES` | 29 | `ListLobbiesMessage` | 0 bytes | Request public lobby list |

### Server → Client

| Message Type | Value | Payload | Size | Description |
|--------------|-------|---------|------|-------------|
| `CONNECT_ACK` | 10 | `ConnectAckMessage` | 69 bytes | Connection acknowledgment |
| `DISCONNECT_ACK` | 11 | None | 0 bytes | Disconnection acknowledgment |
| `UPDATE_ENTITY` | 12 | `UpdateEntityMessage` | 21 bytes | Entity position/velocity update |
| `SPAWN_ENTITY` | 13 | `SpawnEntityMessage` | 77 bytes | Spawn new entity |
| `DESTROY_ENTITY` | 14 | `DestroyEntityMessage` | 4 bytes | Remove entity |
| `PLAYER_JOINED` | 15 | `PlayerJoinedMessage` | 36 bytes | Player joined notification |
| `PLAYER_LEFT` | 16 | `PlayerLeftMessage` | 4 bytes | Player left notification |
| `HEARTBEAT_ACK` | 17 | `HeartbeatMessage` | 8 bytes | Heartbeat acknowledgment |
| `SPAWN_ENTITY_DETAILED` | 18 | `SpawnEntityDetailedMessage` | ~70 bytes | Spawn with sprite info |
| `START_GAME` | 20 | None | 0 bytes | Start game signal |
| `COLOR_UPDATE` | 22 | `ColorUpdateMessage` | 6 bytes | Color selection update |
| `HEALTH_UPDATE` | 23 | `HealthUpdateMessage` | 12 bytes | Player health change |
| `PONG_GAME_END` | 24 | `PongGameEndMessage` | 7 bytes | Pong game end |
| `PONG_SCORE_UPDATE` | 25 | `PongScoreUpdateMessage` | 2 bytes | Pong score update |
| `LEVEL_TRANSITION` | 26 | `LevelTransitionMessage` | 72 bytes | Level transition |
| `LOBBY_CREATED` | 30 | `LobbyCreatedMessage` | 75 bytes | Lobby creation confirmation |
| `LOBBY_JOINED` | 31 | `LobbyJoinedMessage` | Variable | Lobby join confirmation |
| `LOBBY_LIST` | 32 | `LobbyListMessage` | Variable | Public lobby list |
| `LOBBY_ERROR` | 33 | `LobbyErrorMessage` | 68 bytes | Lobby operation error |
| `SCORE_UPDATE` | 34 | `ScoreUpdateMessage` | Variable | Score update |

## Message Structures

See [Protocol Documentation](protocol.md) for detailed message structure definitions and usage examples.

## Message Flow Diagrams

### Connection Flow

```
Client                    Server
  |                         |
  |─── CONNECT ────────────>|
  |                         |
  |<── CONNECT_ACK ─────────|
  |                         |
  |─── HEARTBEAT ──────────>|
  |                         |
  |<── HEARTBEAT_ACK ───────|
```

### Gameplay Flow

```
Client                    Server
  |                         |
  |─── INPUT ──────────────>|
  |                         |
  |<── UPDATE_ENTITY ───────|
  |<── SPAWN_ENTITY ────────|
  |<── DESTROY_ENTITY ──────|
```

### Lobby Flow

```
Client                    Server
  |                         |
  |─── CREATE_LOBBY ───────>|
  |                         |
  |<── LOBBY_CREATED ───────|
  |                         |
  |─── READY ───────────────>|
  |                         |
  |<── START_GAME ──────────|
```

## Implementation Notes

- All messages are serialized using the `Packet` class
- Messages use `#pragma pack(push, 1)` to ensure no padding
- All strings are null-terminated C-style strings
- Integer types use fixed sizes (uint8_t, uint16_t, uint32_t, int32_t)
- Floating-point values use `float` (32-bit)

For implementation details, see [Network Implementation](implementation.md).

