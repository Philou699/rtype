#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <asio.hpp>
#include "server/src/Protocol.hpp"

using namespace rtype::protocol;

int main(int argc, char* argv[]) {
    try {
        // Parse arguments
        std::string player_name = "TestPlayer";
        if (argc > 1) {
            player_name = argv[1];
        }
        
        std::string host = "localhost";
        unsigned short port = 4242;
        
        // Create UDP socket
        asio::io_context io_context;
        asio::ip::udp::socket socket(io_context, asio::ip::udp::v4());
        socket.non_blocking(false);
        
        // Resolve server endpoint
        asio::ip::udp::resolver resolver(io_context);
        asio::ip::udp::resolver::results_type endpoints = 
            resolver.resolve(asio::ip::udp::v4(), host, std::to_string(port));
        asio::ip::udp::endpoint server_endpoint = *endpoints.begin();
        
        std::cout << "========================================" << std::endl;
        std::cout << "  R-Type Test Client (Binary Protocol)" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "Player: " << player_name << std::endl;
        std::cout << "Server: " << server_endpoint << std::endl;
        std::cout << std::endl;
        
        // ====================================================================
        // Step 1: Send CONNECT message
        // ====================================================================
        std::cout << "📤 Sending CONNECT..." << std::endl;
        
        Packet connect_packet(MessageType::CONNECT, 1);
        ConnectMessage connect_msg;
        std::strncpy(connect_msg.player_name, player_name.c_str(), sizeof(connect_msg.player_name) - 1);
        connect_msg.client_version = 1;
        connect_packet.setPayload(connect_msg);
        
        auto connect_data = connect_packet.serialize();
        socket.send_to(asio::buffer(connect_data), server_endpoint);
        
        // Receive CONNECT_ACK
        std::array<char, 1024> recv_buffer;
        asio::ip::udp::endpoint sender_endpoint;
        
        size_t len = socket.receive_from(asio::buffer(recv_buffer), sender_endpoint);
        std::vector<uint8_t> response_data(recv_buffer.begin(), recv_buffer.begin() + len);
        
        Packet ack_packet = Packet::deserialize(response_data);
        if (ack_packet.getType() != MessageType::CONNECT_ACK) {
            std::cerr << "❌ Expected CONNECT_ACK, got " 
                      << messageTypeToString(ack_packet.getType()) << std::endl;
            return 1;
        }
        
        auto ack_msg = ack_packet.getPayload<ConnectAckMessage>();
        if (!ack_msg.success) {
            std::cerr << "❌ Connection refused: " << ack_msg.message << std::endl;
            return 1;
        }
        
        uint32_t client_id = ack_msg.client_id;
        std::cout << "✅ Connected! Client ID: " << client_id << std::endl;
        std::cout << "   Message: " << ack_msg.message << std::endl;
        std::cout << std::endl;
        
        // ====================================================================
        // Step 2: Send HEARTBEAT messages
        // ====================================================================
        std::cout << "💓 Sending heartbeats (press Ctrl+C to stop)..." << std::endl;
        std::cout << std::endl;
        
        uint32_t sequence = 2;
        int heartbeat_count = 0;
        
        for (int i = 0; i < 5; i++) {  // Send 5 heartbeats
            // Send HEARTBEAT
            Packet hb_packet(MessageType::HEARTBEAT, sequence++);
            HeartbeatMessage hb_msg;
            hb_msg.client_id = client_id;
            hb_msg.timestamp = PacketHeader::getCurrentTimestamp();
            hb_packet.setPayload(hb_msg);
            
            auto hb_data = hb_packet.serialize();
            socket.send_to(asio::buffer(hb_data), server_endpoint);
            
            std::cout << "💓 Heartbeat #" << (++heartbeat_count) << " sent" << std::endl;
            
            // Receive HEARTBEAT_ACK
            len = socket.receive_from(asio::buffer(recv_buffer), sender_endpoint);
            response_data.assign(recv_buffer.begin(), recv_buffer.begin() + len);
            
            Packet hb_ack = Packet::deserialize(response_data);
            if (hb_ack.getType() == MessageType::HEARTBEAT_ACK) {
                std::cout << "   ✅ ACK received" << std::endl;
            }
            
            // Wait 2 seconds before next heartbeat
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
        
        std::cout << std::endl;
        
        // ====================================================================
        // Step 3: Send INPUT message (example)
        // ====================================================================
        std::cout << "🎮 Sending INPUT (UP + SHOOT)..." << std::endl;
        
        Packet input_packet(MessageType::INPUT, sequence++);
        InputMessage input_msg;
        input_msg.client_id = client_id;
        input_msg.input_flags = 1 | 16;  // UP=1, SHOOT=16
        input_packet.setPayload(input_msg);
        
        auto input_data = input_packet.serialize();
        socket.send_to(asio::buffer(input_data), server_endpoint);
        
        std::cout << "✅ INPUT sent" << std::endl;
        std::cout << std::endl;
        
        // ====================================================================
        // Step 4: Send DISCONNECT
        // ====================================================================
        std::cout << "👋 Disconnecting..." << std::endl;
        
        Packet disconnect_packet(MessageType::DISCONNECT, sequence++);
        auto disconnect_data = disconnect_packet.serialize();
        socket.send_to(asio::buffer(disconnect_data), server_endpoint);
        
        std::cout << "✅ DISCONNECT sent" << std::endl;
        std::cout << std::endl;
        
        std::cout << "========================================" << std::endl;
        std::cout << "  Test completed successfully!" << std::endl;
        std::cout << "========================================" << std::endl;
        
    } catch (std::exception& e) {
        std::cerr << "❌ Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
