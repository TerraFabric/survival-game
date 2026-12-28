#pragma once
#include "mouse_use.h"
#include <engine/scene/behavior.h>
#include <glm/glm.hpp>

// On a camera: the wheel zooms, and the mouse turns and tilts it while its key is held. What it looks at is up to the class on top of this.
class CameraControl : public Behavior {
protected:
    explicit CameraControl(const MouseUse& mouse) : mouse(mouse) {}
    void zoom(float seconds);
    void turn(float seconds);

private:
    const MouseUse& mouse;
    bool holding = false; // the key that turns it
    float moved = 0;      // window pixels, since the key went down
    glm::vec2 lastMouse{0};
};
