#include "evaluation/replay_frames.hpp"
#include <opencv2/imgcodecs.hpp>
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;
using namespace cv;

vector<ReplayFrame> loadReplayTimeline(string directory) {
    ifstream input(directory + "/frames.csv");
    string line;
    if (!getline(input, line) || line.find("frame,capture_ms,") != 0) {
        return {};
    }
    vector<ReplayFrame> timeline;
    while (getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        try {
            stringstream fields(line);
            string number, time;
            getline(fields, number, ',');
            getline(fields, time, ',');
            ReplayFrame entry;
            entry.number = stoi(number);
            entry.captureMs = stod(time);
            if (!timeline.empty() && (entry.number <= timeline.back().number || entry.captureMs < timeline.back().captureMs)) {
                return {};
            }
            timeline.push_back(entry);
        } catch (const exception&) {
            return {};
        }
    }
    return timeline;
}

ReplayFrameReader::ReplayFrameReader(string directory, vector<ReplayFrame> timeline)
    : directory(directory), timeline(move(timeline)) {
    // Read the next images before they are needed during replay.
    readerThread = thread([this] {
        load();
    });
}

void ReplayFrameReader::load() {
    for (ReplayFrame entry : timeline) {
        {
            unique_lock<mutex> lock(guard);
            ready.wait(lock, [this] {return stopped || buffer.size() < capacity;});
            if (stopped) {
                break;
            }
        }
        ostringstream filename;
        filename << directory << "/frames/" << setw(6) << setfill('0') << entry.number << ".png";
        try {
            entry.image = imread(filename.str(), IMREAD_COLOR);
        } catch (const Exception&) {
            entry.image = Mat();
        }
        {
            lock_guard<mutex> lock(guard);
            if (entry.image.empty()) {
                error = "Cannot decode " + filename.str();
                break;
            }
            buffer.push_back(move(entry));
        }
        ready.notify_all();
    }
    {
        lock_guard<mutex> lock(guard);
        done = true;
    }
    ready.notify_all();
}

bool ReplayFrameReader::prime() {
    unique_lock<mutex> lock(guard);
    //Short recordings might end before the buffer fills up
    ready.wait(lock, [this] {return done || buffer.size() >= capacity;});
    if (!error.empty()) {
        cerr << error << endl;
    }
    return error.empty() && !buffer.empty();
}

ReplayFrame ReplayFrameReader::next() {
    unique_lock<mutex> lock(guard);
    ready.wait(lock, [this] {return done || !buffer.empty();});
    if (!error.empty()) {
        cerr << error << endl;
        return {};
    }
    if (buffer.empty()) {
        return {};
    }
    ReplayFrame frame = move(buffer.front());
    buffer.pop_front();
    lock.unlock();
    ready.notify_all();
    return frame;
}

ReplayFrameReader::~ReplayFrameReader() {
    {
        lock_guard<mutex> lock(guard);
        stopped = true;
    }
    ready.notify_all();
    if (readerThread.joinable()) {
        readerThread.join();
    }
}
