#include "rendering/labyrinth.hpp"
#include "rendering/geometry.hpp"
#include "shader.hpp"
#include <vector>

using namespace std;
using namespace cv;

MeshBuffer uploadMesh(vector<float> vertices) {
    MeshBuffer mesh;
    mesh.count = (GLsizei)vertices.size() / 9;
    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    // Each vertex has three values for position, normal and colour.
    for (int i = 0; i < 3; i++) {
        glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(size_t)(3 * i * sizeof(float)));
        glEnableVertexAttribArray(i);
    }
    return mesh;
}

LabyrinthRenderer createLabyrinthRenderer(const MazeLevel& maze, const AppConfig& config) {
    LabyrinthRenderer renderer;
    renderer.shader = loadShaderProgram("../shaders/maze.vert", "../shaders/maze.frag");
    if (!renderer.shader) {
        return renderer;
    }
    renderer.modelLocation = glGetUniformLocation(renderer.shader, "model");
    renderer.poseLocation = glGetUniformLocation(renderer.shader, "pose");
    renderer.projectionLocation = glGetUniformLocation(renderer.shader, "projection");
    renderer.lightLocation = glGetUniformLocation(renderer.shader, "lightPosition");
    renderer.ambientLocation = glGetUniformLocation(renderer.shader, "ambientLight");
    renderer.diffuseLocation = glGetUniformLocation(renderer.shader, "diffuseLight");
    vector<float> boardVertices = createMazeVertices(maze, config.wallHeight);
    if (config.showPath) {
        vector<float> pathVertices = createPathVertices(maze, config.pathWidth);
        boardVertices.insert(boardVertices.end(), pathVertices.begin(), pathVertices.end());
    }
    renderer.board = uploadMesh(boardVertices);
    renderer.marble = uploadMesh(createMarbleVertices(config.ballRadius));
    return renderer;
}

void drawLabyrinth(const LabyrinthRenderer& renderer, const GameState& game, const AppConfig& config, Matx44f pose, Matx44f projection) {
    glEnable(GL_DEPTH_TEST);
    glUseProgram(renderer.shader);
    glUniformMatrix4fv(renderer.poseLocation, 1, GL_TRUE, pose.val);
    glUniformMatrix4fv(renderer.projectionLocation, 1, GL_TRUE, projection.val);
    glUniform3f(renderer.lightLocation, config.lightX, config.lightY, config.lightZ);
    glUniform1f(renderer.ambientLocation, config.ambientLight);
    glUniform1f(renderer.diffuseLocation, config.diffuseLight);
    Matx44f model = Matx44f::eye();
    glUniformMatrix4fv(renderer.modelLocation, 1, GL_TRUE, model.val);
    glBindVertexArray(renderer.board.vao);
    glDrawArrays(GL_TRIANGLES, 0, renderer.board.count);

    if (game.phase == READY) {
        return;
    }
    model(0,3) = game.ball.position.x;
    model(1,3) = game.ball.position.y;
    model(2,3) = -config.ballRadius - 0.6f;
    glUniformMatrix4fv(renderer.modelLocation, 1, GL_TRUE, model.val);
    glBindVertexArray(renderer.marble.vao);
    glDrawArrays(GL_TRIANGLES, 0, renderer.marble.count);
}

void cleanupLabyrinth(const LabyrinthRenderer& renderer) {
    glDeleteBuffers(1, &renderer.board.vbo);
    glDeleteVertexArrays(1, &renderer.board.vao);
    glDeleteBuffers(1, &renderer.marble.vbo);
    glDeleteVertexArrays(1, &renderer.marble.vao);
    glDeleteProgram(renderer.shader);
}
