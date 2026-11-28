#pragma once

#include "game/level.hpp"
#include <vector>

using namespace std;

vector<float> createMazeVertices(const MazeLevel& maze, float wallHeight);
vector<float> createPathVertices(const MazeLevel& maze, float pathWidth);
vector<float> createMarbleVertices(float radius);
