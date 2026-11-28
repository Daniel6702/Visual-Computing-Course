#include "app/run.hpp"
#include "app/worker.hpp"
#include "evaluation/replay_frames.hpp"
#include "evaluation/replay_results.hpp"
#include "evaluation/session.hpp"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/core/persistence.hpp>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <thread>

using namespace std;
using namespace cv;
using namespace std::chrono;
using namespace std::filesystem;
using namespace std::this_thread;

int runReplay(AppConfig config) {
    string directory = config.recordingDir;
    FileStorage meta(directory + "/session.yml", FileStorage::READ);
    if (!meta.isOpened()) {
        cerr << "Missing recording session.yml" << endl;
        return -1;
    }
    Mat cameraMatrix;
    float boardWidth = 0;
    int imageWidth = 0, imageHeight = 0;
    meta["camera_matrix"] >> cameraMatrix;
    meta["board_width_mm"] >> boardWidth;
    meta["image_width"] >> imageWidth;
    meta["image_height"] >> imageHeight;
    meta.release();
    Mat reference = imread(directory + "/reference.png");
    vector<int> validated = loadRecordedFrames(directory);
    vector<ReplayFrame> timeline = loadReplayTimeline(directory);
    if (reference.empty() || cameraMatrix.empty() || validated.empty() || timeline.size() != validated.size()) {
        cerr << "Invalid recording frames, timestamps or calibration" << endl;
        return -1;
    }
    for (size_t i = 0; i < validated.size(); i++) {
        if (validated[i] != timeline[i].number) {
            cerr << "Frame manifest mismatch" << endl;
            return -1;
        }
    }
    if (exists(config.experimentDir) && !filesystem::is_empty(config.experimentDir)) {
        cerr << "Experiment directory is not empty. Choose a new experimentDir: " << config.experimentDir << endl;
        return -1;
    }
    AppConfig trackingConfig = config;
    trackingConfig.boardWidth = boardWidth;
    TargetTracker tracker = createTracker(reference, trackingConfig);
    if (tracker.referenceDescriptors.empty()) {
        cerr << "No reference features" << endl;
        return -1;
    }
    create_directories(config.experimentDir);
    if (!writeSession(config.experimentDir + "/session.yml", config, cameraMatrix, boardWidth, reference.size(), Size(imageWidth, imageHeight))) {
        cerr << "Could not write experiment session.yml" << endl;
        return -1;
    }

    ReplayFrameReader reader(directory, timeline);
    if (!reader.prime()) {
        cerr << "Could not prefetch replay frames" << endl;
        return -1;
    }
    auto start = Clock::now();
    TrackingWorker worker(tracker, cameraMatrix, config);
    string frameFile = config.experimentDir + "/replay_frames.csv";
    ofstream output(frameFile + ".tmp");
    if (!output) {
        cerr << "Cannot create replay_frames.csv" << endl;
        return -1;
    }
    output << setprecision(10);
    output << "frame,capture_ms,pose_source_frame,pose_found,pose_age_ms,rvec_x,rvec_y,rvec_z,tvec_x,tvec_y,tvec_z,replay_ms,schedule_lateness_ms\n";
    double firstMs = timeline.front().captureMs;
    int presented = 0, displayedPoses = 0;
    while (true) {
        ReplayFrame frame = reader.next();
        if (frame.number < 0) {
            break;
        }
        // Reproduce the original interval between captured frames.
        double scheduledMs = frame.captureMs - firstMs;
        auto deadline = start + duration_cast<Clock::duration>(duration<double, milli>(scheduledMs));
        sleep_until(deadline);
        auto available = Clock::now();
        double latenessMs = duration<double, milli>(available - deadline).count();
        if (frame.number % config.trackCycle < config.trackFrames) {
            worker.submit(frame.image, frame.number, available);
        }
        TrackingUpdate newest = worker.latest();
        auto presentation = Clock::now();
        double ageMs = newest.sample.frameNumber < 0 ? -1 : duration<double, milli>(presentation - newest.sample.frameTime).count();
        bool poseShown = newest.sample.frameNumber >= 0 && newest.sample.result.found &&
            (!config.maxPoseAge || ageMs <= config.maxPoseAge);
        output << frame.number << ',' << frame.captureMs << ',' << newest.sample.frameNumber << ',' << poseShown << ',' << ageMs;
        if (poseShown) {
            for (int i = 0; i < 3; i++) {
                output << ',' << newest.sample.result.rvec.at<double>(i);
            }
            for (int i = 0; i < 3; i++) {
                output << ',' << newest.sample.result.tvec.at<double>(i);
            }
            displayedPoses++;
        } else {
            output << ",,,,,,";
        }
        output << ',' << duration<double, milli>(presentation - start).count() << ',' << latenessMs << '\n';
        presented++;
    }
    worker.finish();
    vector<TrackingSample> results = worker.completedResults();
    output.close();
    if (presented != (int)timeline.size()) {
        cerr << "Replay ended before all frames were read" << endl;
        return -1;
    }
    if (!output || !saveReplayTracking(config.experimentDir + "/replay_tracking.csv", results, start)) {
        cerr << "Could not write replay results" << endl;
        return -1;
    }
    rename(frameFile + ".tmp", frameFile);
    cout << "Timestamp-paced replay: " << presented << " presented frames, " << results.size()
         << " tracking attempts, " << displayedPoses << " frames with a displayed pose.\n"
         << "Saved " << config.experimentDir << "/replay_tracking.csv and replay_frames.csv" << endl;
    return 0;
}
