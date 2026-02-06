/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Server - Pong Game Logic Implementation
*/

#include "ServerCommon.hpp"
#include "ClientManager.hpp"
#include "Protocol.hpp"
#include "UdpServer.hpp"
#include "engine/World.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/components/Paddle.hpp"
#include "engine/components/Ball.hpp"
#include <iostream>
#include <cstdlib>
#include <mutex>
#include <cstring>

using namespace rtype;
using namespace rtype::protocol;

void handlePongInput(uint32_t client_id, uint8_t input_flags, engine::World &world) {
  std::lock_guard<std::mutex> lock(pongMutex);

  if (!pongState.active) {
    return;
  }

  auto &registry = world.getRegistry();

  entt::entity paddleEntity = entt::null;
  if (client_id == pongState.player1ClientId && pongState.paddle1 != entt::null) {
    paddleEntity = pongState.paddle1;
  } else if (client_id == pongState.player2ClientId && pongState.paddle2 != entt::null) {
    paddleEntity = pongState.paddle2;
  }

  if (paddleEntity == entt::null || !registry.valid(paddleEntity)) {
    return;
  }

  auto *vel = registry.try_get<engine::components::Velocity>(paddleEntity);
  auto *pos = registry.try_get<engine::components::Position>(paddleEntity);

  if (!vel || !pos) {
    return;
  }

  vel->vy = 0.0f;
  vel->vx = 0.0f;

  if (input_flags & 1) {
    vel->vy = -PONG_PADDLE_SPEED;
  }
  if (input_flags & 2) {
    vel->vy = PONG_PADDLE_SPEED;
  }

  float minY = 0.0f;
  float maxY = PONG_SCREEN_HEIGHT - PONG_PADDLE_HEIGHT;

  float nextY = pos->y + vel->vy * 0.016f;
  if (nextY < minY) {
    vel->vy = 0.0f;
    pos->y = minY;
  } else if (nextY > maxY) {
    vel->vy = 0.0f;
    pos->y = maxY;
  }
}

