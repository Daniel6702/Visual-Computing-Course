#pragma once

#include "tracking.hpp"

struct MatchedPoints {
    vector<Point2f> reference;
    vector<Point2f> frame;
    int matches = 0;
    double roiFraction = 1.0;
    double featuresMs = 0;
    double matchingMs = 0;
};

Rect getTrackingROI(const TargetTracker& tracker, Size size);
MatchedPoints matchTargetPoints(TargetTracker& tracker, Mat frame, float frameScale, Rect roi);
TrackingResult estimateTargetPose(const TargetTracker& tracker, MatchedPoints points, Mat cameraMatrix);
