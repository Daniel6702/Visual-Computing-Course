#pragma once

#include "tracking.hpp"
#include <chrono>

using namespace std;
using namespace std::chrono;

using Clock = steady_clock;

struct TrackingSample {
    TrackingResult result;
    int frameNumber = -1;
    Clock::time_point frameTime;
    Clock::time_point completedTime;
    double queueMs = 0;
    double processingMs = 0;
};

struct TrackingUpdate {
    TrackingSample sample;
    int version = 0;
};
