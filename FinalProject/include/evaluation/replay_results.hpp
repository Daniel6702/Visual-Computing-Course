#pragma once

#include "app/sample.hpp"
#include <string>
#include <vector>

bool saveReplayTracking(std::string filename, std::vector<TrackingSample> results, Clock::time_point start);
