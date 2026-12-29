#pragma once
#include "saved_world.h"
#include "shared/components.h"
#include "shared/plants.h"
#include "shared/trees.h"
#include <entt/entt.hpp>
#include <string>

// What stands and lies in a square before anyone has been there. An empty text is an empty field.
// It comes from the files that the map editor saves, one for each square. Until there are any, it is the first map. Throws if there is a mistake in a file.
std::string mapSquare(Square square);
const SquareTexts& firstMap(); // a field with a windmill, trees, fences, houses and items, in the middle of the map

bool hasSavedMap();
SquareTexts readMap(); // all of it, only for the map editor
void saveMap(const SquareTexts& changed); // the other squares stay as they are. Throws if it can't be written

// These also make it solid, if it is.
entt::entity addProp(entt::registry& registry, Prop::Kind kind, glm::vec3 position, float angle = 0);
entt::entity addTree(entt::registry& registry, TreeId id, glm::vec3 position, float angle = 0);
entt::entity addPlant(entt::registry& registry, PlantId id, glm::vec3 position, float angle = 0);
