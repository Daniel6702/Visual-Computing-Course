#pragma once

#include "app/config.hpp"
#include <opencv2/core.hpp>
#include <string>
#include <vector>

bool writeSession(std::string filename, AppConfig config, cv::Mat cameraMatrix, float boardWidth, cv::Size referenceSize, cv::Size frameSize);
std::vector<int> loadRecordedFrames(std::string folder);
