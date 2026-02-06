# Network Architecture

Overview of the network architecture in R-Type.

## Architecture Overview

R-Type uses a client-server architecture with UDP networking for real-time multiplayer gameplay.

```
┌─────────────┐         ┌─────────────┐
│   Client    │◄──────►│   Server    │
│   (SFML)    │  UDP   │   (ASIO)    │
└─────────────┘         └─────────────┘
      │                       │
      │                       │
      ▼                       ▼
┌─────────────┐         ┌─────────────┐
│   Engine    │         │   Engine    │
│   (ECS)     │         │   (ECS)     │
└─────────────┘         └─────────────┘
```

## Multi-Threaded Architecture

### Server

The server uses a multi-threaded architecture to separate network operations from game operations:

```
┌─────────────────────────────────────────┐
│            Network Thread                │
│  ┌──────────────┐    ┌──────────────┐   │
│  │  UdpServer   │───►│ MessageQueue │   │
│  │  (ASIO)      │    │ (thread-safe)│   │
│  └──────────────┘    └──────────────┘   │
│         │                    │           │
└─────────┼────────────────────┼───────────┘
          │                    │
          │                    ▼
          │            ┌──────────────┐
          │            │   Game       │
          │            │   Thread     │
          │            │              │
          │            │  GameLoop    │
          │            │  ClientMgr   │
          │            │  World (ECS) │
          │            └──────────────┘
          │
          ▼
    ┌──────────────┐
    │   Socket     │
    │     UDP      │
    └──────────────┘
```

**Separation of responsibilities**:
- **Network Thread**: Manages only UDP packet reception/transmission
- **Game Thread**: Processes messages, updates world, sends updates

**Communication**: Via thread-safe `MessageQueue`

## Components

### Server Components

- **UdpServer**: Manages UDP socket and asynchronous operations
- **ClientManager**: Manages connected clients and timeouts
- **MessageQueue**: Thread-safe queue for network messages

### Client Components

- **NetworkManager**: Manages server connection and packet processing
- **Packet Queue**: Thread-safe queue for received packets

## Protocol

R-Type uses a custom UDP-based protocol:

- **Low latency** communication
- **Authoritative server** architecture
- **Heartbeat system** for connection management
- **Entity synchronization** for game state

See [Network Protocol Documentation](../network/protocol.md) for complete details.

## Synchronization

### Entity Updates

The server broadcasts entity updates to all clients:

- Position updates (`UPDATE_ENTITY`)
- Entity spawning (`SPAWN_ENTITY`)
- Entity destruction (`DESTROY_ENTITY`)

### Input Handling

Clients send input to the server:

- Movement input (`INPUT`)
- Action input (shooting, etc.)

The server processes inputs and updates the game state.

## Performance Considerations

- **Non-blocking operations**: All network operations are asynchronous
- **Separate threads**: Network operations don't block game loop
- **Efficient serialization**: Minimal overhead in packet serialization
- **Bandwidth optimization**: Only send updates when necessary

## Further Reading

- [Network Protocol](../network/protocol.md) - Complete protocol documentation
- [Network Implementation](../network/implementation.md) - Implementation details
- [Message Types](../network/messages.md) - All message types reference

