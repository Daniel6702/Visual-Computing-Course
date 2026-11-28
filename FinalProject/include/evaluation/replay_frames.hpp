#pragma once

#include <opencv2/core.hpp>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using namespace std;
using namespace cv;

struct ReplayFrame {
    int number = -1;
    double captureMs = 0;
    Mat image;
};

// Read the recording's timestamps; all geometry stays in undistorted camera coordinates.
vector<ReplayFrame> loadReplayTimeline(string directory);

// Read PNGs ahead of the real-time clock, without loading the entire recording into RAM.
class ReplayFrameReader {
public:
    ReplayFrameReader(string directory, vector<ReplayFrame> timeline);
    bool prime();
    ReplayFrame next();
    ~ReplayFrameReader();

private:
    void load();
    string directory;
    vector<ReplayFrame> timeline;
    deque<ReplayFrame> buffer;
    mutex guard;
    condition_variable ready;
    thread readerThread;
    string error;
    bool done = false, stopped = false;
    static constexpr size_t capacity = 24;
};
