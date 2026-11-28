#include "rendering/geometry.hpp"
#include <opencv2/core.hpp>
#include <cmath>

using namespace std;
using namespace cv;

vector<float> createMarbleVertices(float radius) {
    vector<float> mesh;
    // Split the sphere into latitude and longitude strips.
    const int slices = 20, stacks = 12;
    Vec3f color(0.74f, 0.81f, 0.91f);
    auto point = [](float longitude, float latitude) {
        return Vec3f(cos(latitude) * cos(longitude), cos(latitude) * sin(longitude), sin(latitude));
    };
    auto append = [&](Vec3f normal) {
        Vec3f p = normal * radius;
        mesh.insert(mesh.end(), {p[0],p[1],p[2], normal[0],normal[1],normal[2], color[0],color[1],color[2]});
    };
    for (int j = 0; j < stacks; j++) {
        float a = -CV_PI / 2 + CV_PI * j / stacks;
        float b = -CV_PI / 2 + CV_PI * (j + 1) / stacks;
        for (int i = 0; i < slices; i++) {
            float left = 2 * CV_PI * i / slices, right = 2 * CV_PI * (i + 1) / slices;
            Vec3f p0 = point(left, a), p1 = point(right, a), p2 = point(right, b), p3 = point(left, b);
            append(p0);
            append(p1);
            append(p2);
            append(p0);
            append(p2);
            append(p3);
        }
    }
    return mesh;
}
