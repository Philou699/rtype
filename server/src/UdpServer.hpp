#pragma once

#include <asio.hpp>
#include <array>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <mutex>
#include <chrono>
#include <cstdint>
#include "MessageQueue.hpp"

namespace rtype {

/**
 * @brief UDP Server class with non-blocking socket operations
 *
 * This class encapsulates a UDP socket server that can receive and send
 * data asynchronously using ASIO library. It can optionally push received
 * messages to a thread-safe queue for processing by another thread.
 */
class UdpServer {
public:
    static constexpr size_t BUFFER_SIZE = 1024;

    using ReceiveCallback = std::function<void(const std::string&, const asio::ip::udp::endpoint&)>;

    /**
     * @brief Construct a new UDP Server
     *
     * @param port Port number to bind the server to
     */
    explicit UdpServer(unsigned short port);

    /**
     * @brief Destroy the UDP Server
     */
    ~UdpServer();

    /**
     * @brief Start the server and begin listening for incoming messages
     */
    void start();

    /**
     * @brief Stop the server
     */
    void stop();

    /**
     * @brief Send data to a specific endpoint (non-blocking)
     *
     * @param data Data to send
     * @param endpoint Destination endpoint
     * @return true if send was initiated successfully
     * @return false otherwise
     */
    bool send(const std::string& data, const asio::ip::udp::endpoint& endpoint);

    /**
     * @brief Set the callback function for received messages
     *
     * @param callback Function to call when data is received
     */
    void setReceiveCallback(ReceiveCallback callback);

    /**
     * @brief Set the message queue for received messages
     *
     * When a message queue is set, received messages will be pushed to the queue
     * instead of calling the callback. This is useful for thread-safe communication.
     *
     * @param queue Pointer to the message queue
     */
    void setMessageQueue(MessageQueue* queue);

    /**
     * @brief Run the IO context (blocking call)
     *
     * This will process asynchronous operations. Call this in your main loop
     * or use run_one() for non-blocking processing.
     */
    void run();

    /**
     * @brief Process one asynchronous operation (non-blocking)
     *
     * @return Number of handlers executed
     */
    size_t poll();

    /**
     * @brief Get the local endpoint
     *
     * @return asio::ip::udp::endpoint
     */
    asio::ip::udp::endpoint getLocalEndpoint() const;

    /**
     * @brief Network statistics structure
     */
    struct NetworkStats {
        uint64_t bytesSent = 0;
        uint64_t bytesReceived = 0;
        uint64_t packetsSent = 0;
        uint64_t packetsReceived = 0;

        // Per-second rates (updated every second)
        float bytesPerSecondSent = 0.0f;
        float bytesPerSecondReceived = 0.0f;
        float packetsPerSecondSent = 0.0f;
        float packetsPerSecondReceived = 0.0f;
    };

    /**
     * @brief Get current network statistics
     *
     * @return NetworkStats Current statistics
     */
    NetworkStats getStats() const;

    /**
     * @brief Reset statistics counters (keeps per-second rates)
     */
    void resetStats();

private:
    /**
     * @brief Start an asynchronous receive operation
     */
    void startReceive();

    /**
     * @brief Handle received data
     *
     * @param error Error code if any
     * @param bytes_transferred Number of bytes received
     */
    void handleReceive(const asio::error_code& error, size_t bytes_transferred);

    /**
     * @brief Handle sent data
     *
     * @param error Error code if any
     * @param bytes_transferred Number of bytes sent
     */
    void handleSend(const asio::error_code& error, size_t bytes_transferred);

    asio::io_context io_context_;
    asio::ip::udp::socket socket_;
    asio::ip::udp::endpoint remote_endpoint_;
    std::array<char, BUFFER_SIZE> recv_buffer_;
    ReceiveCallback receive_callback_;
    MessageQueue* message_queue_;
    unsigned short port_;

    // Network statistics
    mutable std::mutex stats_mutex_;
    NetworkStats stats_;
    std::chrono::steady_clock::time_point stats_start_time_;
    std::chrono::steady_clock::time_point last_stats_update_;
    uint64_t bytes_sent_since_reset_ = 0;
    uint64_t bytes_received_since_reset_ = 0;
    uint64_t packets_sent_since_reset_ = 0;
    uint64_t packets_received_since_reset_ = 0;
};

} // namespace rtype
