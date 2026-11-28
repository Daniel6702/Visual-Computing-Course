#pragma once

#include <opencv2/core.hpp>
#if CV_VERSION_MAJOR >= 5
#include <opencv2/features.hpp>
#else
#include <opencv2/features2d.hpp>
#endif
#include <opencv2/flann.hpp>
#include <vector>
#include "app/config.hpp"

using namespace std;
using namespace cv;

struct TargetTracker {
    Ptr<Feature2D> frameDetector;
    Ptr<Feature2D> siftDetector;
    Ptr<Feature2D> asiftDetector;
    int detectorType = 2;
    int refinePose = 0;
    int angleAsift = 0;
    float asiftAngle = 75.0f;
    bool asiftActive = false;
    vector<KeyPoint> referenceKeypoints;
    Mat referenceDescriptors;
    Ptr<DescriptorMatcher> matcher;
    int matcherType = 0;
    Size referenceSize;
    int useROI = 0;
    float roiMargin = 0.20f;
    int roiRecoveryFrames = 3;
    int roiFailures = 0;
    vector<Point2f> lastCorners;
    float width = 0;
    float height = 0;
};

struct TrackingResult {
    bool found = false;
    Mat rvec;
    Mat tvec;
    vector<Point2f> corners;
    int inliers = 0;
    int matches = 0;
    int detectorUsed = 0; // 0 SIFT, 1 full ASIFT, 2 reference-only ASIFT
    double roiFraction = 1.0;
    double featuresMs = 0;
    double matchingMs = 0;
    double geometryMs = 0;
    double reprojectionRmse = -1; // PnP reprojection RMSE on RANSAC inlier correspondences, full-frame pixels
};

TargetTracker createTracker(Mat reference, AppConfig config);
TrackingResult trackTarget(TargetTracker& tracker, Mat frame, Mat cameraMatrix, float frameScale);
TrackingResult smoothPose(TrackingResult measured, TrackingResult previous, float alpha);
float boardViewingAngle(Mat rvec);
vector<Point2f> projectBoardCorners(TrackingResult result, float boardWidth, float boardHeight, Mat cameraMatrix);
