#pragma once
#include "shared/commands.h"
#include <entt/entt.hpp>
#include <optional>

class Input;

// F1 opens a window to change anything while testing: get items, skills and wounds, call zombies, or set the time.
// It is made with ImGui and not with Panel, because players never see it. It only asks: the server does it, see server/debug_actions.
class DebugWindow {
public:
    // Every frame, between the update of the input and the render. Hour: of the game.
    std::optional<DebugAction> update(const entt::registry& registry, entt::entity player, const Input& input, float hour);
    bool usedClick() const { return clicked; } // in the world, in this frame. Then the click means nothing else

private:
    void showItems();
    void showSkills(const entt::registry& registry, entt::entity player);
    void showBody(const entt::registry& registry, entt::entity player);
    void showWorld(const entt::registry& registry, entt::entity player, float hour);
    void clickInWorld(const entt::registry& registry, const Input& input);

    std::optional<DebugAction> wanted; // in this frame
    bool open = false, clicked = false;
    char search[64] = "";
    int count = 1; // items for each click
    int profession = 0, wound = 0, part = 0, sickness = 0, zombie = 0; // what is chosen in the lists
    float sick = 0.5f; // how bad
    bool unhurt = false, unseen = false;
    enum Click { Nothing, GoThere, ZombieThere };
    int click = Nothing; // what a left click in the world does
};
