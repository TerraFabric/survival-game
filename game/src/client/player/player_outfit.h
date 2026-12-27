#pragma once
#include <engine/scene/behavior.h>

// On every player, also those that others control: shows the clothes he wears and the things in his hands.
class PlayerOutfit : public Behavior {
    void update(float seconds) override;
    void letGo(entt::entity item);

    // What he shows now, or null
    entt::entity held = entt::null;    // in the right hand
    entt::entity lamp = entt::null;    // in the left hand, or in the right one if the left arm holds something on the shoulder
    entt::entity carried = entt::null; // on the shoulder, because it is too large for a hand
};
