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

using namespace std;
using namespace cv;

struct RecordedFrame {
    Mat image;
    int number = -1;
    string csvRow;
};

class SessionRecorder {
public:
    explicit SessionRecorder(string folder);
    bool start(Mat reference, Mat cameraMatrix, AppConfig config, Size size, Clock::time_point now);
    bool addFrame(Mat frame, int number, Clock::time_point frameTime, TrackingSample displayed, bool poseShown, double ageMs);
    void addTracking(TrackingSample sample);
    void finish();
    bool isRecording();
    bool hasStarted();
    ~SessionRecorder();

private:
    void writeImages();
    string folder;
    Clock::time_point startTime;
    int recordSeconds = 5;
    int queueCapacity = 90;
    bool grayscale = true;
    int pngCompression = 0;
    bool durationReached = false;
    int savedCount = 0, droppedCount = 0, failedCount = 0;
    int firstFrame = -1, lastFrame = -1;
    bool started = false, recording = false, stopWriter = false;
    ofstream framesCsv, trackingCsv;
    mutex guard;
    condition_variable ready;
    deque<RecordedFrame> pending;
    vector<TrackingSample> results;
    unordered_set<int> savedFrameNumbers;
    thread writer;
};
