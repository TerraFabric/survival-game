#pragma once

#include "vox/core/ClientOnly.h"

#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

namespace vox
{
    class Shader
    {
    public:
        Shader(const std::string& vertexPath, const std::string& fragmentPath);
        ~Shader();
        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        void Use() const;

        // Gives a value to a uniform of the shader.
        void Set(const char* name, const glm::mat4& value) const;
        void Set(const char* name, glm::vec2 value) const;
        void Set(const char* name, glm::vec3 value) const;
        void Set(const char* name, glm::vec4 value) const;
        void Set(const char* name, float value) const;
        void Set(const char* name, int value) const;
        void Set(const char* name, bool value) const;

    private:
        std::string ReadFile(const std::string& filePath);
        unsigned int CompileShader(const std::string& source, unsigned int shaderType);
        int GetUniformLocation(const std::string& name) const;

    private:
        unsigned int m_ID;
        mutable std::unordered_map<std::string, int> m_UniformLocationCache;
    };
}