// The entry point to OpenGL. Only files in engine/gfx may call gl functions.
#pragma once
#include <string>

namespace engine::gfx {

class Device {
public:
    using FunctionFinder = void* (*)(const char* name);

    // Needs a current OpenGL context, so create the Window first.
    explicit Device(FunctionFinder find); // throws std::runtime_error

    void clear(int width, int height, float r, float g, float b);
    const std::string& description() const { return description_; }

private:
    std::string description_;
};

} // namespace engine::gfx
