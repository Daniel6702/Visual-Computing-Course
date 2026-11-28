# Final Project – AR Marble Maze

An augmented reality marble maze game that uses natural feature tracking to align a virtual maze with a physical reference image. The player controls the marble by tilting the image.

## Requirements

- CMake
- C++ compiler
- Webcam

OpenCV, GLFW, and GLAD are located as installed packages using CMake's "find_package". If unavailable, the Git submodules in the shared `external/` directory are used instead (see instructions below).


## Get Source

Clone the repository:

```bash
git clone https://github.com/Daniel6702/Visual-Computing-Course.git
cd Visual-Computing-Course/
```

If the required libraries are not already installed, download the submodules:

```bash
git submodule update --init external/opencv external/glfw external/glad
```

If the repository is already provided, only the submodule command is necessary.

## Build

From the repository root:

```bash
cmake -S FinalProject -B FinalProject/build -DCMAKE_BUILD_TYPE=Release
cmake --build FinalProject/build --parallel 4
```

If the OpenCV submodule is used, it is built automatically during the first configuration (this takes a while).

## Run

```bash
cd FinalProject/build
./FinalProject
```

## Configuration

All application parameters are configured in `FinalProject/src/main.cpp`.

Before running, adjust the camera index, calibration file, reference image, and physical width of the reference image in millimetres. The camera calibration must correspond to the camera and capture resolution being used.

## Controls

- `Space` – Start or restart the game.
- `Backspace` – Reset the game.
- `R` – Record camera frames for evaluation.
- `Esc` – Close the application.

## Evaluation

Three operating modes are available through the `mode` parameter:

- `0` – Live gameplay and recording.
- `1` – Offline reference pose estimation.
- `2` – Replay a recording with its original timings.

Configuration parameters can also be overridden using a YAML file:

```bash
./FinalProject config.yml
```