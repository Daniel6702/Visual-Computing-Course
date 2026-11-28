# AR Marble Labyrinth

A physical reference image is tracked with SIFT or Affine-SIFT. The pose of the image is used to draw a virtual maze and control the marble by tilting the image.

## Build

From the repository root, initialize the OpenCV, GLFW and GLAD submodules:

```sh
git submodule update --init --recursive
cmake -S FinalProject -B FinalProject/build -DCMAKE_BUILD_TYPE=Release
cmake --build FinalProject/build -j
cd FinalProject/build
./FinalProject
```

The first CMake configuration builds OpenCV if it has not already been built. A C++20 compiler and the GLFW/OpenGL development dependencies are required. The camera capture uses V4L2 on Linux.

## Settings and controls

Settings are in `src/main.cpp`. Choose the camera index, calibration, reference image and its physical width in millimetres. Use a calibration matching the camera resolution. The reference image's aspect ratio determines its physical height. The maze is defined in `data/maps/map.level`; `map.xml` is its editable drawing.

- Space: start or restart the game.
- Backspace: reset the game.
- R: record a sequence of camera frames for evaluation.
- Escape: exit.

## Evaluation

Set `mode` in `src/main.cpp`, or pass a YAML configuration file as the first argument (OpenCV YAML format, with `%YAML:1.0` at the top). The settings not specified in the YAML file use the defaults from `main.cpp`.

- `0`: live tracking and gameplay; press R to record.
- `1`: process the recording offline and write `reference_poses.csv`.
- `2`: replay the recorded frame sequence with its original timing and write `replay_tracking.csv` and `replay_frames.csv` to `experimentDir`.

Run from the build directory so relative paths resolve correctly. Use a new recording/experiment directory for each run. The recording and experiment CSVs retain the timing, tracking and pose fields used for evaluation.
