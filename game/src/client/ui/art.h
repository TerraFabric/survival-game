#pragma once
#include <engine/renderer/ui.h>
#include <glm/glm.hpp>
#include <string>

// The pictures and the handwriting of the interface. They are all in assets/ui/notebook.png,
// and assets/ui/notebook.json says where each one is and what it is called.

// A place on the screen, in UI pixels.
struct Rect {
    glm::ivec2 position{0}, size{0};
    bool has(glm::ivec2 point) const {
        glm::ivec2 inside = point - position;
        return inside.x >= 0 && inside.y >= 0 && inside.x < size.x && inside.y < size.y;
    }
};

void loadArt(Ui& ui); // before anything else here. Throws if there is a mistake in the files

bool hasPicture(const std::string& name);
void drawPicture(Ui& ui, const std::string& name, glm::ivec2 position, glm::vec4 tint = glm::vec4(1));

void drawPart(Ui& ui, const std::string& name, Rect part, glm::ivec2 position); // only this part of the picture

// Fills any size with it. A picture with a "border" keeps its corners, and what is between them repeats.
// That is called a nine-slice. Without a border, all of it repeats.
void drawFilled(Ui& ui, const std::string& name, Rect rect, glm::vec4 tint = glm::vec4(1), bool mirrored = false);

// Small is the font of the engine, with letters of 7 pixels. The others are handwriting.
// A line of Hand and Marker is 20 pixels high, with its capitals from 5 to 15.
enum class Font { Small, Hand, HandBig, Marker, Title };
int textWidth(Font font, const std::string& text);
void drawText(Ui& ui, Font font, glm::ivec2 position, const std::string& text, glm::vec4 color);
