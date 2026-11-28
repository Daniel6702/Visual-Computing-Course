#include "app/config_file.hpp"

using namespace std;
using namespace cv;

// Keep the default value when a setting is not listed in the YAML file.
template <typename T>
T readSetting(FileNode settings, string name, T value) {
    FileNode node = settings[name];
    if (!node.empty()) {
        node >> value;
    }
    return value;
}

AppConfig loadConfigFile(string filename, AppConfig config) {
    FileStorage file(filename, FileStorage::READ);
    FileNode settings = file["app_config"];
    if (settings.empty()) {
        settings = file.root();
    }

    config.referenceImage = readSetting(settings, "referenceImage", config.referenceImage);
    config.calibrationFile = readSetting(settings, "calibrationFile", config.calibrationFile);
    config.recordingDir = readSetting(settings, "recordingDir", config.recordingDir);
    config.experimentDir = readSetting(settings, "experimentDir", config.experimentDir);
    config.boardWidth = readSetting(settings, "boardWidth", config.boardWidth);
    config.cameraIndex = readSetting(settings, "cameraIndex", config.cameraIndex);
    config.cameraWidth = readSetting(settings, "cameraWidth", config.cameraWidth);
    config.cameraHeight = readSetting(settings, "cameraHeight", config.cameraHeight);
    config.cameraFps = readSetting(settings, "cameraFps", config.cameraFps);
    config.detector = readSetting(settings, "detector", config.detector);
    config.features = readSetting(settings, "features", config.features);
    config.referenceScale = readSetting(settings, "referenceScale", config.referenceScale);
    config.frameScale = readSetting(settings, "frameScale", config.frameScale);
    config.matcher = readSetting(settings, "matcher", config.matcher);
    config.flannTrees = readSetting(settings, "flannTrees", config.flannTrees);
    config.flannChecks = readSetting(settings, "flannChecks", config.flannChecks);
    config.trackFrames = readSetting(settings, "trackFrames", config.trackFrames);
    config.trackCycle = readSetting(settings, "trackCycle", config.trackCycle);
    config.roi = readSetting(settings, "roi", config.roi);
    config.roiMargin = readSetting(settings, "roiMargin", config.roiMargin);
    config.roiRecovery = readSetting(settings, "roiRecovery", config.roiRecovery);
    config.threaded = readSetting(settings, "threaded", config.threaded);
    config.maxPoseAge = readSetting(settings, "maxPoseAge", config.maxPoseAge);
    config.poseSmoothing = readSetting(settings, "poseSmoothing", config.poseSmoothing);
    config.poseAlpha = readSetting(settings, "poseAlpha", config.poseAlpha);
    config.refinePose = readSetting(settings, "refinePose", config.refinePose);
    config.angleAsift = readSetting(settings, "angleAsift", config.angleAsift);
    config.asiftAngle = readSetting(settings, "asiftAngle", config.asiftAngle);
    config.mode = readSetting(settings, "mode", config.mode);
    config.recordSeconds = readSetting(settings, "recordSeconds", config.recordSeconds);
    config.recordGrayscale = readSetting(settings, "recordGrayscale", config.recordGrayscale);
    config.recordPngCompression = readSetting(settings, "recordPngCompression", config.recordPngCompression);
    config.recordQueueSize = readSetting(settings, "recordQueueSize", config.recordQueueSize);
    config.offlineDetector = readSetting(settings, "offlineDetector", config.offlineDetector);
    config.offlineFeatures = readSetting(settings, "offlineFeatures", config.offlineFeatures);
    config.offlineReferenceScale = readSetting(settings, "offlineReferenceScale", config.offlineReferenceScale);
    config.offlineFrameScale = readSetting(settings, "offlineFrameScale", config.offlineFrameScale);
    config.offlineMatcher = readSetting(settings, "offlineMatcher", config.offlineMatcher);
    config.offlineFlannTrees = readSetting(settings, "offlineFlannTrees", config.offlineFlannTrees);
    config.offlineFlannChecks = readSetting(settings, "offlineFlannChecks", config.offlineFlannChecks);
    config.mirrorView = readSetting(settings, "mirrorView", config.mirrorView);
    config.showPath = readSetting(settings, "showPath", config.showPath);
    config.pathWidth = readSetting(settings, "pathWidth", config.pathWidth);
    config.mazeFile = readSetting(settings, "mazeFile", config.mazeFile);
    config.ballRadius = readSetting(settings, "ballRadius", config.ballRadius);
    config.wallHeight = readSetting(settings, "wallHeight", config.wallHeight);
    config.ballGravity = readSetting(settings, "ballGravity", config.ballGravity);
    config.ballDamping = readSetting(settings, "ballDamping", config.ballDamping);
    config.wallBounce = readSetting(settings, "wallBounce", config.wallBounce);
    config.maxBallSpeed = readSetting(settings, "maxBallSpeed", config.maxBallSpeed);
    config.physicsHz = readSetting(settings, "physicsHz", config.physicsHz);
    config.respawnSeconds = readSetting(settings, "respawnSeconds", config.respawnSeconds);
    config.lightX = readSetting(settings, "lightX", config.lightX);
    config.lightY = readSetting(settings, "lightY", config.lightY);
    config.lightZ = readSetting(settings, "lightZ", config.lightZ);
    config.ambientLight = readSetting(settings, "ambientLight", config.ambientLight);
    config.diffuseLight = readSetting(settings, "diffuseLight", config.diffuseLight);
    return config;
}

