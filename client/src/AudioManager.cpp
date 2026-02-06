/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Audio Manager Implementation
*/

#include "client/AudioManager.hpp"
#include <iostream>
#include <cstdlib>
#include <thread>
#include <chrono>
#include <filesystem>

namespace client {

    std::unique_ptr<AudioManager> AudioManager::_instance = nullptr;

    AudioManager& AudioManager::getInstance() {
        if (!_instance) {
            _instance = std::make_unique<AudioManager>();
        }
        return *_instance;
    }

    bool AudioManager::initialize() {
        if (_initialized) {
            return true;
        }
        
        std::string basePath = "assets/sound/";
        std::vector<std::string> requiredFiles = {"click.wav", "select.wav", "soundtrack.mp3"};
        
        bool allFilesExist = true;
        for (const auto& file : requiredFiles) {
            if (!std::filesystem::exists(basePath + file)) {
                allFilesExist = false;
            }
        }
        
        if (allFilesExist) {
            loadSound("click", "assets/sound/click.wav");
            loadSound("select", "assets/sound/select.wav");
            
            if (loadBackgroundMusic("assets/sound/soundtrack.mp3")) {
                playBackgroundMusic();
            }
        }
        
        _initialized = true;
        return true;
    }

    bool AudioManager::loadBackgroundMusic(const std::string& filePath) {
        return std::filesystem::exists(filePath);
    }

    void AudioManager::playBackgroundMusic() {
        if (!_musicPlaying && std::filesystem::exists("assets/sound/soundtrack.mp3")) {
            std::string command = "nohup mpv --loop --volume=" + std::to_string((int)_musicVolume) + 
                                  " --no-video --no-terminal --no-osc --no-input-default-bindings" +
                                  " --input-ipc-server=/tmp/mpv-socket-rtype" +
                                  " assets/sound/soundtrack.mp3 >/dev/null 2>&1 &";
            std::system(command.c_str());
            _musicPlaying = true;
        }
    }

    void AudioManager::stopBackgroundMusic() {
        if (_musicPlaying) {
            std::system("pkill -f 'mpv.*soundtrack.mp3' 2>/dev/null");
            std::system("rm -f /tmp/mpv-socket-rtype 2>/dev/null");
            _musicPlaying = false;
        }
    }

    void AudioManager::pauseBackgroundMusic() {
        stopBackgroundMusic();
    }

    void AudioManager::setMusicVolume(float volume) {
        _musicVolume = std::max(0.0f, std::min(100.0f, volume));
        
        if (_musicPlaying) {
            setMpvVolume(_musicVolume);
        }
    }

    void AudioManager::setMpvVolume(float volume) {
        if (std::filesystem::exists("/tmp/mpv-socket-rtype")) {
            std::string command = "echo '{\"command\": [\"set_property\", \"volume\", " + 
                                  std::to_string((int)volume) + "]}' | socat - /tmp/mpv-socket-rtype 2>/dev/null";
            std::system(command.c_str());
        }
    }

    bool AudioManager::loadSound(const std::string& name, const std::string& filePath) {
        bool exists = std::filesystem::exists(filePath);
        _loadedSounds[name] = exists;
        return exists;
    }

    void AudioManager::playSound(const std::string& name) {
        auto it = _loadedSounds.find(name);
        if (it != _loadedSounds.end() && it->second) {
            std::string command;
            if (name == "click" && std::filesystem::exists("assets/sound/click.wav")) {
                command = "paplay --volume=" + std::to_string((int)(_soundVolume * 655.35f)) + 
                         " assets/sound/click.wav 2>/dev/null &";
            } else if (name == "select" && std::filesystem::exists("assets/sound/select.wav")) {
                command = "paplay --volume=" + std::to_string((int)(_soundVolume * 655.35f)) + 
                         " assets/sound/select.wav 2>/dev/null &";
            } else if (name == "pew" && std::filesystem::exists("assets/sound/pew.wav")) {
                command = "paplay --volume=" + std::to_string((int)(_soundVolume * 655.35f * 1.5f)) + 
                         " assets/sound/pew.wav 2>/dev/null &";
            } else if (name == "pixel_explosion" && std::filesystem::exists("assets/sound/pixel-explosion.mp3")) {
                command = "mpv --volume=" + std::to_string((int)(_soundVolume * 1.5f)) + 
                         " --no-video --no-terminal assets/sound/pixel-explosion.mp3 2>/dev/null &";
            } else if (name == "destroy" && std::filesystem::exists("assets/sound/destroy.wav")) {
                command = "paplay --volume=" + std::to_string((int)(_soundVolume * 655.35f * 1.5f)) + 
                         " assets/sound/destroy.wav 2>/dev/null &";
            } else if (name == "boom" && std::filesystem::exists("assets/sound/boom.mp3")) {
                command = "mpv --volume=" + std::to_string((int)(_soundVolume * 1.5f)) + 
                         " --no-video --no-terminal assets/sound/boom.mp3 2>/dev/null &";
            }
            
            if (!command.empty()) {
                std::system(command.c_str());
            }
        }
    }

    void AudioManager::setSoundVolume(float volume) {
        _soundVolume = std::max(0.0f, std::min(100.0f, volume));
    }

    void AudioManager::shutdown() {
        stopBackgroundMusic();
        _loadedSounds.clear();
    }

} // namespace client
