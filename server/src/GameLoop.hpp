#pragma once

#include <chrono>
#include <functional>
#include <iostream>
#include <atomic>

namespace rtype {

/**
 * @brief Game loop with fixed tick rate
 * 
 * This class implements a game loop that runs at a fixed tick rate (e.g., 60 ticks/sec)
 * and calculates delta time between frames.
 */
class GameLoop {
public:
    using UpdateCallback = std::function<void(float deltaTime)>;
    using Clock = std::chrono::high_resolution_clock;
    using TimePoint = std::chrono::time_point<Clock>;
    using Duration = std::chrono::duration<float>;

    /**
     * @brief Construct a new Game Loop
     * 
     * @param tickRate Target tick rate in ticks per second (default: 60)
     */
    explicit GameLoop(int tickRate = 60)
        : tick_rate_(tickRate)
        , target_frame_time_(1.0f / tickRate)
        , running_(false)
        , tick_count_(0)
    {
        std::cout << "[GameLoop] Created with tick rate: " << tickRate << " ticks/sec" << std::endl;
        std::cout << "[GameLoop] Target frame time: " << target_frame_time_ << " seconds" << std::endl;
    }

    /**
     * @brief Set the update callback function
     * 
     * @param callback Function to call on each tick
     */
    void setUpdateCallback(UpdateCallback callback) {
        update_callback_ = std::move(callback);
    }

    /**
     * @brief Start the game loop
     */
    void start() {
        running_ = true;
        last_time_ = Clock::now();
        accumulator_ = 0.0f;
        tick_count_ = 0;
        
        std::cout << "[GameLoop] Started" << std::endl;
    }

    /**
     * @brief Stop the game loop
     */
    void stop() {
        running_ = false;
        std::cout << "[GameLoop] Stopped after " << tick_count_ << " ticks" << std::endl;
    }

    /**
     * @brief Check if the loop is running
     * 
     * @return true if running, false otherwise
     */
    bool isRunning() const {
        return running_;
    }

    /**
     * @brief Execute one iteration of the game loop
     * 
     * This method should be called repeatedly in the main loop.
     * It handles timing and calls the update callback when necessary.
     */
    void tick() {
        if (!running_) {
            return;
        }

        // Calculate delta time
        TimePoint current_time = Clock::now();
        Duration frame_time = current_time - last_time_;
        last_time_ = current_time;

        float delta_time = frame_time.count();
        
        // Clamp delta time to avoid spiral of death
        if (delta_time > 0.25f) {
            delta_time = 0.25f;
        }

        accumulator_ += delta_time;

        // Fixed time step updates
        while (accumulator_ >= target_frame_time_) {
            if (update_callback_) {
                update_callback_(target_frame_time_);
            }
            
            accumulator_ -= target_frame_time_;
            tick_count_++;
            
            // Update FPS counter every second
            updateFPS(delta_time);
        }
    }

    /**
     * @brief Get the current tick count
     * 
     * @return uint64_t Number of ticks executed
     */
    uint64_t getTickCount() const {
        return tick_count_;
    }

    /**
     * @brief Get the current FPS
     * 
     * @return float Current frames per second
     */
    float getFPS() const {
        return current_fps_;
    }

    /**
     * @brief Get the target tick rate
     * 
     * @return int Target ticks per second
     */
    int getTickRate() const {
        return tick_rate_;
    }

private:
    void updateFPS(float delta_time) {
        fps_accumulator_ += delta_time;
        fps_frame_count_++;
        
        if (fps_accumulator_ >= 1.0f) {
            current_fps_ = fps_frame_count_ / fps_accumulator_;
            fps_accumulator_ = 0.0f;
            fps_frame_count_ = 0;
        }
    }

    int tick_rate_;
    float target_frame_time_;
    std::atomic<bool> running_;
    uint64_t tick_count_;
    
    TimePoint last_time_;
    float accumulator_;
    
    // FPS tracking
    float fps_accumulator_ = 0.0f;
    int fps_frame_count_ = 0;
    float current_fps_ = 0.0f;
    
    UpdateCallback update_callback_;
};

} // namespace rtype
