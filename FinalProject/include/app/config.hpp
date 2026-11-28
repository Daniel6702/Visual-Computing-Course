#pragma once

#include <string>

struct AppConfig {
    std::string referenceImage;
    std::string calibrationFile;
    std::string recordingDir;
    std::string experimentDir = "../recordings/test_01/experiments/baseline";
    float boardWidth = 200;
    int cameraIndex = 0;
    int cameraWidth = 1280;
    int cameraHeight = 720;
    int cameraFps = 30;

    int detector = 2;
    int features = 100;
    float referenceScale = 1;
    float frameScale = 1;
    int matcher = 0;
    int flannTrees = 4;
    int flannChecks = 32;
    int trackFrames = 1;
    int trackCycle = 1;
    int roi = 1;
    float roiMargin = 0.20f;
    int roiRecovery = 3;
    int threaded = 1;
    int maxPoseAge = 500;
    int printStats = 1;
    int logCsv = 0;
    int poseSmoothing = 1; //0 = raw poses, 1 = exponential smoothing
    float poseAlpha = 0.70f; //1 = no smoothing; lower = smoother and slower
    int refinePose = 1; //Refine solvePnP using RANSAC inlier correspondences
    int angleAsift = 1; //0 = regular detector, 1 = switch mode 2 to full ASIFT when oblique
    float asiftAngle = 75.0f; //Board normal vs camera optical axis, in degrees


    int mode = 0;
    int recordSeconds = 5;
    int recordGrayscale = 1; //Save grayscale PNGs for faster, smaller lossless recordings
    int recordPngCompression = 0; //0 = fast, larger images; 1-9 = smaller but slower
    int recordQueueSize = 90; //Bound the asynchronous writer queue
    int offlineDetector = 1;
    int offlineFeatures = 1000;
    float offlineReferenceScale = 1;
    float offlineFrameScale = 1;
    int offlineMatcher = 2;
    int offlineFlannTrees = 8;
    int offlineFlannChecks = 256;

    //Game and lighting (live mode only).
    int gameEnabled = 1, showAxes = 0, mirrorView = 1, showPath = 1;
    float pathWidth = 1.5f;
    std::string mazeFile = "../maps/map.level";
    float ballRadius = 2.2f, wallHeight = 5.0f;
    float ballGravity = 1000.0f, ballDamping = 4.0f, wallBounce = 0.20f;
    float maxBallSpeed = 160.0f, physicsHz = 120.0f, respawnSeconds = 3.0f;
    float lightX = 120.0f, lightY = 140.0f, lightZ = -200.0f;
    float ambientLight = 0.30f, diffuseLight = 0.80f;
};

bool validateConfig(AppConfig config);
