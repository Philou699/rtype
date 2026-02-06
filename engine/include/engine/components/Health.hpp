/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Gameplay components - Background, Player, Enemy, Menu elements
*/

#pragma once

namespace engine::components {
      struct Health {
        private:
            int maxHealth;
            int currentHealth;
        public:
        Health() = default;
        Health(int maxHealth_, int currentHealth_);
    };
}