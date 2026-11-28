#pragma once

#include "game/level.hpp"
#include <vector>

std::vector<float> createMazeVertices(const MazeLevel& maze, float wallHeight);
std::vector<float> createPathVertices(const MazeLevel& maze, float pathWidth);
std::vector<float> createMarbleVertices(float radius);
