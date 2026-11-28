#pragma once

#include "game/level.hpp"
#include <opencv2/core.hpp>

struct Ball {
    cv::Point2f position;
    cv::Vec2f velocity = {0, 0};
};

Ball advanceBall(Ball ball, cv::Vec2f acceleration, const MazeLevel& maze, float radius, float damping, float restitution, float maxSpeed, float dt);
bool ballInHole(Ball ball, const MazeLevel& maze, float radius);
bool ballAtGoal(Ball ball, const MazeLevel& maze, float radius);
