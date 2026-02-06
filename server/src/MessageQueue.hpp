#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>
#include <asio.hpp>

namespace rtype {

/**
 * @brief Structure representing a network message
 */
struct NetworkMessage {
    std::vector<uint8_t> data;  // Binary data
    asio::ip::udp::endpoint sender;
    
    NetworkMessage(const std::vector<uint8_t>& d, const asio::ip::udp::endpoint& s)
        : data(d), sender(s) {}
    
    NetworkMessage(const std::string& str, const asio::ip::udp::endpoint& s)
        : data(str.begin(), str.end()), sender(s) {}
};

/**
 * @brief Thread-safe message queue for network messages
 * 
 * This queue is used to transfer messages from the network thread
 * to the game loop thread in a thread-safe manner.
 */
class MessageQueue {
public:
    /**
     * @brief Push a message to the queue
     * 
     * @param message Message to push
     */
    void push(const NetworkMessage& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(message);
        cv_.notify_one();
    }

    /**
     * @brief Try to pop a message from the queue (non-blocking)
     * 
     * @return std::optional<NetworkMessage> Message if available, nullopt otherwise
     */
    std::optional<NetworkMessage> tryPop() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) {
            return std::nullopt;
        }
        NetworkMessage msg = queue_.front();
        queue_.pop();
        return msg;
    }

    /**
     * @brief Pop a message from the queue (blocking)
     * 
     * @return NetworkMessage The popped message
     */
    NetworkMessage pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return !queue_.empty(); });
        NetworkMessage msg = queue_.front();
        queue_.pop();
        return msg;
    }

    /**
     * @brief Check if the queue is empty
     * 
     * @return true if empty, false otherwise
     */
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

    /**
     * @brief Get the size of the queue
     * 
     * @return size_t Number of messages in the queue
     */
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

    /**
     * @brief Clear all messages from the queue
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        while (!queue_.empty()) {
            queue_.pop();
        }
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::queue<NetworkMessage> queue_;
};

} // namespace rtype
