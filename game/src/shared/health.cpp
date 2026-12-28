#include "health.h"
#include "clothes.h"
#include "data_file.h"
#include "items.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <stdexcept>
#include <utility>

static std::vector<PartType> parts; // in the order of the files
static std::vector<WoundType> woundTypes;
static std::vector<SicknessType> sicknesses;

const char* const treatmentNames[4] = {"Bandage", "Disinfect", "Stitch", "Splint"}; // in the order of Treatment::Kind

// --- Reading the files

static float partOfOne(Entry& entry, const std::string& name) {
    const Json& json = entry.get(name, Json::Number);
    if (json.number < 0 || json.number > 1) entry.fail("\"" + name + "\" should be from 0 to 1", json.line);
    return float(json.number);
}

static glm::ivec2 readPair(Entry& entry, const std::string& name) {
    const Json& list = entry.get(name, Json::List);
    if (list.values.size() != 2 || list.values[0].kind != Json::Number || list.values[1].kind != Json::Number)
        entry.fail("\"" + name + "\" should have 2 numbers", list.line);
    return {int(list.values[0].number), int(list.values[1].number)};
}

static PartType readPart(Entry& entry) {
    PartType part;
    part.id = entry.id;
    part.name = entry.text("name");
    part.vital = partOfOne(entry, "vital");
    Entry lowers = entry.inside("lowers");
    for (int i = 0; i < effectCount; ++i)
        if (lowers.has(effectNames[i])) part.lowers[i] = partOfOne(lowers, effectNames[i]);
    lowers.checkNames();
    part.sprite = entry.text("sprite");
    part.at = readPair(entry, "at");
    part.size = readPair(entry, "size");
    return part;
}

static SicknessType readSickness(Entry& entry) {
    SicknessType type;
    type.id = entry.id;
    const std::string from = entry.text("from");
    type.from = from == "bite" ? SicknessType::Bite : from == "dirt" ? SicknessType::Dirt : from == "blood" ? SicknessType::Blood : SicknessType::Need;
    for (int i = 0; i < needCount() && type.from == SicknessType::Need; ++i)
        if (typeOf(NeedId(i)).id == from) type.need = NeedId(i);
    if (type.from == SicknessType::Need && !type.need) entry.fail("\"from\" should be bite, dirt, blood or a need");
    if (type.from != SicknessType::Bite) type.starts = partOfOne(entry, "starts");
    type.grows = entry.number("grows");
    if (entry.has("fades")) type.fades = entry.number("fades");
    if (entry.has("harms")) type.harms = entry.number("harms");
    if (entry.has("fever")) type.fever = entry.number("fever");
    if (entry.has("nausea")) type.nausea = entry.number("nausea");
    if (entry.has("pain")) type.pain = entry.number("pain");
    if (entry.has("turnsInto")) type.turnsInto = entry.text("turnsInto");
    return type;
}

static WoundType readWound(Entry& entry) {
    WoundType type;
    type.id = entry.id;
    type.name = entry.text("name");
    type.harm = entry.number("harm");
    type.pain = entry.number("pain");
    if (entry.has("bleeds")) type.bleeds = entry.number("bleeds");
    if (entry.has("infects")) type.infects = entry.number("infects");
    type.heals = entry.number("heals");
    if (entry.has("sickens")) {
        const std::string sickness = entry.text("sickens");
        for (int i = 0; i < sicknessCount(); ++i)
            if (sicknesses[i].id == sickness) type.sickens = SicknessId(i);
        if (!type.sickens) entry.fail("there is no sickness \"" + sickness + "\" in sicknesses.json");
    }
    if (entry.has("needs")) type.needs = WoundType::Care(1 + entry.choice("needs", {"stitches", "splint"}));
    return type;
}

void loadHealth() {
    parts.clear();
    woundTypes.clear();
    sicknesses.clear();
    readDataFile("sicknesses.json", [](Entry& entry) { sicknesses.push_back(readSickness(entry)); }); // first, because wounds can give one
    readDataFile("body.json", [](Entry& entry) { parts.push_back(readPart(entry)); });
    readDataFile("wounds.json", [](Entry& entry) { woundTypes.push_back(readWound(entry)); });
}

int partCount() { return int(parts.size()); }
int woundTypeCount() { return int(woundTypes.size()); }
int sicknessCount() { return int(sicknesses.size()); }
const PartType& typeOf(PartId id) { return parts[int(id)]; }
const WoundType& typeOf(WoundId id) { return woundTypes[int(id)]; }
const SicknessType& typeOf(SicknessId id) { return sicknesses[int(id)]; }

