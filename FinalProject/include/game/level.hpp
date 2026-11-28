#pragma once

#include <opencv2/core.hpp>
#include <string>
#include <vector>

struct Wall {
    cv::Rect2f rect;
};

struct Hole {
    cv::Point2f center;
    float radius = 0;
};

struct MazeLevel {
    float width = 0, height = 0;
    cv::Point2f start, goal;
    float goalRadius = 0;
    std::vector<Wall> walls;
    std::vector<Hole> holes;
    std::vector<cv::Point2f> path;
};

MazeLevel loadMaze(std::string path, float boardWidth, float boardHeight);
