# Quick Start

Get R-Type running in minutes!

## Running the Game

### 1. Start the Server

In your first terminal:

```bash
./build/bin/server
```

You should see output indicating the server is listening on a UDP port (typically port 8080).

### 2. Start the Client

In a second terminal:

```bash
./build/bin/client
```

The client window should open, and you can connect to the server.

## Basic Usage

### Server Options

The server accepts command-line arguments:

```bash
./build/bin/server [port]
```

- `port`: UDP port to listen on (default: 8080)

### Client Options

The client connects to the server:

```bash
./build/bin/client [host] [port]
```

- `host`: Server hostname or IP (default: localhost)
- `port`: Server port (default: 8080)

### Example: Custom Port

```bash
# Terminal 1: Server on port 9000
./build/bin/server 9000

# Terminal 2: Client connecting to port 9000
./build/bin/client localhost 9000
```

## First Steps

1. **Start the server** - Run `./build/bin/server`
2. **Start the client** - Run `./build/bin/client` in another terminal
3. **Connect** - The client should automatically connect to the server
4. **Play** - Use arrow keys to move, spacebar to shoot

## Game Controls

- **Arrow Keys**: Move player
- **Spacebar**: Shoot
- **ESC**: Exit game

## Multiplayer

To test multiplayer:

1. Start the server: `./build/bin/server`
2. Start multiple clients in separate terminals:
   ```bash
   ./build/bin/client
   ```
3. Each client will connect and appear in the game

## Troubleshooting

### Server Won't Start

- Check if the port is already in use: `lsof -i :8080` (Linux/macOS) or `netstat -an | findstr 8080` (Windows)
- Try a different port: `./build/bin/server 9000`

### Client Can't Connect

- Verify the server is running
- Check firewall settings
- Ensure host and port are correct
- Check server logs for connection attempts

### Game Window Doesn't Appear

- Check that SFML dependencies are installed
- Verify graphics drivers are up to date
- Check client logs for errors

## Next Steps

- [ECS Architecture](../architecture/ecs.md) - Understand the game engine
- [Network Protocol](../network/protocol.md) - Learn about networking
- [Contributing Guide](../development/contributing.md) - Start developing

