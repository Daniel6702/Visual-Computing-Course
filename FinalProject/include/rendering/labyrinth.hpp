#pragma once

#include "app/config.hpp"
#include "game/game.hpp"
#include "game/level.hpp"
#include <glad/gl.h>
#include <opencv2/core.hpp>

using namespace cv;

struct MeshBuffer {
    GLuint vao = 0, vbo = 0;
    GLsizei count = 0;
};

struct LabyrinthRenderer {
    GLuint shader = 0;
    GLint modelLocation = -1, poseLocation = -1, projectionLocation = -1;
    GLint lightLocation = -1, ambientLocation = -1, diffuseLocation = -1;
    MeshBuffer board, marble;
};

LabyrinthRenderer createLabyrinthRenderer(const MazeLevel& maze, const AppConfig& config);
void drawLabyrinth(const LabyrinthRenderer& renderer, const GameState& game, const AppConfig& config, Matx44f pose, Matx44f projection);
void cleanupLabyrinth(const LabyrinthRenderer& renderer);
