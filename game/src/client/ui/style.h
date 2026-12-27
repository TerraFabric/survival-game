#pragma once
#include <engine/renderer/ui.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// The looks that all parts of the interface share.

const glm::vec4 backColor(0.06f, 0.06f, 0.07f, 0.88f), barColor(0.16f, 0.16f, 0.17f, 0.95f);
const glm::vec4 frameColor(0.36f, 0.36f, 0.35f, 1), markColor(1, 1, 1, 0.22f), shadeColor(1, 1, 1, 0.035f);
const glm::vec4 bright(0.90f, 0.89f, 0.84f, 1), dim(0.56f, 0.56f, 0.54f, 1);
const glm::vec4 yellow(0.93f, 0.76f, 0.36f, 1), red(0.92f, 0.42f, 0.35f, 1), green(0.50f, 0.68f, 0.40f, 1);

// A place on the screen, in UI pixels.
struct Rect {
    glm::ivec2 position{0}, size{0};
    bool has(glm::ivec2 point) const {
        glm::ivec2 inside = point - position;
        return inside.x >= 0 && inside.y >= 0 && inside.x < size.x && inside.y < size.y;
    }
};

void drawFrame(Ui& ui, Rect rect, glm::vec4 fill = backColor);
std::string fitText(std::string text, int width); // cuts off the end if it is too long
void drawTextRight(Ui& ui, glm::ivec2 end, const std::string& text, glm::vec4 color); // end is its top right corner
// Lines of text in a box next to the mouse, moved so that all of it is on the screen. The first line is brighter.
void drawTooltip(Ui& ui, glm::ivec2 mouse, glm::ivec2 screen, const std::vector<std::string>& lines);
