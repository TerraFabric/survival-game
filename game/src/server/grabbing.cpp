#include "grabbing.h"
#include "shared/building.h"
#include "shared/crafting.h"
#include "shared/trees.h"
#include <algorithm>

// What a task uses.
struct Needs {
    std::vector<std::string> tools;
    std::vector<Work::Part> materials;
    entt::entity item = entt::null; // this very one
};

static Needs needsOf(const entt::registry& registry, const std::vector<entt::entity>& usable, const Task& task) {
    if (task.kind == Task::Craft) return {allRecipes()[task.recipe].tools, allRecipes()[task.recipe].materials};
    if (task.kind == Task::Move || task.kind == Task::Approach || task.kind == Task::Cancel) return {};
    if (task.kind == Task::Read || task.kind == Task::Place) return {{}, {}, task.target};
    if (task.kind == Task::Chop) return {typeOf(registry.get<Tree>(task.target).id).tools};
    if (task.kind == Task::Build) return {typeOf(registry.get<Blueprint>(task.target).id).tools};
    if (task.kind == Task::TakeApart) return {typeOf(registry.get<Building>(task.target).id).tools};
    // Deliver: one material at a time
    std::optional<size_t> next = nextMaterial(registry, usable, task.target, task.recipe);
    if (!next) return {};
    const Blueprint& blueprint = registry.get<Blueprint>(task.target);
    const Work::Part& part = typeOf(blueprint.id).materials[*next];
    return {{}, {{part.item, part.count - blueprint.delivered[*next]}}};
}

static entt::entity handsOf(const entt::registry& registry, entt::entity player) {
    return registry.get<Carrier>(player).containers.front();
}

static bool isBulky(const entt::registry& registry, entt::entity item) { return registry.get<Item>(item).type().size == Size::Bulky; }

// How much of a pair of hands this many take up.
static float handsFor(const entt::registry& registry, entt::entity item, int count) {
    return isBulky(registry, item) ? float(count) / registry.get<Item>(item).type().inHands : 0;
}

// The bulky things in his hands that this task doesn't use. Only bulky things can fill the hands.
static std::vector<entt::entity> inTheWay(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Task& task) {
    Needs needs = needsOf(registry, usable, task);
    std::vector<entt::entity> others;
    for (entt::entity held : registry.get<Container>(handsOf(registry, player)).items) {
        auto isIt = [&](const Work::Part& part) { return part.item == registry.get<Item>(held).id; };
        bool isTool = std::any_of(needs.tools.begin(), needs.tools.end(), [&](const std::string& use) { return hasTool(registry, {held}, use); });
        if (isBulky(registry, held) && !isTool && std::none_of(needs.materials.begin(), needs.materials.end(), isIt)) others.push_back(held);
    }
    return others;
}

std::vector<Grab> thingsToGrab(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Task& task) {
    Needs needs = needsOf(registry, usable, task);
    const std::vector<entt::entity>& held = registry.get<Container>(handsOf(registry, player)).items;
    std::vector<Grab> grabs;

    if (needs.item != entt::null && std::find(held.begin(), held.end(), needs.item) == held.end()) {
        Grab grab{needs.item, task.amount};
        // He walks away with it, so he takes as many of the stack as he can. The next ones can be for another place.
        if (task.kind == Task::Place && !isCarried(registry, player, needs.item)) {
            grab.count = registry.get<Item>(needs.item).count;
            while (grab.count > task.amount && !grabProblem(registry, player, usable, task, {grab}).empty()) --grab.count;
        }
        grabs.push_back(grab);
    }
    for (const std::string& use : needs.tools) {
        if (hasTool(registry, held, use)) continue;
        auto tool = std::find_if(usable.begin(), usable.end(), [&](entt::entity item) { return hasTool(registry, {item}, use); });
        auto isIt = [&](const Grab& other) { return other.item == *tool; }; // one tool can have two uses
        if (tool != usable.end() && std::none_of(grabs.begin(), grabs.end(), isIt)) grabs.push_back({*tool, 1});
    }

    std::vector<entt::entity> carried, others;
    for (entt::entity item : usable) (isCarried(registry, player, item) ? carried : others).push_back(item);
    for (const Work::Part& part : needs.materials) {
        int have = countOf(registry, carried, part.item);
        if (task.kind == Task::Deliver && have > 0) continue; // first deliver these
        for (entt::entity item : others) {
            if (have >= part.count) break;
            if (registry.get<Item>(item).id != part.item) continue;
            Grab grab{item, std::min(part.count - have, registry.get<Item>(item).count)};
            grabs.push_back(grab);
            have += grab.count;
            if (task.kind == Task::Deliver) break;
        }
    }
    // Materials for a blueprint don't have to be carried all at once, so take what fits and walk the rest later.
    if (task.kind == Task::Deliver && !grabs.empty())
        while (grabs[0].count > 1 && !grabProblem(registry, player, usable, task, grabs).empty()) --grabs[0].count;

    // Bulky things first, because those can mean putting others down, which also makes him lighter for the rest.
    std::stable_partition(grabs.begin(), grabs.end(), [&](const Grab& grab) { return isBulky(registry, grab.item); });
    return grabs;
}

