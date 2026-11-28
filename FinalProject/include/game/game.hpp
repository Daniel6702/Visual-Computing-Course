#pragma once

#include "app/config.hpp"
#include "game/physics.hpp"
#include <opencv2/core.hpp>

enum GamePhase {READY, PLAYING, RESPAWNING, WON};

struct GameState {
    GamePhase phase = READY;
    Ball ball;
    cv::Matx33d neutralRotation = cv::Matx33d::eye();
    float respawnRemaining = 0;
    float accumulatedTime = 0;
};

GameState startGame(const MazeLevel& maze, cv::Mat rvec);
GameState updateGame(GameState game, const MazeLevel& maze, const AppConfig& config, cv::Mat rvec, float dt, bool poseValid);
std::string gameTitle(GameState game, bool poseValid);
