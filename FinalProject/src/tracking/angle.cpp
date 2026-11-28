#include "tracking.hpp"
#include <opencv2/calib3d.hpp>
#include <algorithm>
#include <cmath>

//0 degrees: board plane faces the camera; 90 degrees: board is edge-on.
float boardViewingAngle(Mat rvec) {
    if (rvec.empty()) return 0;
    Mat rotation;
    Rodrigues(rvec, rotation);
    double normalZ = std::abs(rotation.at<double>(2, 2));
    return (float)(std::acos(std::clamp(normalZ, 0.0, 1.0)) * 180.0 / CV_PI);
}