void initPongGame(engine::World &world, ClientManager &client_mgr,
                  UdpServer &server, uint32_t &sequence) {
  std::lock_guard<std::mutex> lock(pongMutex);

  auto &registry = world.getRegistry();

  auto clients = client_mgr.getAllClients();
  std::vector<ClientInfo> pongPlayers;
  for (const auto &client : clients) {
    if (client.game_mode == 1) {
      pongPlayers.push_back(client);
    }
  }

  if (pongPlayers.size() < 2) {
    return;
  }

  pongState.player1ClientId = pongPlayers[0].id;
  pongState.player2ClientId = pongPlayers[1].id;

  pongState.paddle1 = registry.create();
  registry.emplace<engine::components::Position>(pongState.paddle1,
    PONG_PADDLE_MARGIN, (PONG_SCREEN_HEIGHT - PONG_PADDLE_HEIGHT) / 2.0f);
  registry.emplace<engine::components::Velocity>(pongState.paddle1, 0.0f, 0.0f);
  registry.emplace<engine::components::Paddle>(pongState.paddle1, PONG_PADDLE_SPEED, 0, 0);

  pongState.paddle2 = registry.create();
  registry.emplace<engine::components::Position>(pongState.paddle2,
    PONG_SCREEN_WIDTH - PONG_PADDLE_MARGIN - PONG_PADDLE_WIDTH,
    (PONG_SCREEN_HEIGHT - PONG_PADDLE_HEIGHT) / 2.0f);
  registry.emplace<engine::components::Velocity>(pongState.paddle2, 0.0f, 0.0f);
  registry.emplace<engine::components::Paddle>(pongState.paddle2, PONG_PADDLE_SPEED, 1, 0);

  pongState.ball = registry.create();
  registry.emplace<engine::components::Position>(pongState.ball,
    PONG_SCREEN_WIDTH / 2.0f - PONG_BALL_SIZE / 2.0f,
    PONG_SCREEN_HEIGHT / 2.0f - PONG_BALL_SIZE / 2.0f);
  float angle = (std::rand() % 2 == 0) ? 0.25f : -0.25f;
  float dirX = (std::rand() % 2 == 0) ? 1.0f : -1.0f;
  registry.emplace<engine::components::Velocity>(pongState.ball,
    dirX * PONG_BALL_SPEED, angle * PONG_BALL_SPEED);
  registry.emplace<engine::components::Ball>(pongState.ball, PONG_BALL_SPEED, true);

  pongState.score1 = 0;
  pongState.score2 = 0;
  pongState.active = true;

  // Broadcast spawn messages for all entities
  Packet spawn_packet(MessageType::SPAWN_ENTITY, sequence++);
  SpawnEntityMessage spawn;

  spawn.entity_id = PONG_PADDLE1_ID;
  spawn.entity_type = 10;
  spawn.pos_x = PONG_PADDLE_MARGIN;
  spawn.pos_y = (PONG_SCREEN_HEIGHT - PONG_PADDLE_HEIGHT) / 2.0f;
  spawn_packet.setPayload(spawn);
  broadcastPacket(server, spawn_packet, client_mgr, 1);

  spawn.entity_id = PONG_PADDLE2_ID;
  spawn.entity_type = 10;
  spawn.pos_x = PONG_SCREEN_WIDTH - PONG_PADDLE_MARGIN - PONG_PADDLE_WIDTH;
  spawn.pos_y = (PONG_SCREEN_HEIGHT - PONG_PADDLE_HEIGHT) / 2.0f;
  spawn_packet.setPayload(spawn);
  broadcastPacket(server, spawn_packet, client_mgr, 1);

  spawn.entity_id = PONG_BALL_ID;
  spawn.entity_type = 11;
  spawn.pos_x = PONG_SCREEN_WIDTH / 2.0f - PONG_BALL_SIZE / 2.0f;
  spawn.pos_y = PONG_SCREEN_HEIGHT / 2.0f - PONG_BALL_SIZE / 2.0f;
  spawn_packet.setPayload(spawn);
  broadcastPacket(server, spawn_packet, client_mgr, 1);
}

