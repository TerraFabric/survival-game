#include "vox/rendering/Shader.h"

#include <glad/gl.h>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace vox
{
    Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath)
    {
        auto vertexShaderSource = ReadFile(vertexPath);
        auto fragmentShaderSource = ReadFile(fragmentPath);

        GLuint vertexShader = CompileShader(vertexShaderSource, GL_VERTEX_SHADER);
        GLuint fragmentShader = CompileShader(fragmentShaderSource, GL_FRAGMENT_SHADER);

        m_ID = glCreateProgram();
        glAttachShader(m_ID, vertexShader);
        glAttachShader(m_ID, fragmentShader);
        glLinkProgram(m_ID);

        GLint success;
        glGetProgramiv(m_ID, GL_LINK_STATUS, &success);
        if (!success)
        {
            char infoLog[512];
            glGetProgramInfoLog(m_ID, 512, nullptr, infoLog);
            throw std::runtime_error(std::string("Shader program linking failed: ") + infoLog);
        }

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
    }

    Shader::~Shader()
    {
        glDeleteProgram(m_ID);
    }

    void Shader::Use() const
    {
        glUseProgram(m_ID);
    }

    void Shader::Set(const char* name, const glm::mat4& value) const
    {
        glProgramUniformMatrix4fv(m_ID, GetUniformLocation(name), 1, GL_FALSE, &value[0][0]);
    }

    void Shader::Set(const char* name, glm::vec2 value) const
    {
        glProgramUniform2fv(m_ID, GetUniformLocation(name), 1, &value[0]);
    }

    void Shader::Set(const char* name, glm::vec3 value) const
    {
        glProgramUniform3fv(m_ID, GetUniformLocation(name), 1, &value[0]);
    }

    void Shader::Set(const char* name, glm::vec4 value) const
    {
        glProgramUniform4fv(m_ID, GetUniformLocation(name), 1, &value[0]);
    }

    void Shader::Set(const char* name, float value) const
    {
        glProgramUniform1f(m_ID, GetUniformLocation(name), value);
    }

    void Shader::Set(const char* name, int value) const
    {
        glProgramUniform1i(m_ID, GetUniformLocation(name), value);
    }

    void Shader::Set(const char* name, bool value) const
    {
        glProgramUniform1i(m_ID, GetUniformLocation(name), value);
    }

    std::string Shader::ReadFile(const std::string& filePath)
    {
        std::ifstream file(filePath);
        if (!file.is_open())
        {
            throw std::runtime_error("Failed to open shader file: " + filePath);
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    unsigned int Shader::CompileShader(const std::string& source, unsigned int shaderType)
    {
        GLuint shader = glCreateShader(shaderType);
        const char* sourceCStr = source.c_str();
        glShaderSource(shader, 1, &sourceCStr, nullptr);
        glCompileShader(shader);

        GLint success;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            char infoLog[512];
            glGetShaderInfoLog(shader, 512, nullptr, infoLog);
            throw std::runtime_error(std::string("Shader compilation failed: ") + infoLog);
        }

        return shader;
    }

    int Shader::GetUniformLocation(const std::string& name) const
    {
        auto it = m_UniformLocationCache.find(name);
        if (it != m_UniformLocationCache.end())
        {
            return it->second;
        }

        int location = glGetUniformLocation(m_ID, name.c_str());
        m_UniformLocationCache[name] = location;
        return location;
    }
}