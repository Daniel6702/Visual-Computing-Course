#pragma once

#include "app/config.hpp"
#include "game/physics.hpp"
#include <opencv2/core.hpp>

using namespace std;
using namespace cv;

enum GamePhase {
    READY, PLAYING, RESPAWNING, WON
};

struct GameState {
    GamePhase phase = READY;
    Ball ball;
    Matx33d neutralRotation = Matx33d::eye();
    float respawnRemaining = 0;
    float accumulatedTime = 0;
};

GameState startGame(const MazeLevel& maze, Mat rvec);
GameState updateGame(GameState game, const MazeLevel& maze, const AppConfig& config, Mat rvec, float dt, bool poseValid);
string gameTitle(GameState game, bool poseValid);
