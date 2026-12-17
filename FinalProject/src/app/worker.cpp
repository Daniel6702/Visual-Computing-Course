#include "app/worker.hpp"

using namespace std;
using namespace cv;
using namespace std::chrono;

TrackingWorker::TrackingWorker(TargetTracker tracker, Mat cameraMatrix, AppConfig config, SessionRecorder* recorder)
    : tracker(tracker), cameraMatrix(cameraMatrix), config(config), recorder(recorder) {
    // The main loop can keep rendering while tracking runs here.
    if (config.threaded) {
        workerThread = thread([this] {
            work();
        });
    }
}

TrackingSample TrackingWorker::process(Mat frame, int number, Clock::time_point time) {
    TrackingSample sample;
    sample.frameNumber = number;
    sample.frameTime = time;
    auto started = Clock::now();
    sample.queueMs = duration<double, milli>(started - time).count();
    sample.result = trackTarget(tracker, frame, cameraMatrix, config.frameScale);
    sample.completedTime = Clock::now();
    sample.processingMs = duration<double, milli>(sample.completedTime - started).count();
    if (config.mode == 2) {
        // Replay publishes and evaluates exactly the same filtered pose.
        sample.result = smoothPose(sample.result, previousReplayPose, config.poseSmoothing ? config.poseAlpha : 1.0f);
        previousReplayPose = sample.result;
        lock_guard<mutex> lock(guard);
        replayResults.push_back(sample);
    }
    if (recorder) {
        recorder->addTracking(sample);
    }
    return sample;
}

void TrackingWorker::submit(Mat frame, int number, Clock::time_point time) {
    if (!config.threaded) {
        TrackingSample sample = process(frame, number, time);
        newest.sample = sample;
        newest.version++;
        return;
    }
    {
        lock_guard<mutex> lock(guard);
        pendingFrame = frame; // Immutable frame buffer; replace any frame still waiting.
        pendingNumber = number;
        pendingTime = time;
        hasPending = true;
    }
    ready.notify_one();
}

vector<TrackingSample> TrackingWorker::completedResults() {
    lock_guard<mutex> lock(guard);
    return replayResults;
}

TrackingUpdate TrackingWorker::latest() {
    lock_guard<mutex> lock(guard);
    return newest;
}

void TrackingWorker::work() {
    while (true) {
        Mat frame;
        int number;
        Clock::time_point time;
        {
            unique_lock<mutex> lock(guard);
            ready.wait(lock, [this] {return stopped || hasPending;});
            if (stopped) {
                break;
            }
            frame = pendingFrame;
            number = pendingNumber;
            time = pendingTime;
            hasPending = false;
        }
        //let the main thread submit another frame while we work on this one
        TrackingSample sample = process(frame, number, time);
        {
            lock_guard<mutex> lock(guard);
            newest.sample = sample;
            newest.version++;
        }
    }
}

void TrackingWorker::finish() {
    if (!config.threaded || !workerThread.joinable()) {
        return;
    }
    {
        lock_guard<mutex> lock(guard);
        stopped = true;
    }
    ready.notify_one();
    workerThread.join();
}

TrackingWorker::~TrackingWorker() {
    finish();
}
