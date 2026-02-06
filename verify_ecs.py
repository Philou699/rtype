import socket
import struct
import time
import sys

SERVER_HOST = "127.0.0.1"
SERVER_PORT = 4242
BUFFER_SIZE = 1024

# Message Types
CONNECT = 1
DISCONNECT = 2
INPUT = 3
HEARTBEAT = 4
CONNECT_ACK = 10

def create_packet(msg_type, payload):
    version = 1
    sequence = 0
    timestamp = int(time.time())
    payload_size = len(payload)

    header = struct.pack("<BBHII", msg_type, version, payload_size, sequence, timestamp)
    return header + payload

def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.settimeout(2.0)

    try:
        # 1. Send CONNECT
        print("Sending CONNECT...")
        player_name = b"TestPlayer"
        player_name_padded = player_name + b'\0' * (32 - len(player_name))
        client_version = 1
        payload = struct.pack("<32sB", player_name_padded, client_version)

        packet = create_packet(CONNECT, payload)
        sock.sendto(packet, (SERVER_HOST, SERVER_PORT))

        # 2. Receive CONNECT_ACK
        data, _ = sock.recvfrom(BUFFER_SIZE)
        header = data[:12]
        payload = data[12:]

        msg_type, version, p_size, seq, ts = struct.unpack("<BBHII", header)
        print(f"Received packet type: {msg_type}")

        if msg_type == CONNECT_ACK:
            client_id, success, message = struct.unpack("<IB64s", payload)
            print(f"Connected! Client ID: {client_id}, Success: {success}")

            # 3. Send INPUT (UP)
            print("Sending INPUT (UP)...")
            input_flags = 1 # UP
            payload = struct.pack("<IB", client_id, input_flags)
            packet = create_packet(INPUT, payload)
            sock.sendto(packet, (SERVER_HOST, SERVER_PORT))

            time.sleep(0.5)

            # 4. Send INPUT (DOWN)
            print("Sending INPUT (DOWN)...")
            input_flags = 2 # DOWN
            payload = struct.pack("<IB", client_id, input_flags)
            packet = create_packet(INPUT, payload)
            sock.sendto(packet, (SERVER_HOST, SERVER_PORT))

            time.sleep(0.5)

            # 5. Send DISCONNECT
            print("Sending DISCONNECT...")
            packet = create_packet(DISCONNECT, b"") # Empty payload for disconnect from client?
            # Wait, Disconnect message payload?
            # Client -> Server DISCONNECT has no payload in Protocol.hpp?
            # Let's check Protocol.hpp again.
            # struct ConnectMessage... struct InputMessage...
            # There is no struct DisconnectMessage for Client->Server.
            # But Packet::getPayload<T> throws if size mismatch.
            # If payload is empty, it should be fine if no payload expected.
            # But wait, handleDisconnect calls getPayload? No.
            # handleDisconnect just uses sender endpoint.
            # So empty payload is fine.

            sock.sendto(packet, (SERVER_HOST, SERVER_PORT))
            print("Disconnected.")

    except Exception as e:
        print(f"Error: {e}")
    finally:
        sock.close()

if __name__ == "__main__":
    main()
