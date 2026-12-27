#pragma once
#include "shared/building.h"
#include "shared/commands.h"
#include <engine/scene/components.h>
#include <optional>

class Input;
class Looks;
class Renderer;

// Shows a see-through building at the mouse, until the player has chosen where the blueprint goes.
class Placer {
public:
    void start(BuildingId newId) { id = newId; }
    void stop() { id.reset(); }
    bool isActive() const { return id.has_value(); }

    // With overUi, the mouse belongs to the interface. Returns the blueprint to place, if the player clicked.
    std::optional<BuildAction> update(const entt::registry& registry, entt::entity player, const Input& input, bool overUi);
    void render(Renderer& renderer, const Looks& looks) const;

private:
    std::optional<BuildingId> id; // empty if the player isn't placing anything
    int turns = 0;                // quarters. It stays the same for the next one
    Transform place;
    std::string problem; // why it can't be here
    bool visible = false;
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels
};
