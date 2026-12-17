#include "tracking/internal.hpp"
#include <opencv2/core.hpp>

TrackingResult trackTarget(TargetTracker& tracker, Mat frame, Mat cameraMatrix, float frameScale) {
    Rect roi = getTrackingROI(tracker, frame.size());
    TrackingResult result;
    int detectorUsed = tracker.detectorType;
    if (tracker.asiftActive) {
        detectorUsed = 1;
    }
    // A bad set of matches can make OpenCV reject the pose estimation.
    try {
        MatchedPoints points = matchTargetPoints(tracker, frame, frameScale, roi);
        result = estimateTargetPose(tracker, points, cameraMatrix);
    } catch (const Exception&) {
        result.roiFraction = (double)roi.area() / frame.size().area();
    }
    result.detectorUsed = detectorUsed;
    if (result.found) {
        tracker.lastCorners = result.corners;
        tracker.roiFailures = 0;
    } else if (tracker.roiFailures < 16) {
        tracker.roiFailures++;
    }

    // Switch the frame detector for the NEXT attempt. Reference descriptors stay cached.
    if (tracker.angleAsift && tracker.detectorType == 2) {
        if (result.found) {
            float angle = boardViewingAngle(result.rvec);
            // give it 5 degrees of leeway so we don't keep switching back and forth
            float threshold = tracker.asiftAngle - (tracker.asiftActive ? 5.0f : 0.0f);
            tracker.asiftActive = angle >= threshold;
        } else if (tracker.roiFailures >= tracker.roiRecoveryFrames) {
            tracker.asiftActive = true;
        }
        tracker.frameDetector = tracker.asiftActive ? tracker.asiftDetector : tracker.siftDetector;
    }
    return result;
}
