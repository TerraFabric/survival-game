#include "settings.h"
#include <algorithm>
#include <engine/files.h>
#include <engine/json.h>
#include <exception>
#include <format>
#include <utility>

static const char* const actionNames[actionCount] = // in the file
    {"up", "left", "down", "right", "run", "jump", "inventory", "skills", "crafting", "building", "health", "map", "openDoor", "turn", "turnCamera"};

Settings& settings() {
    static Settings current;
    return current;
}

static void read(const Json& file, const char* name, bool& value) {
    if (const Json* found = file.find(name); found && found->kind == Json::Bool) value = found->yes;
}
static void read(const Json& file, const char* name, int& value, int least, int most) {
    if (const Json* found = file.find(name); found && found->kind == Json::Number) value = int(std::clamp(found->number, double(least), double(most)));
}

void loadSettings() {
    const std::string path = userPath("settings.json");
    if (!fileExists(path)) return;
    Settings loaded;
    try {
        const Json file = parseJson(readFile(path));
        read(file, "fullscreen", loaded.graphics.fullscreen);
        read(file, "vsync", loaded.graphics.vsync);
        read(file, "mostFrames", loaded.graphics.mostFrames, 0, 1000);
        read(file, "interfaceSize", loaded.graphics.interfaceSize, -1, 1);
        read(file, "shadows", loaded.graphics.shadows);
        read(file, "edgeLines", loaded.graphics.edgeLines);
        read(file, "showFrameRate", loaded.showFrameRate);
        if (const Json* keys = file.find("keys"))
            for (int i = 0; i < actionCount; ++i) {
                int key = int(loaded.keys[i]);
                read(*keys, actionNames[i], key, 1, int(Key::Count) - 1);
                loaded.keys[i] = Key(key);
            }
    } catch (const std::exception&) {
        return; // a broken file should not stop the game. The next change writes a good one
    }
    settings() = loaded;
}

void saveSettings() {
    const Settings& now = settings();
    std::string text = std::format("{{\n  \"fullscreen\": {},\n  \"vsync\": {},\n  \"mostFrames\": {},\n  \"interfaceSize\": {},\n"
                                   "  \"shadows\": {},\n  \"edgeLines\": {},\n  \"showFrameRate\": {},\n  \"keys\": {{",
                                   now.graphics.fullscreen, now.graphics.vsync, now.graphics.mostFrames, now.graphics.interfaceSize,
                                   now.graphics.shadows, now.graphics.edgeLines, now.showFrameRate);
    for (int i = 0; i < actionCount; ++i) text += std::format("{}\n    \"{}\": {}", i > 0 ? "," : "", actionNames[i], int(now.keys[i]));
    writeFile(userPath("settings.json"), text + "\n  }\n}\n");
}

void setKey(Action action, Key key) {
    Key& ours = settings().keys[int(action)];
    for (Key& other : settings().keys)
        if (other == key) other = ours;
    ours = key;
}
