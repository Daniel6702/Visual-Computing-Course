#pragma once

#include <opencv2/core.hpp>
#include <string>
#include <vector>

using namespace std;
using namespace cv;

struct Wall {
    Rect2f rect;
};

struct Hole {
    Point2f center;
    float radius = 0;
};

struct MazeLevel {
    float width = 0, height = 0;
    Point2f start, goal;
    float goalRadius = 0;
    vector<Wall> walls;
    vector<Hole> holes;
    vector<Point2f> path;
};

MazeLevel loadMaze(string path, float boardWidth, float boardHeight);
