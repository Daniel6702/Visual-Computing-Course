#include "tracking.hpp"
#include <opencv2/imgproc.hpp>

using namespace cv;
using namespace cv::flann;

TargetTracker createTracker(Mat reference, AppConfig config) {
    TargetTracker tracker;
    tracker.matcherType = config.matcher;
    tracker.detectorType = config.detector;
    tracker.refinePose = config.refinePose;
    tracker.angleAsift = config.angleAsift;
    tracker.asiftAngle = config.asiftAngle;
    tracker.useROI = config.roi;
    tracker.roiMargin = config.roiMargin;
    tracker.roiRecoveryFrames = config.roiRecovery;
    tracker.width = config.boardWidth;
    tracker.height = config.boardWidth * reference.rows / reference.cols;
    Ptr<Feature2D> sift = SIFT::create(config.features);
    Ptr<Feature2D> asift = AffineFeature::create(sift);
    tracker.siftDetector = sift;
    tracker.asiftDetector = asift;
    Ptr<Feature2D> referenceDetector = config.detector == 0 ? sift : asift;
    tracker.frameDetector = config.detector == 1 ? asift : sift;

    Mat gray;
    cvtColor(reference, gray, COLOR_BGR2GRAY);
    if (config.referenceScale != 1.0f) {
        resize(gray, gray, Size(), config.referenceScale, config.referenceScale, config.referenceScale < 1 ? INTER_AREA : INTER_CUBIC);
    }
    tracker.referenceSize = gray.size();
    referenceDetector->detectAndCompute(gray, noArray(), tracker.referenceKeypoints, tracker.referenceDescriptors);

    // Index reference descriptors once; search with the current frame's descriptors.
    if (config.matcher == 2) {
        tracker.matcher = makePtr<FlannBasedMatcher>(makePtr<KDTreeIndexParams>(config.flannTrees), makePtr<SearchParams>(config.flannChecks));
    } else if (config.matcher == 3) {
        tracker.matcher = makePtr<FlannBasedMatcher>(makePtr<KMeansIndexParams>(), makePtr<SearchParams>(config.flannChecks));
    } else {
        tracker.matcher = BFMatcher::create(NORM_L2);
    }
    if (config.matcher != 0) {
        tracker.matcher->add(vector<Mat>{tracker.referenceDescriptors});
        tracker.matcher->train();
    }
    return tracker;
}
