#pragma once

// What a player can choose about how the game is shown. A scene can change it at any time through its SceneManager.
struct Graphics {
    bool fullscreen = true;
    bool vsync = true;    // wait for the monitor before showing a frame, so it never shows parts of two frames
    int mostFrames = 0;   // each second, or 0 for as many as possible. Only without vsync
    int interfaceSize = 0; // steps bigger or smaller than usual, as far as it fits in the window
    bool shadows = true;
    bool edgeLines = true;
};
