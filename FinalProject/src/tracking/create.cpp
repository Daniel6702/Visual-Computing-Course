#include "tracking.hpp"
#include <opencv2/imgproc.hpp>

TargetTracker createTracker(Mat reference, float width, int detectorType, int numFeatures, float referenceScale, int matcherType, int flannTrees, int flannChecks, int useROI, float roiMargin, int roiRecoveryFrames, int refinePose, int angleAsift, float asiftAngle) {
    TargetTracker tracker;
    tracker.matcherType = matcherType;
    tracker.detectorType = detectorType;
    tracker.refinePose = refinePose;
    tracker.angleAsift = angleAsift;
    tracker.asiftAngle = asiftAngle;
    tracker.useROI = useROI;
    tracker.roiMargin = roiMargin;
    tracker.roiRecoveryFrames = roiRecoveryFrames;
    tracker.width = width;
    tracker.height = width * reference.rows / reference.cols;
    Ptr<Feature2D> sift = SIFT::create(numFeatures);
    Ptr<Feature2D> asift = AffineFeature::create(sift);
    tracker.siftDetector = sift;
    tracker.asiftDetector = asift;
    tracker.referenceDetector = detectorType == 0 ? sift : asift;
    tracker.frameDetector = detectorType == 1 ? asift : sift;

    Mat gray;
    cvtColor(reference, gray, COLOR_BGR2GRAY);
    if (referenceScale != 1.0f) resize(gray, gray, Size(), referenceScale, referenceScale, referenceScale < 1 ? INTER_AREA : INTER_CUBIC);
    tracker.referenceSize = gray.size();
    tracker.referenceDetector->detectAndCompute(gray, noArray(), tracker.referenceKeypoints, tracker.referenceDescriptors);
    if (tracker.referenceDescriptors.empty()) return tracker;

    //Index reference descriptors once; search with the current frame's descriptors.
    if (matcherType == 2) tracker.matcher = makePtr<FlannBasedMatcher>(makePtr<flann::KDTreeIndexParams>(flannTrees), makePtr<flann::SearchParams>(flannChecks));
    else if (matcherType == 3) tracker.matcher = makePtr<FlannBasedMatcher>(makePtr<flann::KMeansIndexParams>(), makePtr<flann::SearchParams>(flannChecks));
    else tracker.matcher = BFMatcher::create(NORM_L2);
    if (matcherType != 0) {
        tracker.matcher->add(vector<Mat>{tracker.referenceDescriptors});
        tracker.matcher->train();
    }
    return tracker;
}
