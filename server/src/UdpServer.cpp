#include "UdpServer.hpp"
#include <iostream>

#ifdef _WIN32
    #include <winsock2.h>
    #include <mstcpip.h>
#endif

namespace rtype {

UdpServer::UdpServer(unsigned short port)
    : socket_(io_context_, asio::ip::udp::endpoint(asio::ip::address_v4::any(), port))
    , port_(port)
    , message_queue_(nullptr)
    , stats_start_time_(std::chrono::steady_clock::now())
    , last_stats_update_(std::chrono::steady_clock::now())
{
    // Set socket to non-blocking mode
    socket_.non_blocking(true);

#ifdef _WIN32
    // Windows-specific fix for "Connection Reset" error on UDP sockets
    // This ignores ICMP Port Unreachable messages which would otherwise cause the next receive to fail
    try {
        BOOL newBehavior = FALSE;
        DWORD bytesReturned = 0;
        WSAIoctl(socket_.native_handle(), SIO_UDP_CONNRESET, &newBehavior, sizeof(newBehavior), NULL, 0, &bytesReturned, NULL, NULL);
    } catch (const std::exception& e) {
        std::cerr << "[UdpServer] Warning: Failed to apply Windows UDP fix: " << e.what() << std::endl;
    }
#endif

    std::cout << "[UdpServer] Server created on port " << port << std::endl;
    std::cout << "[UdpServer] Listening on all interfaces (0.0.0.0:" << port << ")" << std::endl;
    std::cout << "[UdpServer] Local endpoint: " << getLocalEndpoint() << std::endl;
}

UdpServer::~UdpServer() {
    stop();
}

void UdpServer::start() {
    std::cout << "[UdpServer] Starting server..." << std::endl;
    startReceive();
}

void UdpServer::stop() {
    if (socket_.is_open()) {
        std::cout << "[UdpServer] Stopping server..." << std::endl;
        asio::error_code ec;
        socket_.close(ec);
        if (ec) {
            std::cerr << "[UdpServer] Error closing socket: " << ec.message() << std::endl;
        }
    }
}

bool UdpServer::send(const std::string& data, const asio::ip::udp::endpoint& endpoint) {
    try {
        // Update statistics
        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            stats_.bytesSent += data.size();
            stats_.packetsSent++;
            bytes_sent_since_reset_ += data.size();
            packets_sent_since_reset_++;
        }

        // Asynchronous send (non-blocking)
        socket_.async_send_to(
            asio::buffer(data),
            endpoint,
            [this](const asio::error_code& error, size_t bytes_transferred) {
                handleSend(error, bytes_transferred);
            }
        );
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[UdpServer] Send error: " << e.what() << std::endl;
        return false;
    }
}

void UdpServer::setReceiveCallback(ReceiveCallback callback) {
    receive_callback_ = std::move(callback);
}

void UdpServer::setMessageQueue(MessageQueue* queue) {
    message_queue_ = queue;
}

void UdpServer::run() {
    io_context_.run();
}

size_t UdpServer::poll() {
    // Process pending asynchronous operations without blocking
    return io_context_.poll();
}

asio::ip::udp::endpoint UdpServer::getLocalEndpoint() const {
    return socket_.local_endpoint();
}

void UdpServer::startReceive() {
    // Asynchronous receive (non-blocking)
    socket_.async_receive_from(
        asio::buffer(recv_buffer_),
        remote_endpoint_,
        [this](const asio::error_code& error, size_t bytes_transferred) {
            handleReceive(error, bytes_transferred);
        }
    );
}

void UdpServer::handleReceive(const asio::error_code& error, size_t bytes_transferred) {
    if (!error) {
        if (bytes_transferred > 0) {
            // Update statistics
            {
                std::lock_guard<std::mutex> lock(stats_mutex_);
                stats_.bytesReceived += bytes_transferred;
                stats_.packetsReceived++;
                bytes_received_since_reset_ += bytes_transferred;
                packets_received_since_reset_++;
            }

            std::vector<uint8_t> received_data(recv_buffer_.begin(),
                                               recv_buffer_.begin() + bytes_transferred);

            std::cout << "[UdpServer] Received " << bytes_transferred
                      << " bytes from " << remote_endpoint_.address().to_string()
                      << ":" << remote_endpoint_.port() << std::endl;

            // Push to message queue if available (for thread-safe communication)
            if (message_queue_) {
                message_queue_->push(NetworkMessage(received_data, remote_endpoint_));
            }
            // Otherwise call user-defined callback if set
            else if (receive_callback_) {
                std::string str_data(received_data.begin(), received_data.end());
                receive_callback_(str_data, remote_endpoint_);
            }
        } else {
             std::cout << "[UdpServer] Received empty packet from " << remote_endpoint_ << std::endl;
        }

        // Continue listening for more messages (CRITICAL: Must be called even for 0 bytes)
        startReceive();
    } else {
        std::cerr << "[UdpServer] Receive error: " << error.message() << std::endl;

        // Continue listening even after error (unless socket is closed/aborted)
        if (error != asio::error::operation_aborted) {
            startReceive();
        }
    }
}

void UdpServer::handleSend(const asio::error_code& error, size_t bytes_transferred) {
    if (!error) {
        std::cout << "[UdpServer] Sent " << bytes_transferred << " bytes" << std::endl;
    } else {
        std::cerr << "[UdpServer] Send error: " << error.message() << std::endl;
    }
}

UdpServer::NetworkStats UdpServer::getStats() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    // Update per-second rates
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - last_stats_update_).count();

    if (elapsed >= 1000) { // Update every second
        float elapsedSeconds = elapsed / 1000.0f;

        NetworkStats result = stats_;
        result.bytesPerSecondSent = bytes_sent_since_reset_ / elapsedSeconds;
        result.bytesPerSecondReceived = bytes_received_since_reset_ / elapsedSeconds;
        result.packetsPerSecondSent = packets_sent_since_reset_ / elapsedSeconds;
        result.packetsPerSecondReceived = packets_received_since_reset_ / elapsedSeconds;

        return result;
    }

    return stats_;
}

void UdpServer::resetStats() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    bytes_sent_since_reset_ = 0;
    bytes_received_since_reset_ = 0;
    packets_sent_since_reset_ = 0;
    packets_received_since_reset_ = 0;
    last_stats_update_ = std::chrono::steady_clock::now();
}

} // namespace rtype
