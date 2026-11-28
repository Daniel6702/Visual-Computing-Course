#pragma once

#include "app/config.hpp"
#include "app/sample.hpp"
#include "evaluation/recorder.hpp"
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

using namespace std;
using namespace cv;

class TrackingWorker {
public:
    TrackingWorker(TargetTracker tracker, Mat cameraMatrix, AppConfig config, SessionRecorder* recorder = nullptr);
    void submit(Mat frame, int number, Clock::time_point time);
    TrackingUpdate latest();
    vector<TrackingSample> completedResults();
    void finish();
    ~TrackingWorker();

private:
    TrackingSample process(Mat frame, int number, Clock::time_point time);
    void work();
    TargetTracker tracker;
    Mat cameraMatrix;
    AppConfig config;
    SessionRecorder* recorder;
    mutex guard;
    condition_variable ready;
    thread workerThread;
    Mat pendingFrame;
    Clock::time_point pendingTime;
    int pendingNumber = -1;
    bool hasPending = false, stopped = false;
    TrackingUpdate newest;
    TrackingResult previousReplayPose;
    vector<TrackingSample> replayResults;
};
