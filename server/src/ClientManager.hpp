#pragma once

#include <map>
#include <mutex>
#include <string>
#include <chrono>
#include <optional>
#include <asio.hpp>
#include <iostream>
#include "engine/Entity.hpp"

namespace rtype {

/**
 * @brief Information about a connected client
 */
struct ClientInfo {
    uint32_t id;
    asio::ip::udp::endpoint endpoint;
    std::string player_name;
    std::chrono::steady_clock::time_point last_heartbeat;
    engine::Entity entity_id;  // Associated game entity
    bool connected;
    bool ready;
    uint8_t color_index;  // Player ship color (0-4), 255 = not selected
    uint8_t game_mode;    // 0 = R-Type, 1 = Pong

    ClientInfo()
        : id(0)
        , entity_id(entt::null)
        , connected(false)
        , ready(false)
        , color_index(255)  // Not selected
        , game_mode(0)      // Default R-Type
        , last_heartbeat(std::chrono::steady_clock::now())
    {}

    ClientInfo(uint32_t client_id, const asio::ip::udp::endpoint& ep, const std::string& name, uint8_t mode)
        : id(client_id)
        , endpoint(ep)
        , player_name(name)
        , last_heartbeat(std::chrono::steady_clock::now())
        , entity_id(entt::null)
        , connected(true)
        , ready(false)
        , color_index(255)  // Not selected
        , game_mode(mode)
    {}
};

/**
 * @brief Manages connected clients
 *
 * Thread-safe client registry with connection/disconnection handling
 * and heartbeat timeout detection.
 */
class ClientManager {
public:
    static constexpr int DEFAULT_TIMEOUT_SECONDS = 10;

    explicit ClientManager(int timeout_seconds = DEFAULT_TIMEOUT_SECONDS)
        : next_client_id_(1)
        , timeout_seconds_(timeout_seconds)
    {
        std::cout << "[ClientManager] Created with timeout: " << timeout_seconds << "s" << std::endl;
    }

    /**
     * @brief Add a new client
     *
     * @param endpoint Client's network endpoint
     * @param player_name Player's name
     * @param game_mode Game mode (0=R-Type, 1=Pong)
     * @return uint32_t Assigned client ID
     */
    uint32_t addClient(const asio::ip::udp::endpoint& endpoint, const std::string& player_name, uint8_t game_mode) {
        std::lock_guard<std::mutex> lock(mutex_);

        // Check if client already exists (by endpoint)
        for (const auto& [id, client] : clients_) {
            if (client.endpoint == endpoint) {
                std::cout << "[ClientManager] Client already exists: " << id
                          << " (" << player_name << ")" << std::endl;
                // Update game mode if they reconnect
                 clients_[id].game_mode = game_mode;
                return id;
            }
        }

        uint32_t client_id = next_client_id_++;
        clients_[client_id] = ClientInfo(client_id, endpoint, player_name, game_mode);

        std::cout << "[ClientManager] Added client " << client_id
                  << " (" << player_name << ") mode=" << (int)game_mode << " from " << endpoint << std::endl;

        return client_id;
    }

    /**
     * @brief Remove a client
     *
     * @param client_id Client ID to remove
     * @return true if client was removed, false if not found
     */
    bool removeClient(uint32_t client_id) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = clients_.find(client_id);
        if (it == clients_.end()) {
            return false;
        }

        std::cout << "[ClientManager] Removed client " << client_id
                  << " (" << it->second.player_name << ")" << std::endl;

        clients_.erase(it);
        return true;
    }

    /**
     * @brief Update client's last heartbeat timestamp
     *
     * @param client_id Client ID
     * @return true if updated, false if client not found
     */
    bool updateHeartbeat(uint32_t client_id) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = clients_.find(client_id);
        if (it == clients_.end()) {
            return false;
        }

