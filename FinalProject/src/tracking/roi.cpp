#include "tracking/internal.hpp"
#include <opencv2/imgproc.hpp>
#if CV_VERSION_MAJOR >= 5
#include <opencv2/geometry.hpp>
#endif
#include <algorithm>
#include <cmath>

Rect getTrackingROI(const TargetTracker& tracker, Size size) {
    Rect full(0, 0, size.width, size.height);
    if (!tracker.useROI || tracker.lastCorners.size() != 4) {
        return full;
    }
    for (Point2f point : tracker.lastCorners) {
        if (!isfinite(point.x) || !isfinite(point.y) || abs(point.x) > size.width * 10 || abs(point.y) > size.height * 10) {
            return full;
        }
    }
    Rect bounds = boundingRect(tracker.lastCorners);
    // Expand the ROI gradually after each failed attempt.
    double scale = (1.0 + 2.0 * tracker.roiMargin) * pow(2.0, tracker.roiFailures);
    double centerX = bounds.x + bounds.width * 0.5;
    double centerY = bounds.y + bounds.height * 0.5;
    double halfWidth = bounds.width * scale * 0.5;
    double halfHeight = bounds.height * scale * 0.5;
    int left = max(0, (int)floor(centerX - halfWidth));
    int top = max(0, (int)floor(centerY - halfHeight));
    int right = min(size.width, (int)ceil(centerX + halfWidth));
    int bottom = min(size.height, (int)ceil(centerY + halfHeight));
    if (right <= left || bottom <= top) {
        return full;
    }
    return Rect(left, top, right - left, bottom - top);
}
