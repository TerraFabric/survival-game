#pragma once
#include "shared/components.h"
#include "shared/plants.h"
#include "shared/trees.h"
#include <entt/entt.hpp>

// Puts everything that stands or lies on the map into the world: a field with a windmill, trees, fences and items.
void buildMap(entt::registry& registry);

// These also make it solid, if it is.
entt::entity addProp(entt::registry& registry, Prop::Kind kind, glm::vec3 position, float angle = 0);
entt::entity addTree(entt::registry& registry, TreeId id, glm::vec3 position, float angle = 0);
entt::entity addPlant(entt::registry& registry, PlantId id, glm::vec3 position, float angle = 0);
