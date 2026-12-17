#include "shader.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

string readShader(string path) {
    //load shader files
    ifstream file(path);

    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

GLuint compileShader(GLenum type, string source) {
    //for creating each type of shader program based on the source
    GLuint shader = glCreateShader(type);
    char const* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    return shader;
}

GLuint loadShaderProgram(string vertexPath, string fragmentPath) {
    string vertexSource = readShader(vertexPath);
    string fragmentSource = readShader(fragmentPath);

    GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    GLuint program = glCreateProgram();
    //combine the vertex and fragment shaders into one program
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    return program;
}