PartId findPart(const std::string& id) {
    for (int i = 0; i < partCount(); ++i)
        if (parts[i].id == id) return PartId(i);
    throw std::runtime_error("There is no part \"" + id + "\" in body.json");
}

WoundId findWound(const std::string& id) {
    for (int i = 0; i < woundTypeCount(); ++i)
        if (woundTypes[i].id == id) return WoundId(i);
    throw std::runtime_error("There is no wound \"" + id + "\" in wounds.json");
}

std::vector<Accident> readAccidents(Entry& entry, const std::string& name) {
    std::vector<Accident> accidents;
    if (!entry.has(name)) return accidents;
    for (const Json& json : entry.get(name, Json::List).values) {
        if (json.kind != Json::Object) entry.fail("\"" + name + "\" should be a list of { \"wound\", \"chance\", \"parts\" }", json.line);
        Entry one = entry.element(json);
        const std::string wound = one.text("wound");
        const float chance = partOfOne(one, "chance");
        const std::vector<std::string> names = one.texts("parts");
        one.checkNames();
        if (names.empty()) entry.fail("an accident needs at least one of the \"parts\" of the body", json.line);
        try {
            Accident accident{findWound(wound), chance};
            for (const std::string& part : names) accident.parts.push_back(findPart(part));
            accidents.push_back(accident);
        } catch (const std::exception& error) {
            entry.fail(error.what(), json.line);
        }
    }
    return accidents;
}

Garment readGarment(Entry& entry) {
    Garment garment;
    try {
        for (const std::string& part : entry.texts("covers")) garment.covers.push_back(findPart(part));
        if (!entry.has("stops")) return garment;
        Entry stops = entry.inside("stops");
        for (int i = 0; i < woundTypeCount(); ++i)
            if (stops.has(woundTypes[i].id)) garment.stops.push_back({WoundId(i), partOfOne(stops, woundTypes[i].id)});
        stops.checkNames();
    } catch (const std::runtime_error& error) {
        entry.fail(error.what());
    }
    return garment;
}

Treatment readTreatment(Entry entry) {
    Treatment treatment;
    treatment.kind = Treatment::Kind(entry.choice("kind", {"bandage", "disinfect", "stitch", "splint"}));
    treatment.seconds = entry.number("seconds");
    if (treatment.kind == Treatment::Bandage) treatment.minutes = entry.number("minutes");
    if (entry.has("leaves")) treatment.leaves = entry.text("leaves");
    try {
        treatment.skill = findSkill(entry.text("skill"));
    } catch (const std::exception& error) {
        entry.fail(error.what());
    }
    treatment.experience = entry.number("experience");
    entry.checkNames();
    return treatment;
}

// --- Questions

static const Health::Cover& coverOf(const Health& health, PartId part) { return health.covers[int(part)]; }

static float harmOf(const Wound& wound) {
    const float withCare = wound.cared ? 0.5f : 1; // a splint holds the bone, so he can use the leg a bit
    return typeOf(wound.id).harm * wound.left * withCare;
}

float healthOf(const Health& health, PartId part) {
    float left = mostHealth;
    for (const Wound& wound : health.wounds)
        if (wound.part == part) left -= harmOf(wound) + 20 * wound.infection;
    return std::max(left, 0.0f);
}

float bleeding(const Health& health, const Wound& wound) {
    if (wound.cared) return 0;
    const WoundType& type = typeOf(wound.id);
    if (coverOf(health, wound.part).item < 0) return type.bleeds * wound.left;
    return type.needs == WoundType::Stitches ? 0.2f * type.bleeds * wound.left : 0; // it goes through the bandage
}

std::string woundText(const Health& health, const Wound& wound) {
    const WoundType& type = typeOf(wound.id);
    std::string text = type.name;
    if (bleeding(health, wound) > 0.1f) text += ", bleeding";
    if (wound.dirt > 0.4f) text += ", dirty"; // nothing about an infection: he has to find that out himself
    if (type.needs == WoundType::Stitches) text += wound.cared ? ", stitched" : ", needs stitches";
    if (type.needs == WoundType::Splint) text += wound.cared ? ", in a splint" : ", needs a splint";
    return text;
}

