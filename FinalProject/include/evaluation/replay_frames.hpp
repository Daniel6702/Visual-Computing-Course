#pragma once

#include <opencv2/core.hpp>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct ReplayFrame {
    int number = -1;
    double captureMs = 0;
    cv::Mat image;
};

//Read the recording's timestamps; all geometry stays in undistorted camera coordinates.
std::vector<ReplayFrame> loadReplayTimeline(std::string directory);

//Read PNGs ahead of the real-time clock, without loading the entire recording into RAM.
class ReplayFrameReader {
public:
    ReplayFrameReader(std::string directory, std::vector<ReplayFrame> timeline);
    bool prime();
    bool next(ReplayFrame& frame);
    ~ReplayFrameReader();

private:
    void load();
    std::string directory;
    std::vector<ReplayFrame> timeline;
    std::deque<ReplayFrame> buffer;
    std::mutex guard;
    std::condition_variable ready;
    std::thread thread;
    std::string error;
    bool done = false, stopped = false;
    static constexpr size_t capacity = 24;
};
