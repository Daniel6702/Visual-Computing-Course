#include "app/run.hpp"
#include "tracking.hpp"
#include "evaluation/session.hpp"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/core/persistence.hpp>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <filesystem>
#include <unordered_set>
#include <algorithm>
#include <cmath>

using namespace std;
using namespace cv;

int runOffline(AppConfig config) {
    string directory = config.recordingDir;
    FileStorage meta(directory + "/session.yml", FileStorage::READ);
    if (!meta.isOpened()) {cerr << "Missing recording: " << directory << "/session.yml" << endl; return -1;}
    Mat cameraMatrix;
    float boardWidth;
    meta["camera_matrix"] >> cameraMatrix;
    meta["board_width_mm"] >> boardWidth;
    meta.release();
    Mat reference = imread(directory + "/reference.png");
    vector<int> frames = loadRecordedFrames(directory);
    if (reference.empty() || cameraMatrix.empty() || frames.empty()) {cerr << "Recording missing reference, calibration or frames" << endl; return -1;}

    string outputPath = directory + "/reference_poses.csv";
    string settingsPath = directory + "/reference_session.yml";
    bool resume = filesystem::exists(outputPath);
    unordered_set<int> completed;
    if (resume) {
        FileStorage saved(settingsPath, FileStorage::READ);
        if (!saved.isOpened()) {
            cerr << "Existing reference_poses.csv has no settings snapshot; remove/rename it before rerunning mode 1." << endl;
            return -1;
        }
        FileNode old = saved["app_config"];
        int detector, features, matcher, trees, checks;
        float refScale, frameScale;
        old["offlineDetector"] >> detector;
        old["offlineFeatures"] >> features;
        old["offlineMatcher"] >> matcher;
        old["offlineFlannTrees"] >> trees;
        old["offlineFlannChecks"] >> checks;
        old["offlineReferenceScale"] >> refScale;
        old["offlineFrameScale"] >> frameScale;
        saved.release();
        if (detector != config.offlineDetector || features != config.offlineFeatures || matcher != config.offlineMatcher ||
            trees != config.offlineFlannTrees || checks != config.offlineFlannChecks ||
            abs(refScale - config.offlineReferenceScale) > 0.0001 || abs(frameScale - config.offlineFrameScale) > 0.0001) {
            cerr << "Offline reference settings changed. Use a fresh reference_poses.csv, not a mixed-configuration resume." << endl;
            return -1;
        }
        ifstream oldResults(outputPath);
        string row;
        getline(oldResults, row);
        if (row != "frame,found,inliers,reprojection_rmse,rvec_x,rvec_y,rvec_z,tvec_x,tvec_y,tvec_z,c0x,c0y,c1x,c1y,c2x,c2y,c3x,c3y") {
            cerr << "Unrecognized reference CSV header" << endl;
            return -1;
        }
        while (getline(oldResults, row)) {
            if (row.empty()) continue;
            if (count(row.begin(), row.end(), ',') != 17) {
                cerr << "Incomplete row in reference_poses.csv. Repair its final row before resuming." << endl;
                return -1;
            }
            completed.insert(stoi(row.substr(0, row.find(','))));
        }
    } else if (!writeSession(settingsPath, config, cameraMatrix, boardWidth, reference.size(), Size(0, 0))) {
        cerr << "Could not save offline reference settings" << endl;
        return -1;
    }
    if (completed.size() == frames.size()) {
        cout << "Offline reference already contains all " << frames.size() << " frames." << endl;
        return 0;
    }
    cout << "Building offline ASIFT reference, features=" << config.offlineFeatures << ", matcher=" << config.offlineMatcher
         << ", already processed=" << completed.size() << endl;
    TargetTracker tracker = createTracker(reference, boardWidth, config.offlineDetector, config.offlineFeatures, config.offlineReferenceScale,
        config.offlineMatcher, config.offlineFlannTrees, config.offlineFlannChecks, 0, 0, 1, 1); //Always refine the offline reference.
    if (tracker.referenceDescriptors.empty()) {cerr << "No reference features" << endl; return -1;}
    ofstream output(outputPath, resume ? ios::app : ios::out);
    if (!output) {cerr << "Could not write reference_poses.csv" << endl; return -1;}
    output << setprecision(10);
    if (!resume) output << "frame,found,inliers,reprojection_rmse,rvec_x,rvec_y,rvec_z,tvec_x,tvec_y,tvec_z,c0x,c0y,c1x,c1y,c2x,c2y,c3x,c3y\n";
    int processed = 0, found = 0;
    for (int number : frames) {
        if (completed.count(number)) {processed++; continue;}
        ostringstream filename;
        filename << directory << "/frames/" << setw(6) << setfill('0') << number << ".png";
        Mat frame = imread(filename.str());
        TrackingResult result;
        if (!frame.empty()) result = trackTarget(tracker, frame, cameraMatrix, config.offlineFrameScale);
        output << number << ',' << result.found << ',' << result.inliers << ',' << result.reprojectionRmse;
        if (result.found) {
            vector<Point2f> corners = projectBoardCorners(result, tracker.width, tracker.height, cameraMatrix);
            for (int i = 0; i < 3; i++) output << ',' << result.rvec.at<double>(i);
            for (int i = 0; i < 3; i++) output << ',' << result.tvec.at<double>(i);
            for (Point2f corner : corners) output << ',' << corner.x << ',' << corner.y;
            found++;
        } else output << ",,,,,,,,,,,,,,"; //6 pose fields + 8 corner fields
        output << '\n' << flush; //Persist progress after each expensive frame.
        if (!output) {cerr << "Could not save offline reference progress" << endl; return -1;}
        processed++;
        if (processed % 10 == 0 || processed == (int)frames.size()) cout << "Offline reference: " << processed << "/" << frames.size() << " frames, " << found << " poses\r" << flush;
    }
    cout << "\nSaved " << outputPath << endl;
    return 0;
}
