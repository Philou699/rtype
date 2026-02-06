#pragma once

#include <map>
#include <mutex>
#include <string>
#include <random>
#include <cstdint>
#include <vector>
#include <optional>
#include <asio.hpp>

namespace rtype {

/**
 * @brief Information about a lobby
 */
struct Lobby {
    uint32_t id;
    std::string name;
    std::string code;  // 5-digit code for private lobbies, empty for public
    bool is_public;
    uint32_t host_client_id;  // Client ID of the host
    std::vector<uint32_t> client_ids;  // All clients in the lobby
    uint8_t max_players;
    std::chrono::steady_clock::time_point created_at;

    Lobby()
        : id(0)
        , is_public(true)
        , host_client_id(0)
        , max_players(4)
        , created_at(std::chrono::steady_clock::now())
    {}

    Lobby(uint32_t lobby_id, const std::string& lobby_name, bool public_lobby, uint32_t host_id)
        : id(lobby_id)
        , name(lobby_name)
        , is_public(public_lobby)
        , host_client_id(host_id)
        , max_players(4)
        , created_at(std::chrono::steady_clock::now())
    {
        client_ids.push_back(host_id);
    }

    size_t getPlayerCount() const {
        return client_ids.size();
    }

    bool isFull() const {
        return client_ids.size() >= max_players;
    }
};

/**
 * @brief Manages game lobbies
 *
 * Thread-safe lobby registry with creation, joining, and listing capabilities.
 */
class LobbyManager {
public:
    explicit LobbyManager() : next_lobby_id_(1) {
        std::cout << "[LobbyManager] Created" << std::endl;
    }

    /**
     * @brief Create a new lobby
     *
     * @param lobby_name Name of the lobby
     * @param is_public Whether the lobby is public (true) or private (false)
     * @param host_client_id Client ID of the host
     * @return std::optional<Lobby> Created lobby if successful
     */
    std::optional<Lobby> createLobby(const std::string& lobby_name, bool is_public, uint32_t host_client_id) {
        std::lock_guard<std::mutex> lock(mutex_);

        // Check if host is already in a lobby
        for (const auto& [id, lobby] : lobbies_) {
            for (uint32_t client_id : lobby.client_ids) {
                if (client_id == host_client_id) {
                    std::cout << "[LobbyManager] Client " << host_client_id
                              << " is already in lobby " << id << std::endl;
                    return std::nullopt;
                }
            }
        }

        uint32_t lobby_id = next_lobby_id_++;
        Lobby lobby(lobby_id, lobby_name, is_public, host_client_id);

        // Generate code for private lobbies
        if (!is_public) {
            lobby.code = generateLobbyCode();
            std::cout << "[LobbyManager] Generated code for private lobby: " << lobby.code << std::endl;
        }

        lobbies_[lobby_id] = lobby;

        std::cout << "[LobbyManager] Created lobby " << lobby_id
                  << " (" << lobby_name << ") - "
                  << (is_public ? "Public" : "Private") << std::endl;

        return lobby;
    }

    /**
     * @brief Join a lobby by ID
     *
     * @param lobby_id Lobby ID
     * @param client_id Client ID joining
     * @return std::optional<Lobby> Lobby if join successful
     */
    std::optional<Lobby> joinLobbyById(uint32_t lobby_id, uint32_t client_id) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = lobbies_.find(lobby_id);
        if (it == lobbies_.end()) {
            std::cout << "[LobbyManager] Lobby " << lobby_id << " not found" << std::endl;
            return std::nullopt;
        }

        Lobby& lobby = it->second;

        // Check if lobby is full
        if (lobby.isFull()) {
            std::cout << "[LobbyManager] Lobby " << lobby_id << " is full" << std::endl;
            return std::nullopt;
        }

        // Check if client is already in a lobby
        for (const auto& [id, l] : lobbies_) {
            for (uint32_t cid : l.client_ids) {
                if (cid == client_id) {
                    std::cout << "[LobbyManager] Client " << client_id
                              << " is already in lobby " << id << std::endl;
                    return std::nullopt;
                }
            }
        }

        lobby.client_ids.push_back(client_id);
        std::cout << "[LobbyManager] Client " << client_id
                  << " joined lobby " << lobby_id << std::endl;

        return lobby;
    }

