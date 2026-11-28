#include "game/level.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>

using namespace std;
using namespace cv;

MazeLevel loadMaze(string path, float boardWidth, float boardHeight) {
    MazeLevel maze;
    ifstream file(path);
    if (!file) {cerr << "Cannot open maze: " << path << endl; return maze;}

    string type;
    while (file >> type) {
        if (type[0] == '#') {string ignored; getline(file, ignored); continue;}
        if (type == "size") file >> maze.width >> maze.height;
        else if (type == "start") file >> maze.start.x >> maze.start.y;
        else if (type == "goal") file >> maze.goal.x >> maze.goal.y >> maze.goalRadius;
        else if (type == "wall") {
            Wall wall;
            file >> wall.rect.x >> wall.rect.y >> wall.rect.width >> wall.rect.height;
            maze.walls.push_back(wall);
        } else if (type == "hole") {
            Hole hole;
            file >> hole.center.x >> hole.center.y >> hole.radius;
            maze.holes.push_back(hole);
        } else if (type == "path") {
            Point2f point;
            file >> point.x >> point.y;
            maze.path.push_back(point);
        } else {cerr << "Unknown maze entry: " << type << endl; return {};}
        if (!file) {cerr << "Invalid maze file: " << path << endl; return {};}
    }
    if (maze.width <= 0 || maze.height <= 0 || maze.walls.empty()) return {};

    //Preserve the level's aspect ratio when mapped onto the physical target.
    float scale = min(boardWidth / maze.width, boardHeight / maze.height);
    float dx = (boardWidth - maze.width * scale) * 0.5f;
    float dy = (boardHeight - maze.height * scale) * 0.5f;
    maze.start = {dx + maze.start.x * scale, dy + maze.start.y * scale};
    maze.goal = {dx + maze.goal.x * scale, dy + maze.goal.y * scale};
    maze.goalRadius *= scale;
    for (Wall& wall : maze.walls) wall.rect = Rect2f(dx + wall.rect.x * scale, dy + wall.rect.y * scale, wall.rect.width * scale, wall.rect.height * scale);
    for (Hole& hole : maze.holes) {hole.center = {dx + hole.center.x * scale, dy + hole.center.y * scale}; hole.radius *= scale;}
    for (Point2f& point : maze.path) point = {dx + point.x * scale, dy + point.y * scale};
    maze.width = boardWidth;
    maze.height = boardHeight;
    return maze;
}
