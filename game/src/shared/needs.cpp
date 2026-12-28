#include "needs.h"
#include "data_file.h"
#include "health.h"
#include "items.h"
#include <algorithm>
#include <stdexcept>

static std::vector<NeedType> types; // in the order of the file

const char* const effectNames[effectCount] = {"walking", "running", "carrying", "working", "seeing"}; // in the order of Effect

std::vector<NeedAmount> readAmounts(Entry& entry, const std::string& name) {
    std::vector<NeedAmount> amounts;
    if (!entry.has(name)) return amounts;
    const Json& list = entry.get(name, Json::Object);
    for (size_t i = 0; i < list.names.size(); ++i) {
        auto found = std::find_if(types.begin(), types.end(), [&](const NeedType& type) { return type.id == list.names[i]; });
        if (found == types.end()) entry.fail("there is no need \"" + list.names[i] + "\" in needs.json", list.values[i].line);
        if (list.values[i].kind != Json::Number) entry.fail("\"" + list.names[i] + "\" should be a number", list.values[i].line);
        amounts.push_back({NeedId(found - types.begin()), float(list.values[i].number)});
    }
    return amounts;
}

static NeedType::Level readLevel(Entry entry) {
    NeedType::Level level;
    level.from = entry.number("from");
    level.until = entry.has("until") ? entry.number("until") : level.from - 3;
    if (level.until > level.from) entry.fail("\"until\" should not be more than \"from\"");
    level.name = entry.text("name");
    level.about = entry.texts("about");
    for (int i = 0; i < effectCount; ++i)
        if (entry.has(effectNames[i])) level.left[i] = std::clamp(float(entry.get(effectNames[i], Json::Number).number), 0.0f, 1.0f);
    if (entry.has("health")) level.health = float(entry.get("health", Json::Number).number);
    if (level.left[int(Effect::Working)] <= 0) entry.fail("\"working\" has to be more than 0, or nothing would ever be done");
    level.adds = readAmounts(entry, "adds");
    entry.checkNames();
    return level;
}

static void readType(Entry& entry, NeedType& type) {
    type.name = entry.text("name");
    if (entry.has("measures")) type.measures = NeedType::Measure(1 + entry.choice("measures", {"harm", "bleeding", "pain", "fever", "nausea"}));
    else type.perMinute = float(entry.get("perMinute", Json::Number).number);
    if (entry.has("easedBy")) {
        const std::string other = entry.text("easedBy");
        for (int i = 0; i < needCount(); ++i)
            if (types[i].id == other) type.easedBy = NeedId(i);
        if (!type.easedBy) entry.fail("there is no need \"" + other + "\" in needs.json");
    }
    if (entry.has("when")) {
        Entry when = entry.inside("when");
        const char* const names[Situation::count] = {"running", "heavy", "working", "busy", "idle", "sleeping", "dark", "fighting", "danger"}; // in the order of Situation::Kind
        for (int i = 0; i < Situation::count; ++i)
            if (when.has(names[i])) type.when[i] = float(when.get(names[i], Json::Number).number);
        when.checkNames();
    }
    if (entry.has("skill")) {
        Entry skill = entry.inside("skill");
        try {
            type.skill = findSkill(skill.text("name"));
        } catch (const std::exception& error) {
            skill.fail(error.what());
        }
        type.growing = skill.number("growing");
        type.shrinking = skill.number("shrinking");
        skill.checkNames();
    }
    const bool isShown = !entry.get("levels", Json::List).values.empty();
    if (isShown) type.sprite = entry.text("sprite");
    for (const Json& level : entry.get("levels", Json::List).values) {
        type.levels.push_back(readLevel(Entry("needs.json", entry.id, level)));
        const size_t count = type.levels.size();
        if (count > 1 && type.levels[count - 1].from <= type.levels[count - 2].from) entry.fail("each level should start at a higher number than the one before", level.line);
    }
}

void loadNeeds() {
    types.clear();
    for (const std::string& id : parseDataFile("needs.json").names) types.push_back({id}); // all names first, because they can add to each other
    int next = 0;
    readDataFile("needs.json", [&](Entry& entry) { readType(entry, types[next++]); });
    tirednessNeed(); // throws if it is missing
}

int needCount() { return int(types.size()); }
const NeedType& typeOf(NeedId id) { return types[int(id)]; }

NeedId tirednessNeed() {
    for (int i = 0; i < needCount(); ++i)
        if (types[i].id == "tiredness") return NeedId(i);
    throw std::runtime_error("needs.json has no \"tiredness\", and sleeping needs it");
}

static int levelAfter(const NeedType& type, float value, int level) {
    while (level + 1 < int(type.levels.size()) && value >= type.levels[level + 1].from) ++level;
    while (level >= 0 && value < type.levels[level].until) --level;
    return level;
}

float partLeft(const entt::registry& registry, entt::entity player, Effect effect) {
    float left = 1;
    if (const Health* health = registry.try_get<Health>(player)) left = health->left[int(effect)];
    if (const Condition* condition = registry.try_get<Condition>(player))
        for (int i = 0; i < needCount(); ++i)
            if (int level = condition->levels[i]; level >= 0) left *= types[i].levels[level].left[int(effect)];
    const float least = 0.25f; // of all together, or many small problems would make him stand still
    return effect == Effect::Running ? left : std::max(left, least);
}

void applyCondition(entt::registry& registry, entt::entity player) {
    registry.get<Carrier>(player).fitness = partLeft(registry, player, Effect::Carrying);
}

static void change(Condition& condition, NeedId need, float amount) {
    float& value = condition.needs[int(need)];
    value = std::clamp(value + amount, 0.0f, mostNeed);
    int& level = condition.levels[int(need)];
    level = levelAfter(typeOf(need), value, level);
}

bool passTime(entt::registry& registry, entt::entity player, const Situation& situation, float seconds) {
    Condition& condition = registry.get<Condition>(player);
    const float minutes = seconds / 60;
    std::vector<float> added(needCount()); // first all together, or something that gets better by itself would go up and down around 0
    const std::vector<int> before = condition.levels;
    for (int i = 0; i < needCount(); ++i) {
        added[i] += types[i].perMinute;
        for (int kind = 0; kind < Situation::count; ++kind) added[i] += types[i].when[kind] * situation.now[kind];
        if (before[i] < 0) continue;
        for (const NeedAmount& other : types[i].levels[before[i]].adds) added[int(other.need)] += other.amount;
    }
    const Health& health = registry.get<Health>(player);
    for (int i = 0; i < needCount(); ++i) {
        const NeedType& type = types[i];
        if (type.measures == NeedType::Nothing) {
            if (type.skill) added[i] *= withSkill(registry, player, *type.skill, added[i] > 0 ? type.growing : type.shrinking);
            change(condition, NeedId(i), added[i] * minutes);
            continue;
        }
        const float eased = type.easedBy ? condition.needs[int(*type.easedBy)] : 0;
        condition.needs[i] = 0;
        change(condition, NeedId(i), std::max(measure(health, type.measures) - eased, 0.0f));
    }
    const bool changed = condition.levels != before;
    if (changed) applyCondition(registry, player);
    return changed;
}

void consume(entt::registry& registry, entt::entity player, entt::entity item) {
    const Meal& meal = *registry.get<Item>(item).type().meal;
    for (const NeedAmount& less : meal.lowers) change(registry.get<Condition>(player), less.need, -less.amount);
    applyCondition(registry, player);
    if (meal.kind == Meal::Read) return; // he can read it again
    removeSome(registry, item, 1);
    if (!meal.leaves.empty()) store(registry, player, addItem(registry, findItem(meal.leaves), 1));
}