float measure(const Health& health, NeedType::Measure what) {
    float sum = 0;
    if (what == NeedType::Harm) sum = mostHealth - health.whole;
    for (int i = 0; i < sicknessCount(); ++i) {
        const SicknessType& type = sicknesses[i];
        const float most = what == NeedType::Fever ? type.fever : what == NeedType::Nausea ? type.nausea : what == NeedType::Pain ? type.pain : 0;
        sum += most * health.sicknesses[i];
    }
    for (const Wound& wound : health.wounds) {
        if (what == NeedType::Bleeding) sum += 10 * bleeding(health, wound);
        if (what == NeedType::Fever) sum += 100 * wound.infection;
        if (what == NeedType::Nausea) sum += 45 * wound.infection;
        if (what == NeedType::Pain) sum += typeOf(wound.id).pain * wound.left * (wound.cared ? 0.6f : 1.0f) + 25 * wound.infection;
    }
    return std::clamp(sum, 0.0f, mostNeed);
}

// --- What happens to him

// How much his wounds leave of what he can do. He notices small steps no more than we do, and each one has to be sent.
static bool updateEffects(Health& health) {
    bool changed = false;
    for (int effect = 0; effect < effectCount; ++effect) {
        float left = 1;
        for (int i = 0; i < partCount(); ++i) left *= 1 - parts[i].lowers[effect] * (1 - healthOf(health, PartId(i)) / mostHealth);
        left = std::round(left * 20) / 20;
        changed |= left != health.left[effect];
        health.left[effect] = left;
    }
    return changed;
}

void addWound(entt::registry& registry, entt::entity player, WoundId id, PartId part) {
    Health& health = registry.get<Health>(player);
    Wound wound{id, part};
    // The same again opens the old one. It keeps its dirt and infection, but the stitches are torn.
    const auto old = std::find_if(health.wounds.begin(), health.wounds.end(), [&](const Wound& other) { return other.id == id && other.part == part; });
    if (old != health.wounds.end()) {
        wound.dirt = old->dirt;
        wound.infection = old->infection;
        health.wounds.erase(old);
    }
    health.wounds.push_back(wound);
    health.whole = std::max(health.whole - typeOf(id).harm * typeOf(part).vital, 0.0f);
    ++health.hits;
}

void catchSickness(entt::registry& registry, entt::entity player, SicknessId sickness) {
    float& bad = registry.get<Health>(player).sicknesses[int(sickness)];
    bad = std::max(bad, 0.01f);
}

std::string turnsInto(const Health& health) {
    for (int i = 0; i < sicknessCount(); ++i)
        if (health.sicknesses[i] > 0 && !sicknesses[i].turnsInto.empty()) return sicknesses[i].turnsInto;
    return "";
}

// How much there is now of what makes him sick, from 0 to 1.
static float causeOf(const SicknessType& type, const entt::registry& registry, entt::entity player) {
    if (type.from == SicknessType::Need) return registry.get<Condition>(player).needs[int(*type.need)] / mostNeed;
    const Clothing worst = worstClothing(registry, player);
    return type.from == SicknessType::Dirt ? worst.dirt : worst.blood;
}

// Each kind gets worse or better. Returns the health per minute that they cost together.
static float passSicknesses(entt::registry& registry, entt::entity player, bool sleeps, float minutes) {
    const float atTheEnd = 25; // health per minute, when he turns into a zombie
    Health& health = registry.get<Health>(player);
    float cost = 0;
    for (int i = 0; i < sicknessCount(); ++i) {
        const SicknessType& type = sicknesses[i];
        float& bad = health.sicknesses[i];
        const bool grows = type.from == SicknessType::Bite ? bad > 0 : causeOf(type, registry, player) > type.starts;
        if (grows) bad += minutes / type.grows;
        else if (type.fades > 0) bad -= (sleeps ? 2 : 1) * minutes / type.fades; // rest helps
        bad = std::clamp(bad, 0.0f, 1.0f);
        cost += type.harms * bad;
        if (!type.turnsInto.empty() && bad >= 1) cost += atTheEnd;
    }
    return cost;
}

// He gets better by himself, and faster when he rests, but only if he eats and drinks.
static float recovery(const Situation& situation) { // health per minute
    if (situation.now[Situation::Sleeping] > 0) return 5;
    if (situation.now[Situation::Idle] > 0) return 3;
    return situation.now[Situation::Running] > 0 ? 1.0f : 2.0f;
}

