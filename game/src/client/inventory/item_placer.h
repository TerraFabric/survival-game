#pragma once
#include "shared/commands.h"
#include <engine/scene/components.h>
#include <optional>
#include <string>

class Input;
class Renderer;

// Shows a see-through item at the mouse, until the player has chosen where to put it.
class ItemPlacer {
public:
    void start(entt::entity newItem, int newCount); // so many of a stack each time, or all of it with 0
    void stop() { item = entt::null; }
    bool isActive() const { return item != entt::null; }

    // With overUi, the mouse belongs to the interface. Returns what to ask the server, if the player clicked.
    std::optional<ItemAction> update(const entt::registry& registry, entt::entity player, const Input& input, bool overUi);
    // For an item that was dragged there: all of it goes where the mouse is. Nothing if it can't be there, and then why() says why.
    std::optional<ItemAction> dropAtMouse(const entt::registry& registry, const Input& input, entt::entity dropped);
    const std::string& why() const { return problem; }
    void render(Renderer& renderer, const entt::registry& registry) const;

private:
    void findPlace(const entt::registry& registry, const Input& input); // under the mouse
    ItemAction placeHere() const;

    entt::entity item = entt::null;
    int count = 0;
    int left = 0; // how many of the stack he has not given a place yet
    int turns = 0; // sixteenths. It stays the same for the next one
    Transform place;
    std::string problem; // why it can't be here
    bool visible = false;
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels
};