std::string grabProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Task& task, const std::vector<Grab>& grabs) {
    if (grabs.empty()) return "";
    const Carrier& carrier = registry.get<Carrier>(player);
    const float extra = 0.001f; // because floats are not exact
    float added = 0, hands = 0, wanted = 0;
    for (entt::entity held : registry.get<Container>(handsOf(registry, player)).items) hands += handsFor(registry, held, registry.get<Item>(held).count);
    for (const Grab& grab : grabs) {
        wanted += handsFor(registry, grab.item, grab.count);
        if (!isCarried(registry, player, grab.item)) added += weightOf(registry, grab.item) / registry.get<Item>(grab.item).count * grab.count;
    }
    if (wanted > 0 && hands + wanted > carrier.strength + extra) { // then he puts down what is in the way
        for (entt::entity other : inTheWay(registry, player, usable, task)) {
            hands -= handsFor(registry, other, registry.get<Item>(other).count);
            added -= weightOf(registry, other);
        }
        if (hands + wanted > carrier.strength + extra) return "That doesn't fit in your hands";
    }
    if (added > 0 && carriedWeight(registry, player) + added > carrier.most() + extra) return "Too heavy, you would strain yourself";
    return "";
}

float handleSeconds(const entt::registry& registry, const Grab& grab) {
    const float perKilo = 0.1f;
    const Item& item = registry.get<Item>(grab.item);
    return item.type().seconds + perKilo * weightOf(registry, grab.item) / item.count * grab.count;
}

// In something he wears if it fits there, and on the ground at his feet if not.
static void putAway(entt::registry& registry, entt::entity player, entt::entity item) {
    std::vector<entt::entity> containers = registry.get<Carrier>(player).containers;
    for (size_t i = 1; i < containers.size(); ++i) { // 0 is the hands
        putInside(registry, player, item, containers[i]);
        if (!registry.valid(item)) return; // it joined a stack
        const std::vector<entt::entity>& inside = registry.get<Container>(containers[i]).items;
        if (std::find(inside.begin(), inside.end(), item) != inside.end()) return;
    }
    drop(registry, player, item);
}

entt::entity grab(entt::registry& registry, entt::entity player, const Task& task, const Grab& grab) {
    const entt::entity hands = handsOf(registry, player);
    if (isBulky(registry, grab.item) && roomInside(registry, player, grab.item, hands).count < grab.count)
        for (entt::entity other : inTheWay(registry, player, usableItems(registry, player), task)) putAway(registry, player, other);
    if (roomInside(registry, player, grab.item, hands).count < grab.count) return entt::null;

    entt::entity item = grab.item;
    const ItemId id = registry.get<Item>(item).id;
    if (grab.count < registry.get<Item>(item).count) { // the rest of the stack stays where it is
        registry.get<Item>(item).count -= grab.count;
        item = registry.create();
        registry.emplace<Item>(item, id, grab.count);
    }
    putInside(registry, player, item, hands);
    if (registry.valid(item)) return item;
    for (entt::entity held : registry.get<Container>(hands).items)
        if (registry.get<Item>(held).id == id) return held;
    return entt::null;
}
