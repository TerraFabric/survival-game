#pragma once
#include <glm/glm.hpp>
#include <string>

// A program that runs on the graphics card.
class Shader {
public:
    Shader(const std::string& vertexName, const std::string& fragmentName); // files in the shaders folder
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;
    void set(const char* name, const glm::mat4& matrix) const;
    void set(const char* name, glm::vec2 value) const;
    void set(const char* name, glm::vec3 value) const;
    void set(const char* name, glm::vec4 value) const;
    void set(const char* name, float value) const;

private:
    unsigned int id = 0;
};
