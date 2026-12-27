#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <vector>

class Input;
class Renderer;

// Shows what the player carries and what is close by, and moves items by dragging. Tab opens and closes it.
// It only shows and asks: the rules are in items.h.
class InventoryScreen {
public:
    void update(entt::registry& registry, entt::entity player, const Input& input, float mapSize, float seconds);
    void render(Renderer& renderer, const entt::registry& registry, entt::entity player) const;
    bool isOpen() const { return open; }

private:
    enum Side { You, Nearby };

    // One line of a list: the title of a container, or an item inside it.
    struct Row {
        Side side;
        glm::ivec2 position;
        std::string name, weight;
        entt::entity container; // null for the ground
        entt::entity item;      // what you drag from here, null for nothing
        bool title;
    };

    void makeRows(const entt::registry& registry, entt::entity player);
    void addRow(Row row);
    void addContainer(const entt::registry& registry, Side side, entt::entity container);
    void findTarget(const entt::registry& registry, entt::entity player);
    void drop(entt::registry& registry, entt::entity player, float mapSize);

    glm::ivec2 panelPosition(Side side) const;
    glm::ivec2 panelSize() const;
    const Row* rowUnderMouse() const;
    bool isOver(Side side) const;

    bool open = false;
    glm::ivec2 screen{0}; // in UI pixels, like all positions here
    glm::ivec2 mouse{0};
    int scroll[2] = {}; // how many lines of each side are above the top
    int lines[2] = {};
    std::vector<Row> rows; // made again every frame

    entt::entity dragged = entt::null;
    enum class Target { Container, Wear, Ground } target = Target::Ground; // where the dragged item would go
    entt::entity targetContainer = entt::null;
    std::string problem; // why it can't go there, or not all of it

    std::string message; // the problem of the last drop
    float messageSeconds = 0;
};
