#include "art.h"
#include <algorithm>
#include <engine/files.h>
#include <engine/json.h>
#include <engine/renderer/image.h>
#include <map>
#include <stdexcept>
#include <vector>

struct Picture {
    glm::ivec2 position{0}, size{0}; // in the image
    int border = 0;
};
struct Letter {
    Picture picture; // empty for a space
    glm::ivec2 offset{0}; // from the top left corner of the line
    int advance = 0;      // to the next letter
};

static std::map<std::string, Picture> pictures;
static std::map<char, Letter> letters[5]; // for each Font. Small has none

static const Json& need(const Json& object, const std::string& name) {
    const Json* found = object.find(name);
    if (!found) throw std::runtime_error("assets/ui/notebook.json, line " + std::to_string(object.line) + ": \"" + name + "\" is missing");
    return *found;
}

static glm::ivec2 pair(const Json& object, const std::string& name) {
    const Json& list = need(object, name);
    if (list.values.size() != 2) throw std::runtime_error("assets/ui/notebook.json, line " + std::to_string(list.line) + ": expected two numbers");
    return {int(list.values[0].number), int(list.values[1].number)};
}

static Picture readPicture(const Json& entry) {
    Picture picture{pair(entry, "at"), pair(entry, "size")};
    if (const Json* border = entry.find("border")) picture.border = int(border->number);
    return picture;
}

void loadArt(Ui& ui) {
    ui.useArt(Image(assetPath("ui/notebook.png")));
    const Json file = parseJson(readFile(assetPath("ui/notebook.json")));

    const Json& list = need(file, "pictures");
    for (size_t i = 0; i < list.values.size(); ++i) pictures[list.names[i]] = readPicture(list.values[i]);

    const char* const names[] = {"", "hand", "hand_big", "marker", "title"}; // in the order of Font
    for (int font = 1; font < 5; ++font) {
        const Json& all = need(need(need(file, "fonts"), names[font]), "letters");
        for (size_t i = 0; i < all.values.size(); ++i) {
            const Json& entry = all.values[i];
            Letter letter;
            letter.advance = int(need(entry, "advance").number);
            if (entry.find("at")) {
                letter.picture = readPicture(entry);
                letter.offset = pair(entry, "offset");
            }
            letters[font][all.names[i].at(0)] = letter;
        }
    }
}

bool hasPicture(const std::string& name) { return pictures.contains(name); }

static const Picture& find(const std::string& name) {
    auto found = pictures.find(name);
    if (found == pictures.end()) throw std::runtime_error("assets/ui/notebook.json has no picture \"" + name + "\"");
    return found->second;
}

void drawPicture(Ui& ui, const std::string& name, glm::ivec2 position, glm::vec4 tint) {
    const Picture& picture = find(name);
    ui.picture(position, picture.size, picture.position, picture.size, tint);
}

void drawPart(Ui& ui, const std::string& name, Rect part, glm::ivec2 position) {
    ui.picture(position, part.size, find(name).position + part.position, part.size);
}

// Which pixels of the picture go where, along one side of it.
struct Piece {
    int from, to, size;
};
static std::vector<Piece> cut(int pictureSize, int size, int border) {
    if (size == pictureSize) return {{0, 0, size}};
    const int first = std::min(border, size / 2), last = std::min(border, size - first); // less when there is no room for all of it
    const int middle = pictureSize - 2 * border;
    std::vector<Piece> pieces;
    if (first > 0) pieces.push_back({0, 0, first});
    for (int to = first; to < size - last; to += middle) pieces.push_back({border, to, std::min(middle, size - last - to)});
    if (last > 0) pieces.push_back({pictureSize - last, size - last, last});
    return pieces;
}

void drawFilled(Ui& ui, const std::string& name, Rect rect, glm::vec4 tint, bool mirrored) {
    const Picture& picture = find(name);
    for (const Piece& y : cut(picture.size.y, rect.size.y, picture.border))
        for (const Piece& x : cut(picture.size.x, rect.size.x, picture.border)) {
            glm::ivec2 from = picture.position + glm::ivec2(x.from, y.from), size(x.size, y.size);
            if (mirrored) ui.picture(rect.position + glm::ivec2(rect.size.x - x.to - x.size, y.to), size, from + glm::ivec2(x.size, 0), {-x.size, y.size}, tint);
            else ui.picture(rect.position + glm::ivec2(x.to, y.to), size, from, size, tint);
        }
}

static const Letter& find(Font font, char letter) {
    const std::map<char, Letter>& all = letters[int(font)];
    auto found = all.find(letter);
    return found == all.end() ? all.at('?') : found->second;
}

int textWidth(Font font, const std::string& text) {
    if (font == Font::Small) return Ui::textWidth(text);
    int width = 0;
    for (char letter : text) width += find(font, letter).advance;
    return width;
}

void drawText(Ui& ui, Font font, glm::ivec2 position, const std::string& text, glm::vec4 color) {
    if (font == Font::Small) return ui.text(position, text, color);
    for (char character : text) {
        const Letter& letter = find(font, character);
        if (letter.picture.size.x > 0) ui.picture(position + letter.offset, letter.picture.size, letter.picture.position, letter.picture.size, color);
        position.x += letter.advance;
    }
}
