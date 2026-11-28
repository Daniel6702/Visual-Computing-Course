#include "evaluation/recorder.hpp"
#include "evaluation/session.hpp"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;
using namespace cv;
using namespace std::chrono;
using namespace std::filesystem;

SessionRecorder::SessionRecorder(string folder) : folder(folder) {
}

bool SessionRecorder::start(Mat reference, Mat cameraMatrix, AppConfig config, Size size, Clock::time_point now) {
    if (started) {
        return false;
    }
    if (exists(folder) && !filesystem::is_empty(folder)) {
        cerr << "Recording directory is not empty; choose a new recordingDir: " << folder << endl;
        return false;
    }
    try {
        create_directories(folder + "/frames");
        if (!imwrite(folder + "/reference.png", reference)) {
            return false;
        }
        if (!writeSession(folder + "/session.yml", config, cameraMatrix, config.boardWidth, reference.size(), size)) {
            return false;
        }
        framesCsv.open(folder + "/frames.csv");
        trackingCsv.open(folder + "/live_tracking.csv");
        if (!framesCsv || !trackingCsv) {
            return false;
        }
        ofstream lock(folder + "/recording.lock");
        if (!lock) {
            return false;
        }
        lock << "Recording is in progress; wait for the program to exit cleanly.\n";
    } catch (const exception& error) {
        cerr << "Could not start recording: " << error.what() << endl;
        return false;
    }
    framesCsv << "frame,capture_ms,pose_source_frame,pose_found,pose_age_ms,rvec_x,rvec_y,rvec_z,tvec_x,tvec_y,tvec_z\n";
    trackingCsv << "frame,capture_ms,completed_ms,found,matches,inliers,reprojection_rmse,features_ms,matching_ms,geometry_ms,queue_ms,processing_ms,rvec_x,rvec_y,rvec_z,tvec_x,tvec_y,tvec_z,detector_used\n";
    framesCsv << setprecision(10);
    trackingCsv << setprecision(10);
    startTime = now;
    recordSeconds = config.recordSeconds;
    queueCapacity = config.recordQueueSize;
    grayscale = config.recordGrayscale;
    pngCompression = config.recordPngCompression;
    {
        lock_guard<mutex> lock(guard);
        started = recording = true;
    }
    // Save images on a separate thread so recording does not slow down tracking.
    writer = thread([this] {
        writeImages();
    });
    cout << "Recording " << recordSeconds << " seconds to " << folder << (grayscale ? " (lossless grayscale PNG)" : " (lossless color PNG)") << endl;
    return true;
}

bool SessionRecorder::addFrame(Mat frame, int number, Clock::time_point frameTime, TrackingSample displayed, bool poseShown, double ageMs) {
    {
        lock_guard<mutex> lock(guard);
        if (!recording) {
            return false;
        }
        if (duration<double>(frameTime - startTime).count() >= recordSeconds) {
            recording = false;
            durationReached = true;
            cout << "Recording duration reached. Saving the remaining queued images; exit normally to finalize." << endl;
            return false;
        }
    }
    Mat image;
    if (grayscale && frame.channels() == 3) {
        cvtColor(frame, image, COLOR_BGR2GRAY);
    } else {
        image = frame.clone();
    }
    ostringstream line;
    line << setprecision(10) << number << ',' << duration<double, milli>(frameTime - startTime).count() << ',' << displayed.frameNumber << ',' << poseShown << ',' << ageMs;
    if (poseShown) {
        for (int i = 0; i < 3; i++) {
            line << ',' << displayed.result.rvec.at<double>(i);
        }
        for (int i = 0; i < 3; i++) {
            line << ',' << displayed.result.tvec.at<double>(i);
        }
    } else {
        line << ",,,,,,";
    }
    {
        lock_guard<mutex> lock(guard);
        if (!recording) {
            return false;
        }
        // Do not block the camera loop if saving images cannot keep up.
        if ((int)pending.size() >= queueCapacity) {
            droppedCount++;
            return false;
        }
        if (firstFrame < 0) {
            firstFrame = number;
        }
        lastFrame = number;
        pending.push_back({move(image), number, line.str()});
    }
    ready.notify_one();
    return true;
}

