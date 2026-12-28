#pragma once
#include "shared/components.h"
#include "shared/plants.h"
#include "shared/trees.h"
#include <entt/entt.hpp>
#include <string>

// Puts everything that stands or lies on the map into a new world. It comes from the file that the map editor saves.
// Until there is one, it is the first map. Throws if there is a mistake in the file.
void buildMap(entt::registry& registry);
void buildFirstMap(entt::registry& registry); // a field with a windmill, trees, fences, houses and items
std::string mapFile(); // the path. It is written like a saved world, but without players

// These also make it solid, if it is.
entt::entity addProp(entt::registry& registry, Prop::Kind kind, glm::vec3 position, float angle = 0);
entt::entity addTree(entt::registry& registry, TreeId id, glm::vec3 position, float angle = 0);
entt::entity addPlant(entt::registry& registry, PlantId id, glm::vec3 position, float angle = 0);
