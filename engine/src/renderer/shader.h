#pragma once

// A program that runs on the graphics card.
class Shader {
public:
    Shader(const char* vertexPath, const char* fragmentPath);
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;
    void set(const char* name, float x, float y) const; // a vec2 uniform

private:
    unsigned int id = 0;
};
