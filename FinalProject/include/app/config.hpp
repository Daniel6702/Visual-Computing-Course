#pragma once

#include <string>

using namespace std;

struct AppConfig {
    string referenceImage;
    string calibrationFile;
    string recordingDir;
    string experimentDir;
    float boardWidth;

    int cameraIndex;
    int cameraWidth;
    int cameraHeight;
    int cameraFps;

    int detector;
    int features;
    float referenceScale;
    float frameScale;

    int matcher;
    int flannTrees;
    int flannChecks;
    int trackFrames;
    int trackCycle;

    int roi;
    float roiMargin;
    int roiRecovery;

    int threaded;
    int maxPoseAge;

    int poseSmoothing;
    float poseAlpha;
    int refinePose;
    int angleAsift;
    float asiftAngle;

    int mode;
    int recordSeconds;
    int recordGrayscale;
    int recordPngCompression;
    int recordQueueSize;

    int offlineDetector;
    int offlineFeatures;
    float offlineReferenceScale;
    float offlineFrameScale;
    int offlineMatcher;
    int offlineFlannTrees;
    int offlineFlannChecks;

    int mirrorView;
    int showPath;
    float pathWidth;
    string mazeFile;
    float ballRadius;
    float wallHeight;
    float ballGravity;
    float ballDamping;
    float wallBounce;
    float maxBallSpeed;
    float physicsHz;
    float respawnSeconds;

    float lightX;
    float lightY;
    float lightZ;
    float ambientLight;
    float diffuseLight;
};
