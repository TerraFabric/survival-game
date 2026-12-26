#pragma once
#include "window.h"

// Owns the window and runs the main loop. The game inherits from it.
class Application {
public:
    Application(const char* title, int width, int height);
    virtual ~Application() = default;

    void run();

protected:
    virtual void update() = 0; // called once per frame
    virtual void render() = 0; // called after update, on a cleared screen

private:
    void handleEvents();

    Window window;
    bool running = true;
};
