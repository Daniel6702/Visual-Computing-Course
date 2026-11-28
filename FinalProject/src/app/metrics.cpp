#include "app/metrics.hpp"
#include <iostream>
#include <iomanip>

using namespace std;

PerformanceLog::PerformanceLog(AppConfig config, Clock::time_point start) : config(config), start(start) {
    if (!config.logCsv) return;
    out.open("tracking_metrics.csv");
    if (out) out << "frame_ready_ms,completed_ms,frame,threaded,roi_enabled,detector,features,reference_scale,frame_scale,matcher,track_frames,track_cycle,found,matches,inliers,reprojection_rmse,roi_fraction,features_ms,matching_ms,geometry_ms,queue_ms,processing_ms,rvec_x,rvec_y,rvec_z,tvec_x,tvec_y,tvec_z,detector_used\n";
    else cerr << "Could not open tracking_metrics.csv" << endl;
}

void PerformanceLog::write(TrackingSample sample) {
    if (!out) return;
    TrackingResult r = sample.result;
    out << chrono::duration<double, milli>(sample.frameTime - start).count() << ',' << chrono::duration<double, milli>(sample.completedTime - start).count() << ',' << sample.frameNumber << ','
        << config.threaded << ',' << config.roi << ',' << config.detector << ',' << config.features << ',' << config.referenceScale << ',' << config.frameScale << ','
        << config.matcher << ',' << config.trackFrames << ',' << config.trackCycle << ',' << r.found << ',' << r.matches << ',' << r.inliers << ',' << r.reprojectionRmse << ','
        << r.roiFraction << ',' << r.featuresMs << ',' << r.matchingMs << ',' << r.geometryMs << ',' << sample.queueMs << ',' << sample.processingMs;
    if (r.found) {
        for (int i = 0; i < 3; i++) out << ',' << r.rvec.at<double>(i);
        for (int i = 0; i < 3; i++) out << ',' << r.tvec.at<double>(i);
    } else out << ",,,,,,";
    out << ',' << r.detectorUsed << '\n';
}

LiveStats updateStats(LiveStats stats, TrackingUpdate update, int previousVersion) {
    stats.rendered++;
    if (update.version != previousVersion && update.sample.frameNumber >= 0) {
        stats.received++;
        stats.trackingMs += update.sample.processingMs;
        stats.poseAgeMs += chrono::duration<double, milli>(Clock::now() - update.sample.frameTime).count();
    }
    return stats;
}

LiveStats reportStats(LiveStats stats, TrackingUpdate update, int enabled) {
    double elapsed = chrono::duration<double>(Clock::now() - stats.start).count();
    if (elapsed < 2.0) return stats;
    if (enabled) {
        cout << fixed << setprecision(1) << "Render: " << stats.rendered / elapsed << " FPS | Tracking: " << stats.received / elapsed << "/s";
        if (stats.received) cout << " | Tracking time: " << stats.trackingMs / stats.received << " ms | Pose age: " << stats.poseAgeMs / stats.received << " ms";
        cout << " | Reprojection RMSE: " << update.sample.result.reprojectionRmse << " px"
             << " | Frame detector: " << (update.sample.result.detectorUsed == 1 ? "ASIFT" : "SIFT");
        if (update.sample.result.found) cout << " | Board angle: " << boardViewingAngle(update.sample.result.rvec) << " deg";
        cout << endl;
    }
    return LiveStats{};
}
