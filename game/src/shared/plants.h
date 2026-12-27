#pragma once
#include "work.h"

// Plants that you can pick from, again and again. The types come from assets/data/plants.json.

struct PlantType {
    std::string id, name;
    float seconds;                 // to pick it
    std::vector<Work::Part> gives; // each time
    std::vector<Accident> accidents; // from picking it
    float minutes;                 // until there is something on it again
    std::string ripeModel, pickedModel; // names in assets/props/props.glb. Only the client uses them
};

// The place of a type in the list.
enum class PlantId : int {};

void loadPlants(); // after the items. Throws if there is a mistake in the file
int plantTypeCount();
const PlantType& typeOf(PlantId id);
PlantId findPlant(const std::string& id); // throws if there is no such type

// A component.
struct Plant {
    PlantId id;
    float left = 0; // seconds until it is ripe. A client only knows if there are any, because the server doesn't send every change
    bool isRipe() const { return left <= 0; }
};

std::string pickProblem(const entt::registry& registry, entt::entity player, entt::entity plant); // empty if he can
void pick(entt::registry& registry, entt::entity player, entt::entity plant); // into what he carries, and on the ground what doesn't fit
bool growPlants(entt::registry& registry, float seconds); // true if one became ripe
