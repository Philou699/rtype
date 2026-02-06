/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** PlayerColor component - Stores player ship color selection
*/

#pragma once

#include <cstdint>
#include <string>
#include <array>

namespace engine::components {

    /**
     * @brief Player color component - stores the selected ship color
     * 
     * Each player can choose a unique color from the sprite sheet.
     * Colors are arranged vertically in r-typesheet42.gif (5 colors, top to bottom)
     */
    struct PlayerColor {
        /**
         * @brief Color index (0-4)
         * 0 = Blue Diamond (Bleu diamant)
         * 1 = Purple Crystal (Violet cristaux)
         * 2 = Green Emerald (Vert émeraude)
         * 3 = Red Ruby (Rouge ruby)
         * 4 = Blue Sapphire (Bleu saphir)
         */
        uint8_t colorIndex = 0;

        /**
         * @brief Color names for display
         */
        static constexpr std::array<const char*, 5> COLOR_NAMES = {
            "Blue Diamond",
            "Purple Crystal",
            "Green Emerald",
            "Red Ruby",
            "Blue Sapphire"
        };

        /**
         * @brief Default constructor
         */
        PlayerColor() = default;

        /**
         * @brief Constructor with color index
         * @param index Color index (0-4)
         */
        explicit PlayerColor(uint8_t index) : colorIndex(index % 5) {}

        /**
         * @brief Get the color name
         * @return Color name string
         */
        const char* getColorName() const {
            return COLOR_NAMES[colorIndex];
        }

        /**
         * @brief Check if color index is valid
         * @return true if valid (0-4)
         */
        bool isValid() const {
            return colorIndex < 5;
        }
    };

} // namespace engine::components
