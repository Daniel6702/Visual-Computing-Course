#include "app/config.hpp"
#include "app/config_file.hpp"
#include <iostream>
#include <exception>
#include "app/run.hpp"

using namespace std;

AppConfig getConfig() {
    AppConfig c;

    //paths
    c.referenceImage = "../data/imgs/cookbook3.jpg";
    c.calibrationFile = "../data/calibrations/calibration_i_720p.yml";
    c.recordingDir = "../recordings/moving_02";
    c.experimentDir = "../recordings/moving_02/experiments/baseline";//Mode 2 output folder
    c.boardWidth = 190.0f;

    //camera
    c.cameraIndex = 0; //0 = integrated, 4 = pixel phone
    c.cameraWidth = 1280;
    c.cameraHeight = 720;
    c.cameraFps = 30;

    //Feature detection
    c.detector = 2; //0 = SIFT, 1 = ASIFT both images, 2 = ASIFT reference only
    c.features = 200; //Maximum SIFT features per affine view (0 = unlimited)
    c.referenceScale = 0.6f; //resolution scale for reference detection
    c.frameScale = 0.5f; //resolution scale for frame feature detection 

    //Matching
    c.matcher = 3; //0 = original BF, 1 = reverse BF, 2 = FLANN KD-tree, 3 = FLANN k-means
    c.flannTrees = 2;
    c.flannChecks = 8;
    c.trackFrames = 1; //3/4, 2/3, 1/2, etc.
    c.trackCycle = 1;
    //roi
    c.roi = 1;
    c.roiMargin = 0.0f;
    c.roiRecovery = 2;

    c.threaded = 1;
    c.maxPoseAge = 300;
    c.printStats = 0;
    c.logCsv = 0;

    //Pose quality
    c.poseSmoothing = 1; //0 = off, 1 = exponential rotation/translation smoothing
    c.poseAlpha = 0.4f; //1 = raw pose, smaller = more stable but more delay
    c.refinePose = 1; //0 = ordinary solvePnP, 1 = Levenberg-Marquardt refinement
    c.angleAsift = 1; //Only for detector=2: use full ASIFT on steep camera views
    c.asiftAngle = 89.0f; //0 = frontal, 90 = edge-on; return to SIFT 5 degrees lower


    //Evaluation. MODE=0 live recording, 1 full-ASIFT offline reference, 2 replay real-time settings offline.
    c.mode = 0;
    c.recordSeconds = 30; //Longer experiments are supported
    c.recordGrayscale = 1; //Lossless grayscale PNGs (smaller/faster than color)
    c.recordPngCompression = 0; //Fastest lossless PNG: larger files but avoids writer backlog
    c.recordQueueSize = 90; //Max queued frames before dropping with a warning
    c.offlineDetector = 1; //Full ASIFT on both images, every saved frame
    c.offlineFeatures = 1000; //0 = unlimited; very expensive with full ASIFT
    c.offlineReferenceScale = 1.0f; //May exceed 1 for upscaling; cannot recover lost detail
    c.offlineFrameScale = 1.0f;
    c.offlineMatcher = 2; //Cached FLANN KD-tree; 0 = exact BF (possibly extremely slow)
    c.offlineFlannTrees = 8;
    c.offlineFlannChecks = 256;

    //Game. SPACE starts/restarts, BACKSPACE resets; R still records, ESC exits.
    c.gameEnabled = 1; //0 = tracking axes only, 1 = marble labyrinth
    c.mirrorView = 1; //0 = normal camera view, 1 = mirror both camera image and AR horizontally
    c.showAxes = 0; //Show tracking axes and board outline as well
    c.showPath = 1; //0 = hidden, 1 = draw pink route from map.xml
    c.pathWidth = 1.5f; //Route ribbon width in millimetres
    c.mazeFile = "../data/maps/map.level";
    c.ballRadius = 4.4f; //Millimetres, with BOARD_WIDTH=200 mm
    c.wallHeight = 3.0f;
    c.ballGravity = 1000.0f; //Higher acceleration for quicker response to tilt
    c.ballDamping = 4.0f; //Stronger velocity damping for quicker stopping
    c.wallBounce = 0.20f; //0 = no bounce, 1 = elastic
    c.maxBallSpeed = 160.0f; //mm/s
    c.physicsHz = 120.0f; //Fixed physics updates per second
    c.respawnSeconds = 3.0f;

    //Point light in OpenGL camera coordinates (millimetres).
    c.lightX = 120.0f;
    c.lightY = 140.0f;
    c.lightZ = -200.0f;
    c.ambientLight = 0.30f;
    c.diffuseLight = 0.80f;

    return c;
}

int main(int argc, char* argv[]) {
    AppConfig config = getConfig();

    if (argc > 2) {
        return -1;
    }

    if (argc == 2) {
        config = loadConfigFile(argv[1], config);
    } 

    if (!validateConfig(config)) return -1;
    if (config.mode == 0) return runLive(config);
    if (config.mode == 1) return runOffline(config);
    return runReplay(config);
}
