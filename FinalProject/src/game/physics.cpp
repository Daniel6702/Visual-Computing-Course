#include "game/physics.hpp"
#include <algorithm>
#include <cmath>

using namespace std;
using namespace cv;

Ball resolveWall(Ball ball, Rect2f wall, float radius, float restitution) {
    float closestX = clamp(ball.position.x, wall.x, wall.x + wall.width);
    float closestY = clamp(ball.position.y, wall.y, wall.y + wall.height);
    Vec2f difference(ball.position.x - closestX, ball.position.y - closestY);
    float distance = sqrt(difference.dot(difference));
    if (distance >= radius) {
        return ball;
    }

    Vec2f normal;
    float penetration = radius - distance;
    if (distance > 0.00001f) {
        normal = difference / distance;
    } else {
        // When the ball's center is inside a wall, push it toward the nearest side.
        float left = ball.position.x - wall.x, right = wall.x + wall.width - ball.position.x;
        float top = ball.position.y - wall.y, bottom = wall.y + wall.height - ball.position.y;
        float nearest = min({left, right, top, bottom});
        if (nearest == left) {
            normal = Vec2f(-1, 0);
        } else if (nearest == right) {
            normal = Vec2f(1, 0);
        } else if (nearest == top) {
            normal = Vec2f(0, -1);
        } else {
            normal = Vec2f(0, 1);
        }
        penetration = radius + nearest;
    }
    ball.position += Point2f(normal[0] * penetration, normal[1] * penetration);
    float inwardSpeed = ball.velocity.dot(normal);
    // If the ball is already moving away, pushing it out is enough.
    if (inwardSpeed < 0) {
        ball.velocity -= (1 + restitution) * inwardSpeed * normal;
    }
    return ball;
}

Ball advanceBall(Ball ball, Vec2f acceleration, const MazeLevel& maze, float radius, float damping, float restitution, float maxSpeed, float dt) {
    // Integrate the acceleration and apply friction before moving the ball.
    ball.velocity = (ball.velocity + acceleration * dt) * exp(-damping * dt);
    float speed = sqrt(ball.velocity.dot(ball.velocity));
    if (speed > maxSpeed) {
        ball.velocity *= maxSpeed / speed;
    }
    ball.position += Point2f(ball.velocity[0] * dt, ball.velocity[1] * dt);
    for (Wall wall : maze.walls) {
        ball = resolveWall(ball, wall.rect, radius, restitution);
    }
    ball.position.x = clamp(ball.position.x, radius, maze.width - radius);
    ball.position.y = clamp(ball.position.y, radius, maze.height - radius);
    return ball;
}

bool ballInHole(Ball ball, const MazeLevel& maze, float radius) {
    for (Hole hole : maze.holes) {
        float distance = norm(ball.position - hole.center);
        //just clipping the edge of a hole is fine
        if (distance < hole.radius - radius * 0.35f) {
            return true;
        }
    }
    return false;
}

bool ballAtGoal(Ball ball, const MazeLevel& maze, float radius) {
    return norm(ball.position - maze.goal) < max(maze.goalRadius, radius);
}
