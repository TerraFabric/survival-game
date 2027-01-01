#pragma once

#include <vox/platform/Input.h>
#include <vox/scene/Scene.h>

#include <string>

// What the player can do. The game asks for these and never for a key, so every key can be changed in one place.
enum class Action
{
    Up,
    Left,
    Down,
    Right,
    MoveCamera,
    Select,
    OpenMenu,
    OpenInventory,
    OpenRecipes,
    OpenSkills,
    Run,
    Count
};

// Data of the scene: the key of each action.
struct Controls
{
    vox::Key keys[int(Action::Count)] = {
        vox::Key::W,
        vox::Key::A,
        vox::Key::S,
        vox::Key::D,
        vox::Key::MouseMiddle,
        vox::Key::MouseLeft,
        vox::Key::MouseRight,
        vox::Key::Tab,
        vox::Key::C,
        vox::Key::K,
        vox::Key::Shift
    }; // in the order of Action

    bool typing = false; // he writes a text. Keys that make a letter are for that text then, and do nothing else
};

void AddControls(vox::Scene& scene);
std::string GetKeyName(vox::Scene& scene, Action action); // for the player, such as "Tab"

bool IsDown(vox::Scene& scene, Action action);      // held right now
bool WasPressed(vox::Scene& scene, Action action);  // went down in this frame
bool WasReleased(vox::Scene& scene, Action action); // went up in this frame