// Save the settings alongside the recording so the experiment can be repeated.
void writeAppConfig(FileStorage& file, AppConfig config) {
    file << "app_config" << "{";
    file << "referenceImage" << config.referenceImage;
    file << "calibrationFile" << config.calibrationFile;
    file << "recordingDir" << config.recordingDir;
    file << "experimentDir" << config.experimentDir;
    file << "boardWidth" << config.boardWidth;
    file << "cameraIndex" << config.cameraIndex;
    file << "cameraWidth" << config.cameraWidth;
    file << "cameraHeight" << config.cameraHeight;
    file << "cameraFps" << config.cameraFps;
    file << "detector" << config.detector;
    file << "features" << config.features;
    file << "referenceScale" << config.referenceScale;
    file << "frameScale" << config.frameScale;
    file << "matcher" << config.matcher;
    file << "flannTrees" << config.flannTrees;
    file << "flannChecks" << config.flannChecks;
    file << "trackFrames" << config.trackFrames;
    file << "trackCycle" << config.trackCycle;
    file << "roi" << config.roi;
    file << "roiMargin" << config.roiMargin;
    file << "roiRecovery" << config.roiRecovery;
    file << "threaded" << config.threaded;
    file << "maxPoseAge" << config.maxPoseAge;
    file << "poseSmoothing" << config.poseSmoothing;
    file << "poseAlpha" << config.poseAlpha;
    file << "refinePose" << config.refinePose;
    file << "angleAsift" << config.angleAsift;
    file << "asiftAngle" << config.asiftAngle;
    file << "mode" << config.mode;
    file << "recordSeconds" << config.recordSeconds;
    file << "recordGrayscale" << config.recordGrayscale;
    file << "recordPngCompression" << config.recordPngCompression;
    file << "recordQueueSize" << config.recordQueueSize;
    file << "offlineDetector" << config.offlineDetector;
    file << "offlineFeatures" << config.offlineFeatures;
    file << "offlineReferenceScale" << config.offlineReferenceScale;
    file << "offlineFrameScale" << config.offlineFrameScale;
    file << "offlineMatcher" << config.offlineMatcher;
    file << "offlineFlannTrees" << config.offlineFlannTrees;
    file << "offlineFlannChecks" << config.offlineFlannChecks;
    file << "mirrorView" << config.mirrorView;
    file << "showPath" << config.showPath;
    file << "pathWidth" << config.pathWidth;
    file << "mazeFile" << config.mazeFile;
    file << "ballRadius" << config.ballRadius;
    file << "wallHeight" << config.wallHeight;
    file << "ballGravity" << config.ballGravity;
    file << "ballDamping" << config.ballDamping;
    file << "wallBounce" << config.wallBounce;
    file << "maxBallSpeed" << config.maxBallSpeed;
    file << "physicsHz" << config.physicsHz;
    file << "respawnSeconds" << config.respawnSeconds;
    file << "lightX" << config.lightX;
    file << "lightY" << config.lightY;
    file << "lightZ" << config.lightZ;
    file << "ambientLight" << config.ambientLight;
    file << "diffuseLight" << config.diffuseLight;
    file << "}";
}
