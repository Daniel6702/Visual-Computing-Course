#pragma once

#include "app/config.hpp"
#include "app/sample.hpp"
#include "app/metrics.hpp"
#include "evaluation/recorder.hpp"
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

class TrackingWorker {
public:
    TrackingWorker(TargetTracker tracker, cv::Mat cameraMatrix, AppConfig config, SessionRecorder& recorder, PerformanceLog& log);
    void submit(cv::Mat frame, int number, Clock::time_point time);
    TrackingUpdate latest();
    std::vector<TrackingSample> completedResults();
    void finish();
    ~TrackingWorker();

private:
    TrackingSample process(cv::Mat frame, int number, Clock::time_point time);
    void work();
    TargetTracker tracker;
    cv::Mat cameraMatrix;
    AppConfig config;
    SessionRecorder& recorder;
    PerformanceLog& log;
    std::mutex guard;
    std::condition_variable ready;
    std::thread thread;
    cv::Mat pendingFrame;
    Clock::time_point pendingTime;
    int pendingNumber = -1;
    bool hasPending = false, stopped = false;
    TrackingUpdate newest;
    TrackingResult previousReplayPose;
    std::vector<TrackingSample> replayResults;
};
