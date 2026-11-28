#include "evaluation/session.hpp"
#include "app/config_file.hpp"
#include <opencv2/core/persistence.hpp>
#include <opencv2/imgcodecs.hpp>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;
using namespace cv;
using namespace std::filesystem;

bool writeSession(string filename, AppConfig c, Mat cameraMatrix, float boardWidth, Size referenceSize, Size frameSize) {
    try {
        FileStorage file(filename, FileStorage::WRITE);
        if (!file.isOpened()) {
            return false;
        }
        file << "camera_matrix" << cameraMatrix;
        file << "board_width_mm" << boardWidth << "board_height_mm" << boardWidth * referenceSize.height / referenceSize.width;
        file << "image_width" << frameSize.width << "image_height" << frameSize.height << "undistorted" << 1;
        file << "recording_dir" << absolute(c.recordingDir).lexically_normal().string();
        writeAppConfig(file, c);
        file.release();
        return true;
    } catch (const Exception& error) {
        cerr << "Cannot save session: " << error.what() << endl;
        return false;
    } catch (const filesystem_error& error) {
        cerr << "Cannot save session: " << error.what() << endl;
        return false;
    }
}

vector<int> loadRecordedFrames(string folder) {
    if (exists(folder + "/recording.lock")) {
        cerr << "Recording has not been finalized: " << folder << endl;
        return {};
    }
    if (exists(folder + "/recording_status.yml")) {
        ifstream status(folder + "/recording_status.yml");
        string key;
        int value;
        if (status >> key >> value && key == "complete:" && value == 0) {
            cerr << "Warning: recording was interrupted or dropped frames. See recording_status.yml in " << folder << endl;
        }
    }
    ifstream input(folder + "/frames.csv");
    if (!input) {
        cerr << "Missing frames.csv: " << folder << endl;
        return {};
    }
    string row;
    getline(input, row);
    vector<int> frames;
    // Frame numbers are saved in capture order in the recording CSV.
    while (getline(input, row)) {
        if (!row.empty()) {
            frames.push_back(stoi(row.substr(0, row.find(','))));
        }
    }
    if (frames.empty()) {
        cerr << "No saved frames in " << folder << endl;
    }
    return frames;
}
