#include "appearance.h"
#include "data_file.h"
#include <exception>

static std::vector<AppearanceChoice> choices[Appearance::count];
static std::vector<ItemId> clothes;

const char* const traitNames[Appearance::count] = {"skin", "hair", "hair_color", "beard"}; // in the order of Trait

static AppearanceChoice readChoice(Entry entry, bool hasColor) {
    AppearanceChoice choice{entry.text("id"), entry.text("name")};
    if (hasColor) {
        const Json& color = entry.get("color", Json::List);
        if (color.values.size() != 3) entry.fail("\"color\" should have 3 numbers", color.line);
        for (int i = 0; i < 3; ++i) {
            if (color.values[i].kind != Json::Number) entry.fail("\"color\" should have 3 numbers", color.line);
            choice.color[i] = float(color.values[i].number);
        }
    }
    choice.faint = entry.yes("faint");
    entry.checkNames();
    return choice;
}

static void readClothes(Entry& entry) {
    for (const std::string& id : entry.texts("choices")) {
        try {
            clothes.push_back(findItem(id));
        } catch (const std::exception& error) {
            entry.fail(error.what());
        }
        if (!typeOf(clothes.back()).garment) entry.fail("\"" + id + "\" is not a piece of clothing");
    }
}

void loadAppearance() {
    clothes.clear();
    for (std::vector<AppearanceChoice>& list : choices) list.clear();
    readDataFile("appearance.json", [](Entry& entry) {
        if (entry.id == "clothes") return readClothes(entry);
        for (int trait = 0; trait < Appearance::count; ++trait) {
            if (entry.id != traitNames[trait]) continue;
            const bool hasColor = trait == Appearance::Skin || trait == Appearance::HairColor;
            for (const Json& one : entry.get("choices", Json::List).values) choices[trait].push_back(readChoice(entry.element(one), hasColor));
            return;
        }
        entry.fail("there is nothing like this to choose. It can be skin, hair, hair_color, beard or clothes");
    });
    for (int trait = 0; trait < Appearance::count; ++trait)
        if (choices[trait].empty()) throw std::runtime_error("appearance.json has no choices for \"" + std::string(traitNames[trait]) + "\"");
}

const std::vector<AppearanceChoice>& choicesOf(Appearance::Trait trait) { return choices[trait]; }
const AppearanceChoice& chosen(const Appearance& appearance, Appearance::Trait trait) { return choices[trait][appearance.choice[trait]]; }
const std::vector<ItemId>& clothesToStartWith() { return clothes; }

bool isValid(const Appearance& appearance) {
    for (int trait = 0; trait < Appearance::count; ++trait)
        if (appearance.choice[trait] < 0 || appearance.choice[trait] >= int(choices[trait].size())) return false;
    return true;
}
