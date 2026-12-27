#include "shader.h"
#include "engine/files.h"
#include <glad/glad.h>
#include <stdexcept>
#include <string>

static GLuint compile(GLenum type, const std::string& name) {
    std::string text = readFile(shaderPath(name));

    GLuint shader = glCreateShader(type);
    const char* code = text.c_str();
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof log, nullptr, log);
        throw std::runtime_error(name + " does not compile:\n" + log);
    }
    return shader;
}

Shader::Shader(const std::string& vertexName, const std::string& fragmentName) {
    GLuint vertex = compile(GL_VERTEX_SHADER, vertexName);
    GLuint fragment = compile(GL_FRAGMENT_SHADER, fragmentName);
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

void Shader::set(const char* name, const glm::mat4& matrix) const {
    glProgramUniformMatrix4fv(id, glGetUniformLocation(id, name), 1, GL_FALSE, &matrix[0][0]);
}

void Shader::set(const char* name, glm::vec4 value) const {
    glProgramUniform4f(id, glGetUniformLocation(id, name), value.x, value.y, value.z, value.w);
}

void Shader::set(const char* name, glm::vec2 value) const {
    glProgramUniform2f(id, glGetUniformLocation(id, name), value.x, value.y);
}

void Shader::set(const char* name, glm::vec3 value) const {
    glProgramUniform3f(id, glGetUniformLocation(id, name), value.x, value.y, value.z);
}

void Shader::set(const char* name, float value) const {
    glProgramUniform1f(id, glGetUniformLocation(id, name), value);
}
