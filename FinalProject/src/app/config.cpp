#include "app/config.hpp"
#include <iostream>
#include <cmath>

bool validateConfig(AppConfig config) {
    bool valid = config.referenceScale > 0 && config.frameScale > 0 && config.offlineReferenceScale > 0 && config.offlineFrameScale > 0;
    valid &= config.detector >= 0 && config.detector <= 2 && config.offlineDetector >= 0 && config.offlineDetector <= 2;
    valid &= config.features >= 0 && config.offlineFeatures >= 0;
    valid &= config.matcher >= 0 && config.matcher <= 3 && config.offlineMatcher >= 0 && config.offlineMatcher <= 3;
    valid &= config.flannTrees >= 1 && config.flannChecks >= 1 && config.offlineFlannTrees >= 1 && config.offlineFlannChecks >= 1;
    valid &= config.trackFrames >= 1 && config.trackCycle >= config.trackFrames;
    valid &= std::isfinite(config.roiMargin) && config.roiMargin > -0.5f && config.roiMargin <= 2.0f && config.roiRecovery >= 1 && config.maxPoseAge >= 0;
    valid &= (config.poseSmoothing == 0 || config.poseSmoothing == 1) && config.poseAlpha > 0 && config.poseAlpha <= 1;
    valid &= (config.refinePose == 0 || config.refinePose == 1) && (config.angleAsift == 0 || config.angleAsift == 1);
    valid &= config.asiftAngle >= 0 && config.asiftAngle <= 90;
    valid &= (config.roi == 0 || config.roi == 1) && (config.threaded == 0 || config.threaded == 1);
    valid &= config.mode >= 0 && config.mode <= 2 && config.recordSeconds >= 1;
    valid &= (config.mode != 2 || !config.experimentDir.empty()) && (config.recordGrayscale == 0 || config.recordGrayscale == 1);
    valid &= config.recordQueueSize >= 1 && config.recordQueueSize <= 2000;
    valid &= config.recordPngCompression >= 0 && config.recordPngCompression <= 9;
    valid &= (config.gameEnabled == 0 || config.gameEnabled == 1) && (config.showAxes == 0 || config.showAxes == 1) && (config.mirrorView == 0 || config.mirrorView == 1);
    valid &= (config.showPath == 0 || config.showPath == 1) && config.pathWidth > 0;
    valid &= config.ballRadius > 0 && config.wallHeight > 0 && config.ballGravity >= 0;
    valid &= config.ballDamping >= 0 && config.wallBounce >= 0 && config.wallBounce <= 1;
    valid &= config.maxBallSpeed > 0 && config.physicsHz >= 30 && config.respawnSeconds >= 0;
    valid &= config.ambientLight >= 0 && config.diffuseLight >= 0;
    if (!valid) std::cerr << "Invalid settings in main.cpp" << std::endl;
    return valid;
}
