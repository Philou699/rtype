# Network Implementation Details

Technical details about the network implementation in R-Type.

## Architecture Overview

The network layer uses a multi-threaded architecture:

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

## Thread Safety

### MessageQueue

The `MessageQueue` class provides thread-safe communication:

```cpp
class MessageQueue {
    std::queue<NetworkMessage> _queue;
    std::mutex _mutex;
    std::condition_variable _cv;

public:
    void push(const NetworkMessage& msg);
    std::optional<NetworkMessage> tryPop();
    NetworkMessage pop(); // Blocks until available
};
```

### ClientManager

All `ClientManager` operations are protected by a mutex:

```cpp
class ClientManager {
    std::unordered_map<uint32_t, ClientInfo> _clients;
    std::mutex _mutex;
    uint32_t _nextClientId = 1;

public:
    uint32_t addClient(const asio::ip::udp::endpoint& endpoint,
                       const std::string& name);
    void removeClient(uint32_t clientId);
    // ... other methods
};
```

## Packet Serialization

### Packet Class

The `Packet` class handles serialization/deserialization:

```cpp
class Packet {
    PacketHeader header;
    std::vector<uint8_t> payload;

public:
    template<typename T>
    void setPayload(const T& data);

    template<typename T>
    T getPayload() const;

    std::vector<uint8_t> serialize() const;
    static Packet deserialize(const std::vector<uint8_t>& data);
    bool validate() const;
};
```

### Serialization Process

1. Create `PacketHeader` with message type and sequence
2. Set payload using `setPayload<T>()`
3. Serialize to `vector<uint8_t>` using `serialize()`
4. Send via UDP socket

### Deserialization Process

1. Receive `vector<uint8_t>` from socket
2. Deserialize using `Packet::deserialize()`
3. Validate using `validate()`
4. Extract payload using `getPayload<T>()`

## ASIO Integration

### UdpServer

The `UdpServer` class wraps ASIO UDP socket:

```cpp
class UdpServer {
    asio::ip::udp::socket _socket;
    asio::ip::udp::endpoint _remoteEndpoint;
    std::array<uint8_t, 1024> _recvBuffer;
    MessageQueue* _messageQueue = nullptr;

public:
    void start(uint16_t port);
    void send(const std::vector<uint8_t>& data,
              const asio::ip::udp::endpoint& endpoint);
    void poll();

private:
    void startReceive();
    void handleReceive(const asio::error_code& error,
                      std::size_t bytesReceived);
};
```

### Asynchronous Reception

```cpp
void UdpServer::startReceive() {
    _socket.async_receive_from(
        asio::buffer(_recvBuffer),
        _remoteEndpoint,
        [this](const asio::error_code& error, std::size_t bytesReceived) {
            handleReceive(error, bytesReceived);
        }
    );
}
```

## Client NetworkManager

### Thread Management

The client uses a separate thread for network operations:

```cpp
class NetworkManager {
    asio::io_context _ioContext;
    asio::ip::udp::socket _socket;
    std::thread _networkThread;
    std::queue<Packet> _packetQueue;
    std::mutex _queueMutex;

public:
    void connect(const std::string& host, uint16_t port);
    void disconnect();

private:
    void networkThreadFunc();
    void startReceive();
};
```

### Heartbeat Mechanism

Automatic heartbeat every second:

```cpp
void NetworkManager::startHeartbeat() {
    _heartbeatTimer.expires_after(std::chrono::seconds(1));
    _heartbeatTimer.async_wait([this](const asio::error_code& ec) {
        if (!ec && _connected) {
            sendHeartbeat();
            startHeartbeat(); // Schedule next heartbeat
        }
    });
}
```

## Error Handling

### Packet Validation

All received packets are validated:

```cpp
bool Packet::validate() const {
    if (header.version != 1) return false;
    if (payload.size() != header.payload_size) return false;
    // Additional validation...
    return true;
}
```

### Connection Timeout

Clients are removed after timeout:

```cpp
std::vector<uint32_t> ClientManager::checkTimeouts() {
    std::lock_guard<std::mutex> lock(_mutex);
    std::vector<uint32_t> timedOut;

    auto now = std::chrono::steady_clock::now();
    for (auto& [id, client] : _clients) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            now - client.last_heartbeat
        ).count();

        if (elapsed > TIMEOUT_SECONDS) {
            timedOut.push_back(id);
        }
    }

    return timedOut;
}
```

## Performance Considerations

### Buffer Sizes

- Reception buffer: 1024 bytes (sufficient for all message types)
- Message queue: Unlimited (but processed every frame)

### Bandwidth Optimization

- Only send entity updates when position/velocity changes
- Batch multiple updates when possible
- Use efficient serialization (no padding)

### Latency Optimization

- Non-blocking socket operations
- Separate network thread
- Minimal processing in network thread

## Debugging

### Logging

Use spdlog for network logging:

```cpp
#include <spdlog/spdlog.h>

spdlog::info("Client {} connected from {}", clientId, endpoint);
spdlog::warn("Packet validation failed: {}", reason);
spdlog::error("Network error: {}", error.message());
```

### Packet Inspection

Inspect packet contents:

```cpp
auto packet = Packet::deserialize(buffer);
spdlog::debug("Received packet: type={}, size={}, seq={}",
              static_cast<int>(packet.getType()),
              packet.header.payload_size,
              packet.header.sequence);
```

## Testing

### Unit Tests

Test packet serialization:

```cpp
TEST_CASE("Packet serialization") {
    Packet packet(MessageType::INPUT, 1);
    InputMessage msg;
    msg.client_id = 42;
    msg.input_flags = 9;
    packet.setPayload(msg);

    auto data = packet.serialize();
    auto deserialized = Packet::deserialize(data);

    REQUIRE(deserialized.validate());
    REQUIRE(deserialized.getType() == MessageType::INPUT);
    auto received = deserialized.getPayload<InputMessage>();
    REQUIRE(received.client_id == 42);
    REQUIRE(received.input_flags == 9);
}
```

### Integration Tests

Test network communication:

```cpp
// Start server
UdpServer server;
server.start(8080);

// Connect client
NetworkManager client;
client.connect("localhost", 8080);

// Send message
client.sendInput(9);

// Verify reception
// ...
```

## Best Practices

1. **Always validate packets** before processing
2. **Use thread-safe structures** for shared data
3. **Handle errors gracefully** - don't crash on network errors
4. **Log important events** for debugging
5. **Test with multiple clients** to verify thread safety
6. **Monitor bandwidth** in production
7. **Implement rate limiting** to prevent abuse

