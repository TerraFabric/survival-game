#pragma once

// Moves every corner whose Vertex has a sway. A scene without it is still.
struct Wind {
    float strength = 1;
    float time = 0; // in seconds. The game counts it up, so stopping the game stops the wind
};