void updatePongGame(float deltaTime, engine::World &world,
                    UdpServer &server, ClientManager &client_mgr, uint32_t &sequence) {
  std::lock_guard<std::mutex> lock(pongMutex);

  if (!pongState.active) {
    return;
  }

  auto &registry = world.getRegistry();

  if (pongState.ball == entt::null || !registry.valid(pongState.ball)) {
    return;
  }

  auto *ballPos = registry.try_get<engine::components::Position>(pongState.ball);
  auto *ballVel = registry.try_get<engine::components::Velocity>(pongState.ball);
  auto *ballComp = registry.try_get<engine::components::Ball>(pongState.ball);

  if (!ballPos || !ballVel || !ballComp || !ballComp->active) {
    return;
  }

  ballPos->x += ballVel->vx * deltaTime;
  ballPos->y += ballVel->vy * deltaTime;

  if (ballPos->y <= 0.0f) {
    ballPos->y = 0.0f;
    ballVel->vy = std::abs(ballVel->vy);
  } else if (ballPos->y >= PONG_SCREEN_HEIGHT - PONG_BALL_SIZE) {
    ballPos->y = PONG_SCREEN_HEIGHT - PONG_BALL_SIZE;
    ballVel->vy = -std::abs(ballVel->vy);
  }

  auto *paddle1Pos = (pongState.paddle1 != entt::null && registry.valid(pongState.paddle1))
    ? registry.try_get<engine::components::Position>(pongState.paddle1) : nullptr;
  auto *paddle2Pos = (pongState.paddle2 != entt::null && registry.valid(pongState.paddle2))
    ? registry.try_get<engine::components::Position>(pongState.paddle2) : nullptr;

  // Paddle-ball collision detection
  // Check collision with left paddle (paddle1)
  if (paddle1Pos && ballVel->vx < 0) {
    // Ball moving left, check if it hits paddle1
    float paddleLeft = paddle1Pos->x;
    float paddleRight = paddle1Pos->x + PONG_PADDLE_WIDTH;
    float paddleTop = paddle1Pos->y;
    float paddleBottom = paddle1Pos->y + PONG_PADDLE_HEIGHT;

    float ballLeft = ballPos->x;
    float ballRight = ballPos->x + PONG_BALL_SIZE;
    float ballTop = ballPos->y;
    float ballBottom = ballPos->y + PONG_BALL_SIZE;

    // AABB collision check
    if (ballLeft <= paddleRight && ballRight >= paddleLeft &&
        ballTop <= paddleBottom && ballBottom >= paddleTop) {
      // Collision! Bounce the ball
      ballPos->x = paddleRight;
      ballVel->vx = std::abs(ballVel->vx);

      // Add some angle based on where the ball hit the paddle
      float paddleCenter = paddle1Pos->y + PONG_PADDLE_HEIGHT / 2.0f;
      float ballCenter = ballPos->y + PONG_BALL_SIZE / 2.0f;
      float offset = (ballCenter - paddleCenter) / (PONG_PADDLE_HEIGHT / 2.0f);
      ballVel->vy = offset * PONG_BALL_SPEED * 0.75f;
    }
  }

  // Check collision with right paddle (paddle2)
  if (paddle2Pos && ballVel->vx > 0) {
    // Ball moving right, check if it hits paddle2
    float paddleLeft = paddle2Pos->x;
    float paddleRight = paddle2Pos->x + PONG_PADDLE_WIDTH;
    float paddleTop = paddle2Pos->y;
    float paddleBottom = paddle2Pos->y + PONG_PADDLE_HEIGHT;

    float ballLeft = ballPos->x;
    float ballRight = ballPos->x + PONG_BALL_SIZE;
    float ballTop = ballPos->y;
    float ballBottom = ballPos->y + PONG_BALL_SIZE;

    // AABB collision check
    if (ballLeft <= paddleRight && ballRight >= paddleLeft &&
        ballTop <= paddleBottom && ballBottom >= paddleTop) {
      // Collision! Bounce the ball
      ballPos->x = paddleLeft - PONG_BALL_SIZE;
      ballVel->vx = -std::abs(ballVel->vx);

      // Add some angle based on where the ball hit the paddle
      float paddleCenter = paddle2Pos->y + PONG_PADDLE_HEIGHT / 2.0f;
      float ballCenter = ballPos->y + PONG_BALL_SIZE / 2.0f;
      float offset = (ballCenter - paddleCenter) / (PONG_PADDLE_HEIGHT / 2.0f);
      ballVel->vy = offset * PONG_BALL_SPEED * 0.75f;
    }
  }

  bool scored = false;
  if (ballPos->x < 0) {
    pongState.score2++;
    scored = true;
  } else if (ballPos->x > PONG_SCREEN_WIDTH) {
    pongState.score1++;
    scored = true;
  }

  if (pongState.score1 >= PONG_WIN_SCORE || pongState.score2 >= PONG_WIN_SCORE) {
    uint32_t winnerId = (pongState.score1 >= PONG_WIN_SCORE) ? pongState.player1ClientId : pongState.player2ClientId;

    Packet endPacket(MessageType::PONG_GAME_END, sequence++);
    PongGameEndMessage endMsg;
    endMsg.winner_client_id = winnerId;
    endMsg.your_score = pongState.score1;
    endMsg.opponent_score = pongState.score2;
    endPacket.setPayload(endMsg);

    auto client1 = client_mgr.getClient(pongState.player1ClientId);
    if (client1) {
      sendPacket(server, endPacket, client1->endpoint);
    }

    auto client2 = client_mgr.getClient(pongState.player2ClientId);
    if (client2) {
      sendPacket(server, endPacket, client2->endpoint);
    }

    if (pongState.paddle1 != entt::null && registry.valid(pongState.paddle1)) {
      registry.destroy(pongState.paddle1);
    }
    if (pongState.paddle2 != entt::null && registry.valid(pongState.paddle2)) {
      registry.destroy(pongState.paddle2);
    }
    if (pongState.ball != entt::null && registry.valid(pongState.ball)) {
      registry.destroy(pongState.ball);
    }

    pongState.active = false;
    pongState.paddle1 = entt::null;
    pongState.paddle2 = entt::null;
    pongState.ball = entt::null;
    pongState.score1 = 0;
    pongState.score2 = 0;
    pongState.player1ClientId = 0;
    pongState.player2ClientId = 0;

    return;
  }

  if (scored) {
    Packet scorePacket(MessageType::PONG_SCORE_UPDATE, sequence++);
    PongScoreUpdateMessage scoreMsg;
    scoreMsg.score1 = pongState.score1;
    scoreMsg.score2 = pongState.score2;
    scorePacket.setPayload(scoreMsg);
    broadcastPacket(server, scorePacket, client_mgr, 1);

    ballPos->x = PONG_SCREEN_WIDTH / 2.0f - PONG_BALL_SIZE / 2.0f;
    ballPos->y = PONG_SCREEN_HEIGHT / 2.0f - PONG_BALL_SIZE / 2.0f;
    float angle = ((std::rand() % 100) / 100.0f - 0.5f) * 0.5f;
    float dirX = (ballVel->vx > 0) ? -1.0f : 1.0f;
    ballVel->vx = dirX * PONG_BALL_SPEED;
    ballVel->vy = angle * PONG_BALL_SPEED;
  }
}