    /**
     * @brief Join a lobby by code
     *
     * @param code 5-digit lobby code
     * @param client_id Client ID joining
     * @return std::optional<Lobby> Lobby if join successful
     */
    std::optional<Lobby> joinLobbyByCode(const std::string& code, uint32_t client_id) {
        std::lock_guard<std::mutex> lock(mutex_);

        // Find lobby by code
        for (auto& [id, lobby] : lobbies_) {
            if (!lobby.is_public && lobby.code == code) {
                // Check if lobby is full
                if (lobby.isFull()) {
                    std::cout << "[LobbyManager] Lobby " << id << " (code: " << code << ") is full" << std::endl;
                    return std::nullopt;
                }

                // Check if client is already in a lobby
                for (const auto& [lid, l] : lobbies_) {
                    for (uint32_t cid : l.client_ids) {
                        if (cid == client_id) {
                            std::cout << "[LobbyManager] Client " << client_id
                                      << " is already in lobby " << lid << std::endl;
                            return std::nullopt;
                        }
                    }
                }

                lobby.client_ids.push_back(client_id);
                std::cout << "[LobbyManager] Client " << client_id
                          << " joined lobby " << id << " (code: " << code << ")" << std::endl;

                return lobby;
            }
        }

        std::cout << "[LobbyManager] Lobby with code " << code << " not found" << std::endl;
        return std::nullopt;
    }

    /**
     * @brief Get list of public lobbies
     *
     * @return std::vector<Lobby> List of public lobbies
     */
    std::vector<Lobby> getPublicLobbies() const {
        std::lock_guard<std::mutex> lock(mutex_);

        std::vector<Lobby> result;
        for (const auto& [id, lobby] : lobbies_) {
            if (lobby.is_public && !lobby.isFull()) {
                result.push_back(lobby);
            }
        }

        return result;
    }

    /**
     * @brief Get lobby by ID
     *
     * @param lobby_id Lobby ID
     * @return std::optional<Lobby> Lobby if found
     */
    std::optional<Lobby> getLobby(uint32_t lobby_id) const {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = lobbies_.find(lobby_id);
        if (it == lobbies_.end()) {
            return std::nullopt;
        }

        return it->second;
    }

    /**
     * @brief Remove a client from a lobby
     *
     * @param client_id Client ID to remove
     * @return std::optional<uint32_t> Lobby ID if client was removed, nullopt if not found
     */
    std::optional<uint32_t> removeClient(uint32_t client_id) {
        std::lock_guard<std::mutex> lock(mutex_);

        for (auto it = lobbies_.begin(); it != lobbies_.end(); ++it) {
            auto& lobby = it->second;
            auto client_it = std::find(lobby.client_ids.begin(), lobby.client_ids.end(), client_id);

            if (client_it != lobby.client_ids.end()) {
                uint32_t lobby_id = lobby.id;
                lobby.client_ids.erase(client_it);

                std::cout << "[LobbyManager] Removed client " << client_id
                          << " from lobby " << lobby_id << std::endl;

                // If lobby is empty or host left, remove the lobby
                if (lobby.client_ids.empty() || lobby.host_client_id == client_id) {
                    std::cout << "[LobbyManager] Removing empty lobby " << lobby_id << std::endl;
                    lobbies_.erase(it);
                }

                return lobby_id;
            }
        }

        return std::nullopt;
    }

    /**
     * @brief Get lobby ID for a client
     *
     * @param client_id Client ID
     * @return std::optional<uint32_t> Lobby ID if client is in a lobby
     */
    std::optional<uint32_t> getLobbyIdForClient(uint32_t client_id) const {
        std::lock_guard<std::mutex> lock(mutex_);

        for (const auto& [id, lobby] : lobbies_) {
            for (uint32_t cid : lobby.client_ids) {
                if (cid == client_id) {
                    return id;
                }
            }
        }

        return std::nullopt;
    }

private:
    /**
     * @brief Generate a random 5-digit lobby code
     *
     * @return std::string 5-digit code as string
     */
    std::string generateLobbyCode() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        std::uniform_int_distribution<int> dis(10000, 99999);

        return std::to_string(dis(gen));
    }

    mutable std::mutex mutex_;
    std::map<uint32_t, Lobby> lobbies_;
    uint32_t next_lobby_id_;
};

} // namespace rtype

