#include "evaluation/replay_results.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;
using namespace std::chrono;
using namespace std::filesystem;

bool saveReplayTracking(string filename, vector<TrackingSample> results, Clock::time_point start) {
    ofstream output(filename + ".tmp");
    if (!output) {
        return false;
    }
    output << setprecision(10);
    output << "frame,found,inliers,reprojection_rmse,processing_ms,rvec_x,rvec_y,rvec_z,tvec_x,tvec_y,tvec_z,detector_used,capture_ms,completed_ms,queue_ms,features_ms,matching_ms,geometry_ms,roi_fraction,matches\n";
    for (TrackingSample sample : results) {
        TrackingResult r = sample.result;
        output << sample.frameNumber << ',' << r.found << ',' << r.inliers << ',' << r.reprojectionRmse << ',' << sample.processingMs;
        if (r.found) {
            for (int i = 0; i < 3; i++) {
                output << ',' << r.rvec.at<double>(i);
            }
            for (int i = 0; i < 3; i++) {
                output << ',' << r.tvec.at<double>(i);
            }
        } else {
            output << ",,,,,,";
        }
        output << ',' << r.detectorUsed << ',' << duration<double, milli>(sample.frameTime - start).count()
               << ',' << duration<double, milli>(sample.completedTime - start).count() << ',' << sample.queueMs
               << ',' << r.featuresMs << ',' << r.matchingMs << ',' << r.geometryMs << ',' << r.roiFraction << ',' << r.matches << '\n';
    }
    output.close();
    if (!output) {
        return false;
    }
    rename(filename + ".tmp", filename);
    return true;
}
