#include "tracking/internal.hpp"
#include <opencv2/calib3d.hpp>
#include <opencv2/geometry/3d.hpp>
#include <opencv2/imgproc.hpp>
#include <cmath>

vector<Point2f> projectBoardCorners(TrackingResult result, float width, float height, Mat cameraMatrix) {
    if (!result.found) return {};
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
    if (points.reference.size() < 8) return result;

    TickMeter timer;
    timer.start();
    Mat inlierMask;
    Mat homography = findHomography(points.reference, points.frame, RANSAC, 3.0, inlierMask);
    if (!homography.empty()) result.inliers = countNonZero(inlierMask);
    if (homography.empty() || result.inliers < 8) {timer.stop(); result.geometryMs = timer.getTimeMilli(); return result;}

    vector<Point2f> referenceCorners = {
        {0, 0}, {(float)tracker.referenceSize.width, 0},
        {(float)tracker.referenceSize.width, (float)tracker.referenceSize.height}, {0, (float)tracker.referenceSize.height}
    };
    perspectiveTransform(referenceCorners, result.corners, homography);

    vector<Point3f> objectPoints;
    vector<Point2f> imagePoints;
    for (int i = 0; i < (int)points.reference.size(); i++) {
        if (!inlierMask.at<uchar>(i)) continue;
        Point2f ref = points.reference[i];
        objectPoints.push_back(Point3f(ref.x * tracker.width / tracker.referenceSize.width, ref.y * tracker.height / tracker.referenceSize.height, 0));
        imagePoints.push_back(points.frame[i]);
    }
    result.found = solvePnP(objectPoints, imagePoints, cameraMatrix, Mat(), result.rvec, result.tvec);
    if (result.found && tracker.refinePose) solvePnPRefineLM(objectPoints, imagePoints, cameraMatrix, Mat(), result.rvec, result.tvec);
    if (result.found && (!checkRange(result.rvec) || !checkRange(result.tvec) || result.tvec.at<double>(2) <= 0)) result.found = false;
    if (result.found) {
        vector<Point2f> projected;
        projectPoints(objectPoints, result.rvec, result.tvec, cameraMatrix, Mat(), projected);
        double errorSquared = 0;
        for (int i = 0; i < (int)projected.size(); i++) errorSquared += pow(projected[i].x - imagePoints[i].x, 2) + pow(projected[i].y - imagePoints[i].y, 2);
        result.reprojectionRmse = sqrt(errorSquared / projected.size());
    }
    timer.stop();
    result.geometryMs = timer.getTimeMilli();
    return result;
}
