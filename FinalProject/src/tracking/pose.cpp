#include "tracking/internal.hpp"
#include <opencv2/calib3d.hpp>
#if CV_VERSION_MAJOR >= 5
#include <opencv2/geometry/3d.hpp>
#endif
#include <opencv2/imgproc.hpp>
#include <cmath>
#include <algorithm>

using namespace std;
using namespace cv;

vector<Point2f> projectBoardCorners(TrackingResult result, float width, float height, Mat cameraMatrix) {
    vector<Point3f> objectCorners = {{0, 0, 0}, {width, 0, 0}, {width, height, 0}, {0, height, 0}};
    vector<Point2f> corners;
    projectPoints(objectCorners, result.rvec, result.tvec, cameraMatrix, Mat(), corners);
    return corners;
}

TrackingResult estimateTargetPose(const TargetTracker& tracker, MatchedPoints points, Mat cameraMatrix) {
    TrackingResult result;
    result.matches = points.matches;
    result.roiFraction = points.roiFraction;
    result.featuresMs = points.featuresMs;
    result.matchingMs = points.matchingMs;
    if (points.reference.size() < 8) {
        return result;
    }

    TickMeter timer;
    timer.start();
    Mat inlierMask;
    Mat homography = findHomography(points.reference, points.frame, RANSAC, 3.0, inlierMask);
    if (!homography.empty()) {
        result.inliers = countNonZero(inlierMask);
    }
    if (homography.empty() || result.inliers < 8) {
        timer.stop();
        result.geometryMs = timer.getTimeMilli();
        return result;
    }

    float imageWidth = tracker.referenceSize.width;
    float imageHeight = tracker.referenceSize.height;
    vector<Point2f> referenceCorners = {
        {0, 0}, {imageWidth, 0},
        {imageWidth, imageHeight}, {0, imageHeight}
    };
    perspectiveTransform(referenceCorners, result.corners, homography);

    // Convert the inlier reference pixels to points on the physical board.
    vector<Point3f> objectPoints;
    vector<Point2f> imagePoints;
    for (int i = 0; i < (int)points.reference.size(); i++) {
        if (!inlierMask.at<uchar>(i)) {
            continue;
        }
        Point2f ref = points.reference[i];
        float x = ref.x * tracker.width / imageWidth;
        float y = ref.y * tracker.height / imageHeight;
        objectPoints.push_back(Point3f(x, y, 0));
        imagePoints.push_back(points.frame[i]);
    }
    result.found = solvePnP(objectPoints, imagePoints, cameraMatrix, Mat(), result.rvec, result.tvec);
    if (result.found && tracker.refinePose) {
        solvePnPRefineLM(objectPoints, imagePoints, cameraMatrix, Mat(), result.rvec, result.tvec);
    }
    // Discard invalid poses and poses behind the camera.
    if (result.found && (!checkRange(result.rvec) || !checkRange(result.tvec) || result.tvec.at<double>(2) <= 0)) {
        result.found = false;
    }
    if (result.found) {
        vector<Point2f> projected;
        //See how close the points land to where we actually found them in the frame
        projectPoints(objectPoints, result.rvec, result.tvec, cameraMatrix, Mat(), projected);
        double errorSquared = 0;
        for (int i = 0; i < (int)projected.size(); i++) {
            double dx = projected[i].x - imagePoints[i].x;
            double dy = projected[i].y - imagePoints[i].y;
            errorSquared += dx * dx + dy * dy;
        }
        result.reprojectionRmse = sqrt(errorSquared / projected.size());
    }
    timer.stop();
    result.geometryMs = timer.getTimeMilli();
    return result;
}

float boardViewingAngle(Mat rvec) {
    Mat rotation;
    Rodrigues(rvec, rotation);

    // The Z component of the board normal gives the angle to the camera axis.
    double normalZ = abs(rotation.at<double>(2, 2));
    normalZ = min(normalZ, 1.0); // Avoid rounding errors in acos.
    double angle = acos(normalZ);
    return angle * 180.0 / CV_PI;
}

// Smooth the rotation by applying part of the change from the previous pose.
TrackingResult smoothPose(TrackingResult measured, TrackingResult previous, float alpha) {
    if (!measured.found || !previous.found || alpha >= 1.0f) {
        return measured;
    }

    Mat previousRotation, measuredRotation;
    Rodrigues(previous.rvec, previousRotation);
    Rodrigues(measured.rvec, measuredRotation);
    Mat rotationDifference;
    Rodrigues(previousRotation.t() * measuredRotation, rotationDifference);
    Mat smallRotation;
    Rodrigues(rotationDifference * alpha, smallRotation);

    TrackingResult smoothed = measured;
    Mat smoothedRvec;
    Rodrigues(previousRotation * smallRotation, smoothedRvec);
    smoothed.rvec = smoothedRvec;
    smoothed.tvec = (1.0f - alpha) * previous.tvec + alpha * measured.tvec;
    return smoothed;
}
