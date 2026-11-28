#pragma once

#include "app/config.hpp"
#include <opencv2/core.hpp>
#include <string>
#include <vector>

using namespace std;
using namespace cv;

bool writeSession(string filename, AppConfig config, Mat cameraMatrix, float boardWidth, Size referenceSize, Size frameSize);
vector<int> loadRecordedFrames(string folder);
