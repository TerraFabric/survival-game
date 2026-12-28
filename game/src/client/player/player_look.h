#pragma once
#include "mouse_use.h"
#include <engine/scene/behavior.h>
#include <optional>

// On our own player: holding the right mouse button turns him to the mouse, and then the left one hits. It also moves what he can see.
class PlayerLook : public Behavior {
public:
    explicit PlayerLook(const MouseUse& mouse) : mouse(mouse) {}
    std::optional<float> angle() const { return wanted; } // where he should turn to, or none if he just looks where he walks
    bool attacks() const; // the left mouse button hits in that direction

private:
    void update(float seconds) override;
    void lateUpdate(float seconds) override;
    std::optional<float> angleToMouse(); // none when the mouse is on him

    const MouseUse& mouse;
    bool looking = false;
    std::optional<float> wanted;
};
