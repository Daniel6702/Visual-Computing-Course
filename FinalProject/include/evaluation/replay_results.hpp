#pragma once

#include "app/sample.hpp"
#include <string>
#include <vector>

using namespace std;

bool saveReplayTracking(string filename, vector<TrackingSample> results, Clock::time_point start);
