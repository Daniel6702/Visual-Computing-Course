#include "game/game.hpp"
#include <opencv2/calib3d.hpp>
#include <algorithm>
#include <cmath>

using namespace std;
using namespace cv;

Matx33d rotationMatrix(Mat rvec) {
    Mat rotation;
    Rodrigues(rvec, rotation);
    Matx33d result;
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            result(row, col) = rotation.at<double>(row, col);
        }
    }
    return result;
}

GameState startGame(const MazeLevel& maze, Mat rvec) {
    GameState game;
    game.phase = PLAYING;
    game.ball.position = maze.start;
    //Whatever angle we start at counts as level
    game.neutralRotation = rotationMatrix(rvec);
    return game;
}

Vec2f boardAcceleration(Matx33d neutral, Mat rvec, float gravity) {
    Vec3d down = neutral * Vec3d(0, 0, 1); // Neutral board normal acts as the virtual vertical.
    Vec3d local = rotationMatrix(rvec).t() * down;
    return Vec2f(local[0] * gravity, local[1] * gravity);
}

GameState updateGame(GameState game, const MazeLevel& maze, const AppConfig& config, Mat rvec, float dt, bool poseValid) {
    dt = clamp(dt, 0.0f, 0.10f);
    if (game.phase == RESPAWNING) {
        game.respawnRemaining -= dt;
        if (game.respawnRemaining <= 0) {
            game.respawnRemaining = 0;
            game.phase = PLAYING;
        }
        return game;
    }
    if (game.phase != PLAYING || !poseValid) {
        return game;
    }

    Vec2f acceleration = boardAcceleration(game.neutralRotation, rvec, config.ballGravity);
    // Use fixed physics steps so the game is independent of the rendering speed.
    float step = 1.0f / config.physicsHz;
    // limit how much time we try to catch up on after a slow frame
    game.accumulatedTime = min(game.accumulatedTime + dt, 0.10f);
    while (game.accumulatedTime >= step) {
        game.ball = advanceBall(game.ball, acceleration, maze, config.ballRadius, config.ballDamping, config.wallBounce, config.maxBallSpeed, step);
        game.accumulatedTime -= step;
        if (ballInHole(game.ball, maze, config.ballRadius)) {
            game.phase = RESPAWNING;
            game.ball = Ball{maze.start, {0, 0}};
            game.respawnRemaining = config.respawnSeconds;
            game.accumulatedTime = 0;
            break;
        }
        if (ballAtGoal(game.ball, maze, config.ballRadius)) {
            game.phase = WON;
            game.ball.velocity = {0, 0};
            game.accumulatedTime = 0;
            break;
        }
    }
    return game;
}

string gameTitle(GameState game, bool poseValid) {
    if (!poseValid) {
        return "AR Labyrinth | Tracking lost - game paused";
    }
    if (game.phase == READY) {
        return "AR Labyrinth | SPACE to start | R to record";
    }
    if (game.phase == PLAYING) {
        return "AR Labyrinth | Tilt the board | BACKSPACE to reset";
    }
    if (game.phase == WON) {
        return "AR Labyrinth | You won! SPACE to play again";
    }
    return "AR Labyrinth | Respawn in " + to_string((int)ceil(game.respawnRemaining)) + "...";
}
