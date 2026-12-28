#pragma once
#include "items.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// How someone looks without clothes: skin, hair and beard. It changes nothing in the rules.
// What there is to choose from comes from assets/data/appearance.json, and the shapes from tools/blender/person.py.

// On every player, zombie and body. A new survivor chooses it.
struct Appearance {
    enum Trait { Skin, Hair, HairColor, Beard, count };
    int choice[count] = {}; // the place in the list of each
};
extern const char* const traitNames[Appearance::count]; // in the data file and in a saved world

struct AppearanceChoice {
    std::string id, name;
    glm::vec3 color{1}; // only for skin and hair color
    bool faint = false; // for hair and beards so short that the skin shows through
};

void loadAppearance(); // after the items. Throws if there is a mistake in the file
const std::vector<AppearanceChoice>& choicesOf(Appearance::Trait trait);
const AppearanceChoice& chosen(const Appearance& appearance, Appearance::Trait trait);
bool isValid(const Appearance& appearance); // what comes from the network can be anything
const std::vector<ItemId>& clothesToStartWith(); // for everyone. A profession adds its own