void SessionRecorder::addTracking(TrackingSample sample) {
    lock_guard<mutex> lock(guard);
    if (started && (recording || firstFrame < 0 || sample.frameNumber <= lastFrame)) {
        results.push_back(sample);
    }
}

void SessionRecorder::writeImages() {
    while (true) {
        RecordedFrame frame;
        {
            unique_lock<mutex> lock(guard);
            ready.wait(lock, [this] {return stopWriter || !pending.empty();});
            if (pending.empty() && stopWriter) {
                break;
            }
            frame = move(pending.front());
            pending.pop_front();
        }
        ostringstream name;
        name << folder << "/frames/" << setw(6) << setfill('0') << frame.number;
        string temporary = name.str() + ".tmp.png", filename = name.str() + ".png";
        bool saved = false;
        try {
            if (imwrite(temporary, frame.image, {IMWRITE_PNG_COMPRESSION, pngCompression})) {
                rename(temporary, filename);
                saved = true;
            }
        } catch (const exception& error) {
            if (failedCount < 3) {
                cerr << "Failed writing " << filename << ": " << error.what() << endl;
            }
        }
        if (saved) {
            framesCsv << frame.csvRow << '\n'; // Never list a frame until its complete image is on disk.
            savedFrameNumbers.insert(frame.number);
            savedCount++;
        } else {
            failedCount++;
            error_code ignored;
            remove(temporary, ignored);
            lock_guard<mutex> lock(guard);
            recording = false;
        }
    }
}

void SessionRecorder::finish() {
    if (!started) {
        return;
    }
    {
        lock_guard<mutex> lock(guard);
        recording = false;
        stopWriter = true;
    }
    ready.notify_one();
    if (writer.joinable()) {
        writer.join();
    }
    for (TrackingSample sample : results) {
        if (!savedFrameNumbers.count(sample.frameNumber)) {
            continue;
        }
        TrackingResult r = sample.result;
        trackingCsv << sample.frameNumber << ',' << duration<double, milli>(sample.frameTime - startTime).count() << ','
            << duration<double, milli>(sample.completedTime - startTime).count() << ',' << r.found << ',' << r.matches << ',' << r.inliers << ','
            << r.reprojectionRmse << ',' << r.featuresMs << ',' << r.matchingMs << ',' << r.geometryMs << ',' << sample.queueMs << ',' << sample.processingMs;
        if (r.found) {
            for (int i = 0; i < 3; i++) {
                trackingCsv << ',' << r.rvec.at<double>(i);
            }
            for (int i = 0; i < 3; i++) {
                trackingCsv << ',' << r.tvec.at<double>(i);
            }
        } else {
            trackingCsv << ",,,,,,";
        }
        trackingCsv << ',' << r.detectorUsed << '\n';
    }
    framesCsv.close();
    trackingCsv.close();
    bool complete = durationReached && droppedCount == 0 && failedCount == 0 && savedCount > 0;
    ofstream status(folder + "/recording_status.yml");
    status << "complete: " << (complete ? 1 : 0) << "\nsaved_frames: " << savedCount
           << "\ndropped_frames: " << droppedCount << "\nfailed_writes: " << failedCount << "\n";
    status.close();
    error_code ignored;
    remove(folder + "/recording.lock", ignored);
    cout << "Saved " << savedCount << " frames in " << folder << ". Dropped: " << droppedCount << ", failed writes: " << failedCount << endl;
    if (!complete) {
        cerr << "WARNING: Recording was incomplete or lost frames. See recording_status.yml." << endl;
    }
    started = false;
}

bool SessionRecorder::isRecording() {
    lock_guard<mutex> lock(guard);
    return recording;
}
bool SessionRecorder::hasStarted() {
    return started;
}
SessionRecorder::~SessionRecorder() {
    finish();
}