        it->second.last_heartbeat = std::chrono::steady_clock::now();
        return true;
    }

    /**
     * @brief Check for timed out clients
     *
     * @return std::vector<ClientInfo> List of timed out clients
     */
    std::vector<ClientInfo> checkTimeouts() {
        std::lock_guard<std::mutex> lock(mutex_);

        std::vector<ClientInfo> timed_out;
        auto now = std::chrono::steady_clock::now();

        for (auto it = clients_.begin(); it != clients_.end();) {
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                now - it->second.last_heartbeat
            ).count();

            if (elapsed > timeout_seconds_) {
                std::cout << "[ClientManager] Client " << it->first
                          << " (" << it->second.player_name << ") timed out ("
                          << elapsed << "s)" << std::endl;

                timed_out.push_back(it->second);
                it = clients_.erase(it);
            } else {
                ++it;
            }
        }

        return timed_out;
    }

    /**
     * @brief Get client information
     *
     * @param client_id Client ID
     * @return std::optional<ClientInfo> Client info if found
     */
    std::optional<ClientInfo> getClient(uint32_t client_id) const {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = clients_.find(client_id);
        if (it == clients_.end()) {
            return std::nullopt;
        }

        return it->second;
    }

    /**
     * @brief Get client ID by endpoint
     *
     * @param endpoint Client's endpoint
     * @return std::optional<uint32_t> Client ID if found
     */
    std::optional<uint32_t> getClientIdByEndpoint(const asio::ip::udp::endpoint& endpoint) const {
        std::lock_guard<std::mutex> lock(mutex_);

        for (const auto& [id, client] : clients_) {
            if (client.endpoint == endpoint) {
                return id;
            }
        }

        return std::nullopt;
    }

    /**
     * @brief Get all connected clients
     *
     * @return std::vector<ClientInfo> List of all clients
     */
    std::vector<ClientInfo> getAllClients() const {
        std::lock_guard<std::mutex> lock(mutex_);

        std::vector<ClientInfo> result;
        result.reserve(clients_.size());

        for (const auto& [id, client] : clients_) {
            result.push_back(client);
        }

        return result;
    }

    /**
     * @brief Get number of connected clients
     *
     * @return size_t Number of clients
     */
    size_t getClientCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return clients_.size();
    }

    /**
     * @brief Set entity ID for a client
     *
     * @param client_id Client ID
     * @param entity_id Entity ID to associate
     * @return true if set, false if client not found
     */
    bool setEntityId(uint32_t client_id, engine::Entity entity_id) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = clients_.find(client_id);
        if (it == clients_.end()) {
            return false;
        }

        it->second.entity_id = entity_id;
        return true;
    }

    /**
     * @brief Set ready state for a client
     *
     * @param client_id Client ID
     * @param ready Ready state
     * @return true if set, false if client not found
     */
    bool setReady(uint32_t client_id, bool ready) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = clients_.find(client_id);
        if (it == clients_.end()) {
            return false;
        }

        it->second.ready = ready;
        return true;
    }

    /**
     * @brief Check if all connected clients in a specific game mode are ready
     *
     * @param game_mode Game mode to check
     * @return true if everyone in that mode is ready (and for Pong mode, at least 2 players)
     */
    bool isEveryoneReady(uint8_t game_mode) const {
        std::lock_guard<std::mutex> lock(mutex_);

        if (clients_.empty()) {
            return false;
        }

        int playersInMode = 0;
        for (const auto& [id, client] : clients_) {
            if (client.game_mode == game_mode) {
                playersInMode++;
                if (!client.ready) {
                    return false;
                }
            }
        }

        // For Pong mode (1), require at least 2 players
        if (game_mode == 1 && playersInMode < 2) {
            return false;
        }

        return playersInMode > 0;
    }

    /**
     * @brief Set player color if not already taken
     *
     * @param client_id Client ID
     * @param color_index Color index (0-4)
     * @return true if color assigned, false if already taken or client not found
     */
    bool setPlayerColor(uint32_t client_id, uint8_t color_index) {
        std::lock_guard<std::mutex> lock(mutex_);

        // Validate client exists
        auto it = clients_.find(client_id);
        if (it == clients_.end()) {
            return false;
        }

        // Check if color is already taken by another player
        for (const auto& [id, client] : clients_) {
            if (id != client_id && client.color_index == color_index) {
                std::cout << "[ClientManager] Color " << (int)color_index 
                          << " already taken by client " << id << std::endl;
                return false;
            }
        }

        // Assign color
        it->second.color_index = color_index;
        std::cout << "[ClientManager] Assigned color " << (int)color_index 
                  << " to client " << client_id << std::endl;
        return true;
    }

    /**
     * @brief Get player color
     *
     * @param client_id Client ID
     * @return Color index (0-4), or 255 if not set/not found
     */
    uint8_t getPlayerColor(uint32_t client_id) const {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = clients_.find(client_id);
        if (it == clients_.end()) {
            return 255;
        }

        return it->second.color_index;
    }

private:
    mutable std::mutex mutex_;
    std::map<uint32_t, ClientInfo> clients_;
    uint32_t next_client_id_;
    int timeout_seconds_;
};

} // namespace rtype
