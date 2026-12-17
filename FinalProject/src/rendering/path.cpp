#include "rendering/geometry.hpp"
#include <algorithm>
#include <cmath>

using namespace std;
using namespace cv;

// Centripetal Catmull-Rom keeps the path smooth without large overshoots at unevenly spaced points.
Point2f pathCurve(Point2f p0, Point2f p1, Point2f p2, Point2f p3, float t) {
    float d01 = max(0.0001f, sqrt((float)norm(p1 - p0)));
    float d12 = max(0.0001f, sqrt((float)norm(p2 - p1)));
    float d23 = max(0.0001f, sqrt((float)norm(p3 - p2)));
    float t1 = d01, t2 = t1 + d12, t3 = t2 + d23, u = t1 + t * d12;
    Point2f a = p0 * ((t1 - u) / t1) + p1 * (u / t1);
    Point2f b = p1 * ((t2 - u) / d12) + p2 * ((u - t1) / d12);
    Point2f c = p2 * ((t3 - u) / d23) + p3 * ((u - t2) / d23);
    Point2f d = a * ((t2 - u) / t2) + b * (u / t2);
    Point2f e = b * ((t3 - u) / (t3 - t1)) + c * ((u - t1) / (t3 - t1));
    return d * ((t2 - u) / d12) + e * ((u - t1) / d12);
}

vector<Point2f> smoothPath(vector<Point2f> points) {
    vector<Point2f> smoothed;
    if (points.size() < 2) {
        return smoothed;
    }
    for (int i = 0; i + 1 < (int)points.size(); i++) {
        // at either end we extend the line a bit to get the missing neighbour
        Point2f p0 = i > 0 ? points[i - 1] : points[i] * 2.0f - points[i + 1];
        Point2f p1 = points[i], p2 = points[i + 1];
        Point2f p3 = i + 2 < (int)points.size() ? points[i + 2] : points[i + 1] * 2.0f - points[i];
        int steps = max(4, (int)ceil(norm(p2 - p1)));
        for (int step = 0; step < steps; step++) {
            smoothed.push_back(pathCurve(p0, p1, p2, p3, (float)step / steps));
        }
    }
    smoothed.push_back(points.back());
    return smoothed;
}

// A thin triangle ribbon is more portable than wide GL_LINES in OpenGL core profile.
vector<float> createPathVertices(const MazeLevel& maze, float pathWidth) {
    vector<float> mesh;
    vector<Point2f> line = smoothPath(maze.path);
    if (line.size() < 2 || pathWidth <= 0) {
        return mesh;
    }
    vector<Point2f> left, right;
    for (int i = 0; i < (int)line.size(); i++) {
        Point2f tangent = line[min(i + 1, (int)line.size() - 1)] - line[max(i - 1, 0)];
        float length = (float)norm(tangent);
        Point2f offset = length > 0.0001f ? Point2f(-tangent.y, tangent.x) * (pathWidth / (2.0f * length)) : Point2f(0, 0);
        left.push_back(line[i] + offset);
        right.push_back(line[i] - offset);
    }
    auto vertex = [&](Point2f p) {
        mesh.insert(mesh.end(), {p.x, p.y, -0.12f, 0, 0, -1, 1.0f, 0.0f, 0.5f});
    };
    for (int i = 0; i + 1 < (int)line.size(); i++) {
        vertex(left[i]);
        vertex(right[i]);
        vertex(right[i + 1]);
        vertex(left[i]);
        vertex(right[i + 1]);
        vertex(left[i + 1]);
    }
    return mesh;
}
