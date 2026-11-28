#pragma once

#include "app/config.hpp"
#include "app/sample.hpp"
#include <condition_variable>
#include <deque>
#include <fstream>
#include <mutex>
#include <thread>
#include <vector>
#include <unordered_set>
#include <string>

struct RecordedFrame {
    cv::Mat image;
    int number = -1;
    std::string csvRow;
};

class SessionRecorder {
public:
    explicit SessionRecorder(std::string folder);
    bool start(cv::Mat reference, cv::Mat cameraMatrix, AppConfig config, cv::Size size, Clock::time_point now);
    bool addFrame(cv::Mat frame, int number, Clock::time_point frameTime, TrackingSample displayed, bool poseShown, double ageMs);
    void addTracking(TrackingSample sample);
    void finish();
    bool isRecording();
    bool hasStarted();
    ~SessionRecorder();

private:
    void writeImages();
    std::string folder;
    Clock::time_point startTime;
    int duration = 5;
    int queueCapacity = 90;
    bool grayscale = true;
    int pngCompression = 0;
    bool durationReached = false;
    int savedCount = 0, droppedCount = 0, failedCount = 0;
    int firstFrame = -1, lastFrame = -1;
    bool started = false, recording = false, stopWriter = false;
    std::ofstream framesCsv, trackingCsv;
    std::mutex guard;
    std::condition_variable ready;
    std::deque<RecordedFrame> pending;
    std::vector<TrackingSample> results;
    std::unordered_set<int> savedFrameNumbers;
    std::thread writer;
};
