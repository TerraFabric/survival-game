#pragma once

// What the interface did with the mouse in the last frame. WorldScene fills it in, and the components of the player
// and the camera leave the mouse alone when it was for something else.
struct MouseUse {
    bool overWindow = false;     // such as the inventory, where the wheel scrolls a list
    bool overInterface = false;  // the same, or a button
    bool rightClickTaken = false; // a right click here opens a menu or stops something
};
