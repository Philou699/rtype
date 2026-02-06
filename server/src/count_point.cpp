/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** CountPoint
*/

#include "count_point.hpp"

CountPoint::CountPoint() : _score(0) {}

CountPoint::~CountPoint() = default;

void CountPoint::addScore(int points) { _score += points; }

int CountPoint::getScore() const { return _score; }

void CountPoint::resetScore() { _score = 0; }
