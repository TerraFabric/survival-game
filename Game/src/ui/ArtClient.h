#pragma once

#include <vox/scene/Scene.h>

#include <glm/glm.hpp>
#include <string>

namespace vox
{
    class Assets;
}

// The look of our interface: paper, pictures and handwriting. All of it is in assets/ui/notebook.png,
// and assets/ui/notebook.json says where each part is and what it is called.
// Like everything of vox::Ui, it is drawn again in every frame, in pixels of the ui.

enum class Font
{
    Hand,   // a line is 20 pixels high, and the capitals are from 5 to 15
    Marker, // for titles, the same height
    Count
};

inline constexpr glm::vec4 ink(0.23f, 0.20f, 0.25f, 1);
inline constexpr glm::vec4 softInk(0.23f, 0.20f, 0.25f, 0.70f); // for numbers next to a name
inline constexpr glm::vec4 paleInk(0.23f, 0.20f, 0.25f, 0.45f); // not possible now, or less important

void AddArt(vox::Scene& scene, vox::Assets& assets); // before all that draws. Throws a std::runtime_error if something is wrong in the files

glm::ivec2 GetPictureSize(vox::Scene& scene, const std::string& name);
void CheckPicture(vox::Scene& scene, const std::string& name); // throws a std::runtime_error if there is none
void DrawPicture(vox::Scene& scene, const std::string& name, glm::ivec2 position, int scale = 1, glm::vec4 tint = glm::vec4(1)); // tint: multiplied with its colors

// A paper of any size. Its edges stay as they are, and only as much of the middle is used as there is room for.
void DrawPaper(vox::Scene& scene, const std::string& name, glm::ivec2 position, glm::ivec2 size); // with a shadow below it

// Sticky tape. peeled: 0 is flat, and up to 1 its right end comes off the paper
void DrawTape(vox::Scene& scene, const std::string& name, glm::ivec2 position, float peeled);

void DrawUnderline(vox::Scene& scene, glm::ivec2 position, int width); // in red pencil

void DrawPencilLine(vox::Scene& scene, glm::ivec2 position, int length);   // the same, up to 48 long: it can grow

// A red pencil goes around a text, almost twice. The same size always gets the same ring, so it doesn't flicker.
void DrawRing(vox::Scene& scene, glm::ivec2 position, glm::ivec2 size);

int GetTextWidth(vox::Scene& scene, Font font, const std::string& text);
void WriteText(vox::Scene& scene, Font font, glm::ivec2 position, const std::string& text, glm::vec4 color); // only English letters

// The same in limited room. A text that is too long ends with "...". Once rollSeconds is above 0 it rolls by instead, again and again (a marquee).
// rollSeconds: for how long it does already, such as since the mouse is on it
void WriteTextInRoom(vox::Scene& scene, Font font, glm::ivec2 position, int room, const std::string& text, glm::vec4 color, float rollSeconds);

// Bright and with a shadow, to be read over the world. position: the middle of its lower edge. solid: 0 can't be seen
void WriteTextOverWorld(vox::Scene& scene, glm::ivec2 position, const std::string& text, float solid = 1);
