#include "tracking/internal.hpp"
#include <opencv2/imgproc.hpp>

MatchedPoints matchTargetPoints(TargetTracker& tracker, Mat frame, float frameScale, Rect roi) {
    MatchedPoints points;
    points.roiFraction = (double)roi.area() / frame.size().area();
    Mat gray;
    cvtColor(frame(roi), gray, COLOR_BGR2GRAY);
    if (frameScale != 1.0f) {
        resize(gray, gray, Size(), frameScale, frameScale, frameScale < 1 ? INTER_AREA : INTER_CUBIC);
    }

    vector<KeyPoint> keypoints;
    Mat descriptors;
    TickMeter timer;
    timer.start();
    tracker.frameDetector->detectAndCompute(gray, noArray(), keypoints, descriptors);
    timer.stop();
    points.featuresMs = timer.getTimeMilli();
    if (descriptors.rows < 2) {
        return points;
    }

    vector<vector<DMatch>> matches;
    timer.reset();
    timer.start();
    if (tracker.matcherType == 0) {
        tracker.matcher->knnMatch(tracker.referenceDescriptors, descriptors, matches, 2);
    } else {
        tracker.matcher->knnMatch(descriptors, matches, 2);
    }
    timer.stop();
    points.matchingMs = timer.getTimeMilli();

    // Convert keypoints from the scaled ROI back to full-frame pixels.
    float scaleX = (float)roi.width / gray.cols;
    float scaleY = (float)roi.height / gray.rows;
    for (vector<DMatch>& match : matches) {
        // skip it if the second match is almost as good
        if (match.size() < 2 || match[0].distance >= 0.75f * match[1].distance) {
            continue;
        }
        //Matcher 0 searches the frame. The others search the reference image.
        int referenceIndex = tracker.matcherType == 0 ? match[0].queryIdx : match[0].trainIdx;
        int frameIndex = tracker.matcherType == 0 ? match[0].trainIdx : match[0].queryIdx;
        points.reference.push_back(tracker.referenceKeypoints[referenceIndex].pt);
        Point2f point = keypoints[frameIndex].pt;
        points.frame.push_back(Point2f(roi.x + point.x * scaleX, roi.y + point.y * scaleY));
    }
    points.matches = (int)points.reference.size();
    return points;
}
