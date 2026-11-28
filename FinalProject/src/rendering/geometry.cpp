#include "rendering/geometry.hpp"
#include <cmath>

using namespace std;
using namespace cv;

// Each vertex contains position, normal, color (3 floats each).
struct MeshBuilder {
    vector<float> vertices;

    void vertex(Vec3f p, Vec3f normal, Vec3f color) {
        vertices.insert(vertices.end(), {p[0], p[1], p[2], normal[0], normal[1], normal[2], color[0], color[1], color[2]});
    }

    void quad(Vec3f a, Vec3f b, Vec3f c, Vec3f d, Vec3f normal, Vec3f color) {
        vertex(a, normal, color);
        vertex(b, normal, color);
        vertex(c, normal, color);
        vertex(a, normal, color);
        vertex(c, normal, color);
        vertex(d, normal, color);
    }

    void box(Rect2f rect, float height, Vec3f color) {
        float x = rect.x, y = rect.y, X = rect.x + rect.width, Y = rect.y + rect.height;
        float z = -height;
        quad({x,y,z}, {X,y,z}, {X,Y,z}, {x,Y,z}, {0,0,-1}, color); // Top
        quad({x,y,0}, {x,Y,0}, {X,Y,0}, {X,y,0}, {0,0,1}, color); // Bottom
        quad({x,y,0}, {x,y,z}, {x,Y,z}, {x,Y,0}, {-1,0,0}, color);
        quad({X,y,z}, {X,y,0}, {X,Y,0}, {X,Y,z}, {1,0,0}, color);
        quad({x,y,0}, {X,y,0}, {X,y,z}, {x,y,z}, {0,-1,0}, color);
        quad({x,Y,z}, {X,Y,z}, {X,Y,0}, {x,Y,0}, {0,1,0}, color);
    }

    void disk(Point2f center, float radius, float z, Vec3f color) {
        const int segments = 32;
        for (int i = 0; i < segments; i++) {
            float a = 2 * CV_PI * i / segments, b = 2 * CV_PI * (i + 1) / segments;
            vertex({center.x, center.y, z}, {0,0,-1}, color);
            vertex({center.x + radius * cos(a), center.y + radius * sin(a), z}, {0,0,-1}, color);
            vertex({center.x + radius * cos(b), center.y + radius * sin(b), z}, {0,0,-1}, color);
        }
    }
};

vector<float> createMazeVertices(const MazeLevel& maze, float wallHeight) {
    MeshBuilder mesh;
    Vec3f floorColor(0.67f, 0.50f, 0.32f), wallColor(0.38f, 0.24f, 0.13f);
    mesh.quad({0,0,0}, {maze.width,0,0}, {maze.width,maze.height,0}, {0,maze.height,0}, {0,0,-1}, floorColor);
    for (Wall wall : maze.walls) {
        mesh.box(wall.rect, wallHeight, wallColor);
    }
    for (Hole hole : maze.holes) {
        mesh.disk(hole.center, hole.radius + 0.35f, -0.30f, {0.21f, 0.14f, 0.09f}); // Rim
        mesh.disk(hole.center, hole.radius, -0.40f, {0.015f, 0.018f, 0.023f}); // Dark opening
    }
    mesh.disk(maze.goal, maze.goalRadius + 0.8f, -0.48f, {0.03f, 0.20f, 0.09f});
    mesh.disk(maze.goal, maze.goalRadius, -0.55f, {0.08f, 0.78f, 0.24f});
    return mesh.vertices;
}
