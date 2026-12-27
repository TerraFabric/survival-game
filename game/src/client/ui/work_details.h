#pragma once
#include "panel.h"
#include "shared/commands.h"
#include "shared/work.h"
#include <optional>

// Writes lines below each other: what a recipe or a building needs, green for what is there and red for what is missing.
class WorkDetails {
public:
    // Lines that would go past the end (a y on the screen) are left out.
    WorkDetails(Ui& ui, glm::ivec2 place, int width, int end) : ui(ui), place(place), width(width), end(end) {}

    void title(const std::string& text);
    void head(const std::string& text);
    void line(std::optional<ItemId> icon, const std::string& text, const std::string& right, glm::vec4 color);

    void tools(const entt::registry& registry, const std::vector<entt::entity>& usable, const Work& work);
    void skill(const entt::registry& registry, entt::entity player, const Work& work);

private:
    Ui& ui;
    glm::ivec2 place;
    int width, end;
};

void drawButton(Ui& ui, const Panel& panel, Rect place, const std::string& label, bool usable);
void drawTask(Ui& ui, glm::ivec2 place, int width, const std::string& name, const Task& task); // how far it is
std::string experienceText(const Work& work); // such as "+20 Carpentry", or empty