void syncPongEntities(UdpServer &server, ClientManager &client_mgr,
                      engine::World &world, uint32_t &sequence) {
  std::lock_guard<std::mutex> lock(pongMutex);

  if (!pongState.active) {
    return;
  }

  auto &registry = world.getRegistry();

  if (pongState.paddle1 != entt::null && registry.valid(pongState.paddle1)) {
    auto *pos = registry.try_get<engine::components::Position>(pongState.paddle1);
    auto *vel = registry.try_get<engine::components::Velocity>(pongState.paddle1);
    if (pos && vel) {
      Packet update(MessageType::UPDATE_ENTITY, sequence++);
      UpdateEntityMessage msg;
      msg.entity_id = PONG_PADDLE1_ID;
      msg.pos_x = pos->x;
      msg.pos_y = pos->y;
      msg.vel_x = vel->vx;
      msg.vel_y = vel->vy;
      msg.state = 0;
      update.setPayload(msg);
      broadcastPacket(server, update, client_mgr, 1);
    }
  }

  if (pongState.paddle2 != entt::null && registry.valid(pongState.paddle2)) {
    auto *pos = registry.try_get<engine::components::Position>(pongState.paddle2);
    auto *vel = registry.try_get<engine::components::Velocity>(pongState.paddle2);
    if (pos && vel) {
      Packet update(MessageType::UPDATE_ENTITY, sequence++);
      UpdateEntityMessage msg;
      msg.entity_id = PONG_PADDLE2_ID;
      msg.pos_x = pos->x;
      msg.pos_y = pos->y;
      msg.vel_x = vel->vx;
      msg.vel_y = vel->vy;
      msg.state = 0;
      update.setPayload(msg);
      broadcastPacket(server, update, client_mgr, 1);
    }
  }

  if (pongState.ball != entt::null && registry.valid(pongState.ball)) {
    auto *pos = registry.try_get<engine::components::Position>(pongState.ball);
    auto *vel = registry.try_get<engine::components::Velocity>(pongState.ball);
    if (pos && vel) {
      Packet update(MessageType::UPDATE_ENTITY, sequence++);
      UpdateEntityMessage msg;
      msg.entity_id = PONG_BALL_ID;
      msg.pos_x = pos->x;
      msg.pos_y = pos->y;
      msg.vel_x = vel->vx;
      msg.vel_y = vel->vy;
      msg.state = (pongState.score1 << 4) | (pongState.score2 & 0x0F);
      update.setPayload(msg);
      broadcastPacket(server, update, client_mgr, 1);
    }
  }
}

