/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Audio Manager
*/

#pragma once

#include <unordered_map>
#include <string>
#include <memory>
#include <iostream>

namespace client {

    class AudioManager {
    private:
        static std::unique_ptr<AudioManager> _instance;
        
        bool _musicPlaying = false;
        bool _initialized = false;
        std::unordered_map<std::string, bool> _loadedSounds;
        
        float _musicVolume = 75.0f;
        float _soundVolume = 75.0f;
        
        void setMpvVolume(float volume);
        
    public:
        AudioManager() = default;
        ~AudioManager() { shutdown(); }
        
        // Singleton access
        static AudioManager& getInstance();
        
        // Initialize audio system
        bool initialize();
        
        // Music control
        bool loadBackgroundMusic(const std::string& filePath);
        void playBackgroundMusic();
        void stopBackgroundMusic();
        void pauseBackgroundMusic();
        void setMusicVolume(float volume);
        
        // Sound effects
        bool loadSound(const std::string& name, const std::string& filePath);
        void playSound(const std::string& name);
        void setSoundVolume(float volume);
        
        // Volume getters
        float getMusicVolume() const { return _musicVolume; }
        float getSoundVolume() const { return _soundVolume; }
        
        // Cleanup
        void shutdown();
    };

} // namespace client
