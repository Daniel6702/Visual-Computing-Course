#include "app/run.hpp"
#include "app/worker.hpp"
#include "ar_matrices.hpp"
#include "background_renderer.hpp"
#include "calibration.hpp"
#include "opengl_boilerplate.hpp"
#include "game/game.hpp"
#include "game/level.hpp"
#include "rendering/labyrinth.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <opencv2/opencv.hpp>
#include <iostream>

using namespace std;
using namespace cv;
using namespace std::chrono;

int runLive(AppConfig config) {
    Mat reference = imread(config.referenceImage);
    Calibration calibration = loadCalibration(config.calibrationFile);
    TargetTracker tracker = createTracker(reference, config);
    MazeLevel maze = loadMaze(config.mazeFile, tracker.width, tracker.height);
    if (maze.width == 0) {
        cerr << "Could not load maze" << endl;
        return -1;
    }

    VideoCapture camera(config.cameraIndex, CAP_V4L2);
    camera.set(CAP_PROP_FOURCC, VideoWriter::fourcc('M', 'J', 'P', 'G'));
    camera.set(CAP_PROP_FRAME_WIDTH, config.cameraWidth);
    camera.set(CAP_PROP_FRAME_HEIGHT, config.cameraHeight);
    camera.set(CAP_PROP_FPS, config.cameraFps);
    Mat frame;
    camera >> frame;
    if (frame.empty()) {
        cerr << "Could not capture camera frame" << endl;
        return -1;
    }
    cout << "Camera: " << frame.cols << " x " << frame.rows << endl;

    //same camera setup for every frame, so we only need these maps once
    Mat mapX, mapY;
    initUndistortRectifyMap(calibration.cameraMatrix, calibration.distCoeffs, Mat(), calibration.cameraMatrix, frame.size(), CV_16SC2, mapX, mapY);
    Matx44f projection = getProjectionMatrix(calibration.cameraMatrix, frame.size());
    // Mirror the virtual maze along with the camera image.
    if (config.mirrorView) {
        for (int col = 0; col < 4; col++) {
            projection(0, col) *= -1;
        }
    }
    GLFWwindow* window = setupGL(frame.cols / 2, frame.rows / 2);
    if (!window) {
        return -1;
    }
    BackgroundRenderer background = createBackground(frame, config.mirrorView);
    LabyrinthRenderer renderer = createLabyrinthRenderer(maze, config);
    if (!renderer.shader || !background.shader) {
        cerr << "Could not load shaders" << endl;
        return -1;
    }

    SessionRecorder recorder(config.recordingDir);
    TrackingWorker worker(tracker, calibration.cameraMatrix, config, &recorder);
    TrackingUpdate newest;
    TrackingResult filteredPose;
    int frameNumber = 0, filteredVersion = 0;
    bool previousR = false, previousSpace = false, previousReset = false;
    GameState game;
    string previousTitle;
    auto previousFrameTime = Clock::now();
    cout << "SPACE: start/restart | BACKSPACE: reset | R: record " << config.recordSeconds << " seconds | ESC: exit" << endl;

    while (!glfwWindowShouldClose(window) && glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS) {
        camera >> frame;
        if (frame.empty()) {
            break;
        }
        Mat undistorted;
        remap(frame, undistorted, mapX, mapY, INTER_LINEAR);
        auto frameTime = Clock::now();

        bool pressedR = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        if (pressedR && !previousR && !recorder.hasStarted()) {
            recorder.start(reference, calibration.cameraMatrix, config, frame.size(), frameTime);
        }
        previousR = pressedR;
        
        // Tracking uses the original, undistorted image, not the mirrored display.
        if (frameNumber % config.trackCycle < config.trackFrames) {
            worker.submit(undistorted, frameNumber, frameTime);
        }
        // Use the newest completed pose, even if it belongs to an earlier frame.
        newest = worker.latest();
        // We can draw several frames before the tracker gives us a new pose. Only smooth it once.
        if (newest.version != filteredVersion) {
            filteredPose = smoothPose(newest.sample.result, filteredPose, config.poseSmoothing ? config.poseAlpha : 1.0f);
            filteredVersion = newest.version;
        }

        double ageMs = newest.sample.frameNumber < 0 ? -1 : duration<double, milli>(Clock::now() - newest.sample.frameTime).count();
        bool poseShown = newest.sample.frameNumber >= 0 && newest.sample.result.found && (!config.maxPoseAge || ageMs <= config.maxPoseAge);
        if (!poseShown && config.maxPoseAge && ageMs > config.maxPoseAge) {
            filteredPose = TrackingResult{};
        }
        TrackingSample displayed = newest.sample;
        if (poseShown) {
            displayed.result = filteredPose;
        }
        float dt = duration<float>(frameTime - previousFrameTime).count();
        previousFrameTime = frameTime;
        bool space = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        bool reset = glfwGetKey(window, GLFW_KEY_BACKSPACE) == GLFW_PRESS;
        if (reset && !previousReset) {
            game = GameState{};
        }
        if (space && !previousSpace && poseShown && (game.phase == READY || game.phase == WON)) {
            game = startGame(maze, displayed.result.rvec);
        }
        previousSpace = space;
        previousReset = reset;
        game = updateGame(game, maze, config, poseShown ? displayed.result.rvec : Mat(), dt, poseShown);
        string title = gameTitle(game, poseShown);
        if (title != previousTitle) {
            glfwSetWindowTitle(window, title.c_str());
            previousTitle = title;
        }

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawBackground(background, undistorted);
        if (poseShown) {
            Matx44f pose = getPoseMatrix(displayed.result.rvec, displayed.result.tvec);
            drawLabyrinth(renderer, game, config, pose, projection);
        }
        glfwSwapBuffers(window);
        glfwPollEvents();

        if (recorder.isRecording()) {
            recorder.addFrame(undistorted, frameNumber, frameTime, displayed, poseShown, ageMs);
        }
        frameNumber++;
    }

    worker.finish(); //tracking results are complete before the recorder writes the CSV.
    recorder.finish();
    cleanupLabyrinth(renderer);
    cleanupBackground(background);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
