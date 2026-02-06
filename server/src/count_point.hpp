/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** CountPoint
*/

#pragma once

class CountPoint {
public:
  CountPoint();
  ~CountPoint();

  void addScore(int points);
  int getScore() const;
  void resetScore();

private:
  int _score;
};
