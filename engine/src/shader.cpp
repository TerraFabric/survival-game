#include "shader.h"
#include <glad/glad.h>
#include <stdexcept>
#include <string>

static GLuint compile(GLenum type, const char* code) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof log, nullptr, log);
        throw std::runtime_error(std::string("Shader does not compile:\n") + log);
    }
    return shader;
}

Shader::Shader(const char* vertexCode, const char* fragmentCode) {
    GLuint vertex = compile(GL_VERTEX_SHADER, vertexCode);
    GLuint fragment = compile(GL_FRAGMENT_SHADER, fragmentCode);
    id = glCreateProgram();
    glAttachShader(id, vertex);
    glAttachShader(id, fragment);
    glLinkProgram(id);
    glDeleteShader(vertex); // the program keeps what it needs
    glDeleteShader(fragment);

    GLint ok = 0;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(id, sizeof log, nullptr, log);
        throw std::runtime_error(std::string("Shader does not link:\n") + log);
    }
}

Shader::~Shader() { glDeleteProgram(id); }

void Shader::use() const { glUseProgram(id); }

void Shader::set(const char* name, float x, float y) const {
    glProgramUniform2f(id, glGetUniformLocation(id, name), x, y);
}
