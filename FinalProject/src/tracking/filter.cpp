#include "tracking.hpp"
#include <opencv2/calib3d.hpp>

//Interpolate rotations on SO(3), rather than averaging Rodrigues vectors.
TrackingResult smoothPose(TrackingResult measured, TrackingResult previous, float alpha) {
    if (!measured.found || !previous.found || alpha >= 1.0f) return measured;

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
