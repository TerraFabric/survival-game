#pragma once
#include <engine/graphics.h>
#include <engine/platform/input.h>
#include <string>

// What the player chose on the options page. It is kept in settings.json, in the folder of this user.

enum class Action { Up, Left, Down, Right, Run, Jump, Inventory, Skills, Crafting, Building, Health, Map, OpenDoor, Turn, TurnCamera };
const int actionCount = 15;

struct Settings {
    Graphics graphics;
    bool showFrameRate = false;
    Key keys[actionCount] = {Key::W, Key::A, Key::S, Key::D, Key::Shift, Key::Space, Key::Tab, Key::K, Key::C, Key::B, Key::H, Key::M, Key::E, Key::R, Key::MouseMiddle}; // for each Action
};

Settings& settings();
void loadSettings(); // keeps the usual ones for everything that is not in the file
void saveSettings();

inline Key keyOf(Action action) { return settings().keys[int(action)]; }
void setKey(Action action, Key key); // an action that had this key gets the old one, so two never share one