bool passHealth(entt::registry& registry, entt::entity player, const Situation& situation, float seconds) {
    Health& health = registry.get<Health>(player);
    const Condition& condition = registry.get<Condition>(player);
    const float minutes = seconds / 60;
    health.lived += seconds;

    float perMinute = 0;
    for (int i = 0; i < needCount(); ++i)
        if (const int level = condition.levels[i]; level >= 0) perMinute += typeOf(NeedId(i)).levels[level].health;
    perMinute += perMinute < 0 ? 2 : recovery(situation); // rest doesn't help who starves
    const bool runs = situation.now[Situation::Running] > 0, sleeps = situation.now[Situation::Sleeping] > 0;
    perMinute -= passSicknesses(registry, player, sleeps, minutes);
    for (Wound& wound : health.wounds) {
        const WoundType& type = typeOf(wound.id);
        const Health::Cover& cover = coverOf(health, wound.part);
        perMinute -= bleeding(health, wound) + 4 * wound.infection;
        if (type.isOpen()) {
            const float dirtyCloth = 2, dirtyClothes = 2; // so much faster with a dirty bandage, and so much is added by the filthiest clothes
            float dirtier = (1 + dirtyClothes * filthOver(registry, player, wound.part)) / type.infects; // per minute
            if (cover.item >= 0) dirtier = cover.clean > 0 ? -0.1f : dirtyCloth * dirtier;
            wound.dirt = std::clamp(wound.dirt + dirtier * minutes, 0.0f, 1.0f);
            if (wound.dirt >= 1) wound.infection = std::min(wound.infection + 0.05f * minutes, 1.0f); // a clean cloth stops this, but only treat() makes it better
        }
        float speed = 1;
        if (type.needs != WoundType::None && !wound.cared) speed *= 0.15f;
        if (type.isOpen() && cover.item < 0 && !wound.cared) speed *= 0.5f;
        if (wound.infection > 0) speed = 0;
        if (sleeps) speed *= 1.5f;
        if (runs && type.isOpen() && typeOf(wound.part).lowers[int(Effect::Walking)] > 0) speed = -3; // running on a hurt leg opens the wound again
        wound.left = std::min(wound.left - speed * minutes / type.heals, 1.0f);
    }
    std::erase_if(health.wounds, [](const Wound& wound) { return wound.left <= 0; });
    for (Health::Cover& cover : health.covers) cover.clean = std::max(cover.clean - minutes, 0.0f);
    health.whole = std::clamp(health.whole + perMinute * minutes, 0.0f, mostHealth);
    return updateEffects(health);
}

// --- Taking care of it

static bool helps(const Treatment& treatment, const Wound& wound) {
    const WoundType& type = typeOf(wound.id);
    switch (treatment.kind) {
    case Treatment::Bandage: return type.isOpen();
    case Treatment::Disinfect: return type.isOpen(); // also a clean one, or this would tell him whether it is infected
    case Treatment::Stitch: return type.needs == WoundType::Stitches && !wound.cared;
    default: return type.needs == WoundType::Splint && !wound.cared;
    }
}

std::string treatProblem(const entt::registry& registry, entt::entity player, const Treatment& treatment, PartId part) {
    const Health* health = registry.try_get<Health>(player); // a client gets it a moment after the player
    if (!health || std::none_of(health->wounds.begin(), health->wounds.end(), [&](const Wound& wound) { return wound.part == part && helps(treatment, wound); }))
        return "There is nothing it would help against";
    const bool underBandage = treatment.kind != Treatment::Splint && coverOf(*health, part).item >= 0;
    return underBandage ? "Take the old bandage off first" : "";
}

float treatSeconds(const entt::registry& registry, entt::entity player, const Treatment& treatment) {
    return treatment.seconds / withSkill(registry, player, treatment.skill, 2);
}

static void leave(entt::registry& registry, entt::entity player, const Treatment& treatment) {
    if (!treatment.leaves.empty()) store(registry, player, addItem(registry, findItem(treatment.leaves), 1));
}

void treat(entt::registry& registry, entt::entity player, entt::entity item, PartId part) {
    const ItemId id = registry.get<Item>(item).id;
    const Treatment& treatment = *typeOf(id).treatment;
    Health& health = registry.get<Health>(player);
    if (treatment.kind == Treatment::Bandage) health.covers[int(part)] = {int(id), treatment.minutes};
    for (Wound& wound : health.wounds) {
        if (wound.part != part || !helps(treatment, wound)) continue;
        if (treatment.kind == Treatment::Disinfect) wound.dirt = 0, wound.infection = std::max(wound.infection - 0.5f, 0.0f); // a bad infection takes more than one
        if (treatment.kind == Treatment::Stitch || treatment.kind == Treatment::Splint) wound.cared = true;
    }
    removeSome(registry, item, 1);
    if (treatment.kind != Treatment::Bandage) leave(registry, player, treatment); // a bandage leaves it when he takes it off
}

void takeOffBandage(entt::registry& registry, entt::entity player, PartId part) {
    Health::Cover& cover = registry.get<Health>(player).covers[int(part)];
    const int item = std::exchange(cover, {}).item;
    if (item >= 0 && typeOf(ItemId(item)).treatment) leave(registry, player, *typeOf(ItemId(item)).treatment);
}
