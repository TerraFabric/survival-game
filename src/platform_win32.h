// Window, OpenGL 3.3 core context and keyboard. GLFW or SDL would replace this.
#pragma once

struct Input {
    bool down[256] = {};    // held right now, indexed by Win32 virtual key ('A', VK_LEFT, ...)
    bool pressed[256] = {}; // went down since the last pump()
};

class Window {
public:
    bool open(const char* title, int width, int height, bool visible);
    bool pump(Input& input); // false once the window is closed
    void swap();
    void setTitle(const char* title);
    void toggleFullscreen();
    int width() const { return width_; }
    int height() const { return height_; }
    static double seconds();

private:
    int width_ = 0, height_ = 0;
};
