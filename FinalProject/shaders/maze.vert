#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 vertexColor;

uniform mat4 model;      //Object -> physical board
uniform mat4 pose;       //Physical board -> OpenGL camera
uniform mat4 projection;

out vec3 cameraPosition;
out vec3 cameraNormal;
out vec3 surfaceColor;

void main() {
    // Move the vertex from the maze into camera coordinates.
    vec4 world = pose * model * vec4(position, 1.0);
    cameraPosition = world.xyz;
    cameraNormal = normalize(mat3(pose * model) * normal);
    surfaceColor = vertexColor;
    gl_Position = projection * world;
}
