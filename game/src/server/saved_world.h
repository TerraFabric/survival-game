#pragma once
#include "saved_player.h"
#include <entt/entt.hpp>
#include <map>
#include <string>

// The whole world as the text of a file, and back. It is JSON, with the ids of things and not their numbers,
// so it still works when something is added to the data files. What no longer exists there is left out.

using People = std::map<std::string, SavedPlayer>; // everyone who ever joined, by ID

// The players in the registry are not in the text, only the ones in people.
std::string writeWorldFile(const entt::registry& registry, double days, const People& people);
// Into an empty registry. Throws if the text is broken, with the line. False if something was left out, which the next save would lose.
bool readWorldFile(const std::string& text, entt::registry& registry, double& days, People& people);
