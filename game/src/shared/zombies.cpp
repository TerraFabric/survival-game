#include "zombies.h"
#include "data_file.h"
#include "items.h"
#include <stdexcept>

static std::vector<ZombieType> types; // in the order of the file

static ZombieType readType(Entry& entry) {
    ZombieType type;
    type.id = entry.id;
    type.name = entry.text("name");
    type.health = entry.number("health");
    type.speed = entry.number("speed");
    type.sees = entry.number("sees");
    type.reach = entry.number("reach");
    type.seconds = entry.number("seconds");
    type.attack = readAccidents(entry, "attack");
    type.wears = entry.texts("wears");
    for (const std::string& id : type.wears)
        if (!typeOf(findItem(id)).wear) entry.fail("nobody can wear \"" + id + "\"");
    return type;
}

void loadZombies() {
    types.clear();
    readDataFile("zombies.json", [](Entry& entry) { types.push_back(readType(entry)); });
    for (int i = 0; i < sicknessCount(); ++i)
        if (const std::string& id = typeOf(SicknessId(i)).turnsInto; !id.empty()) findZombie(id); // throws if there is none
}

int zombieTypeCount() { return int(types.size()); }
const ZombieType& typeOf(ZombieId id) { return types[int(id)]; }

ZombieId findZombie(const std::string& id) {
    for (int i = 0; i < zombieTypeCount(); ++i)
        if (types[i].id == id) return ZombieId(i);
    throw std::runtime_error("There is no zombie \"" + id + "\" in zombies.json");
}
