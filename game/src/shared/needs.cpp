#include "needs.h"
#include "data_file.h"
#include "items.h"
#include <algorithm>

static std::vector<NeedType> types; // in the order of the file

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
    level.name = entry.text("name");
    level.about = entry.texts("about");
    const char* const names[effectCount] = {"walking", "carrying", "working"}; // in the order of Effect
    for (int i = 0; i < effectCount; ++i)
        if (entry.has(names[i])) level.left[i] = entry.number(names[i]);
    level.adds = readAmounts(entry, "adds");
    entry.checkNames();
    return level;
}

static void readType(Entry& entry, NeedType& type) {
    type.name = entry.text("name");
    type.perMinute = float(entry.get("perMinute", Json::Number).number);
    type.sprite = entry.text("sprite");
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
}

int needCount() { return int(types.size()); }
const NeedType& typeOf(NeedId id) { return types[int(id)]; }

int needLevel(NeedId id, float value) {
    int level = -1;
    for (const NeedType::Level& next : typeOf(id).levels)
        if (value >= next.from) ++level;
    return level;
}

float partLeft(const entt::registry& registry, entt::entity player, Effect effect) {
    float left = 1;
    if (const Condition* condition = registry.try_get<Condition>(player))
        for (int i = 0; i < needCount(); ++i)
            if (int level = needLevel(NeedId(i), condition->needs[i]); level >= 0) left *= types[i].levels[level].left[int(effect)];
    return left;
}

void applyCondition(entt::registry& registry, entt::entity player) {
    registry.get<Carrier>(player).fitness = partLeft(registry, player, Effect::Carrying);
}

static void change(Condition& condition, NeedId need, float amount) {
    float& value = condition.needs[int(need)];
    value = std::clamp(value + amount, 0.0f, mostNeed);
}

bool passTime(entt::registry& registry, entt::entity player, float seconds) {
    Condition& condition = registry.get<Condition>(player);
    const float minutes = seconds / 60;
    std::vector<float> added(needCount()); // first all together, or something that gets better by itself would go up and down around 0
    std::vector<int> before;
    for (int i = 0; i < needCount(); ++i) {
        added[i] += types[i].perMinute;
        before.push_back(needLevel(NeedId(i), condition.needs[i]));
        if (before[i] < 0) continue;
        for (const NeedAmount& other : types[i].levels[before[i]].adds) added[int(other.need)] += other.amount;
    }
    bool changed = false;
    for (int i = 0; i < needCount(); ++i) {
        change(condition, NeedId(i), added[i] * minutes);
        changed |= needLevel(NeedId(i), condition.needs[i]) != before[i];
    }
    if (changed) applyCondition(registry, player);
    return changed;
}

void consume(entt::registry& registry, entt::entity player, entt::entity item) {
    const Meal& meal = *registry.get<Item>(item).type().meal;
    for (const NeedAmount& less : meal.lowers) change(registry.get<Condition>(player), less.need, -less.amount);
    applyCondition(registry, player);
    removeSome(registry, item, 1);
    if (!meal.leaves.empty()) store(registry, player, addItem(registry, findItem(meal.leaves), 1));
}
