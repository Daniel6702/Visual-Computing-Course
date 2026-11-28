#pragma once

#include "app/config.hpp"
#include "app/sample.hpp"
#include <fstream>

class PerformanceLog {
public:
    PerformanceLog(AppConfig config, Clock::time_point start);
    void write(TrackingSample sample);
private:
    AppConfig config;
    Clock::time_point start;
    std::ofstream out;
};

struct LiveStats {
    int rendered = 0, received = 0;
    double trackingMs = 0, poseAgeMs = 0;
    Clock::time_point start = Clock::now();
};

LiveStats updateStats(LiveStats stats, TrackingUpdate update, int previousVersion);
LiveStats reportStats(LiveStats stats, TrackingUpdate update, int enabled);
