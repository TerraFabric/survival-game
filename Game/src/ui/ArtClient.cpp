#include "ui/ArtClient.h"

#include <vox/assets/Assets.h>
#include <vox/ui/Ui.h>

#include <glm/gtc/constants.hpp>
#include <nlohmann/json.hpp>

#include <limits>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

static constexpr glm::vec3 redPencil(0.69f, 0.23f, 0.19f);

static constexpr const char* fontNames[int(Font::Count)] = {"hand", "marker"}; // in the order of Font

struct Picture
{
    glm::ivec2 position{0}; // in the image
    glm::ivec2 size{0};
    int border = 0; // how many pixels at each side belong to the edge. Only for paper
    int fade = 0;   // so much of the right and the lower edge has gaps, in which the middle below it is seen. So nobody sees where they meet
};

struct Letter
{
    Picture picture;      // empty for a space
    glm::ivec2 offset{0}; // from the top left corner of the line
    int advance = 0;      // to the next letter
};

// Data of the scene
struct Art
{
    std::shared_ptr<const vox::Texture> image;
    std::map<std::string, Picture> pictures;
    std::map<char, Letter> letters[int(Font::Count)];
};

static glm::ivec2 ReadPair(const nlohmann::json& json)
{
    return {json.at(0).get<int>(), json.at(1).get<int>()};
}

static Picture ReadPicture(const nlohmann::json& json)
{
    return {ReadPair(json.at("at")), ReadPair(json.at("size")), json.value("border", 0), json.value("fade", 0)};
}

static Letter ReadLetter(const nlohmann::json& json)
{
    Letter letter;
    letter.advance = json.at("advance").get<int>();
    if (!json.contains("at")) return letter; // a space
    letter.picture = ReadPicture(json);
    letter.offset = ReadPair(json.at("offset"));
    return letter;
}

void AddArt(vox::Scene& scene, vox::Assets& assets)
{
    auto& art = scene.Add<Art>();
    art.image = assets.GetTexture("ui/notebook.png");

    const std::string path = ASSET_FOLDER "/ui/notebook.json";
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Can't open " + path);
    try
    {
        const nlohmann::json json = nlohmann::json::parse(file);
        for (const auto& [name, value] : json.at("pictures").items()) art.pictures[name] = ReadPicture(value);
        for (int i = 0; i < int(Font::Count); ++i)
            for (const auto& [letter, value] : json.at("fonts").at(fontNames[i]).items()) art.letters[i][letter.at(0)] = ReadLetter(value);
    }
    catch (const std::exception& error)
    {
        throw std::runtime_error(path + ": " + error.what());
    }
}

static const Picture& FindPicture(const Art& art, const std::string& name)
{
    const auto found = art.pictures.find(name);
    if (found == art.pictures.end()) throw std::runtime_error("There is no picture \"" + name + "\" in notebook.json");
    return found->second;
}

glm::ivec2 GetPictureSize(vox::Scene& scene, const std::string& name)
{
    return FindPicture(scene.Get<Art>(), name).size;
}

void CheckPicture(vox::Scene& scene, const std::string& name)
{
    FindPicture(scene.Get<Art>(), name);
}

void DrawPicture(vox::Scene& scene, const std::string& name, glm::ivec2 position, int scale, glm::vec4 tint)
{
    const auto& art = scene.Get<Art>();
    const Picture& picture = FindPicture(art, name);
    scene.Get<vox::Ui>().Image(position, art.image, picture.position, picture.size, tint, scale);
}

// A part of one side of a paper.
struct Slice
{
    int from; // in the picture
    int to;   // on the screen, from the start of the paper
    int size;
};

// Cuts one side: the first edge, then the middle, then the last edge. If the middle is too short, it starts again.
// fade: the middle goes on for so long below the last edge
static std::vector<Slice> Cut(int pictureSize, int size, int border, int fade = 0)
{
    const int middle = pictureSize - 2 * border;
    const int end = size - border; // of the middle
    std::vector<Slice> slices;
    slices.push_back({0, 0, border});
    for (int to = border; to < end + fade; to += middle) slices.push_back({border, to, std::min(middle, end + fade - to)});
    slices.push_back({pictureSize - border, end, border});
    return slices;
}

static void FillPaper(vox::Scene& scene, const Picture& picture, glm::ivec2 position, glm::ivec2 size, glm::vec4 tint)
{
    size = glm::max(size, glm::ivec2(2 * picture.border)); // or the edges would lie on each other
    for (const Slice& y : Cut(picture.size.y, size.y, picture.border, picture.fade))
        for (const Slice& x : Cut(picture.size.x, size.x, picture.border, picture.fade))
            scene.Get<vox::Ui>().Image(
                position + glm::ivec2(x.to, y.to), scene.Get<Art>().image, picture.position + glm::ivec2(x.from, y.from), {x.size, y.size}, tint);
}

void DrawPaper(vox::Scene& scene, const std::string& name, glm::ivec2 position, glm::ivec2 size)
{
    const Picture& picture = FindPicture(scene.Get<Art>(), name);
    FillPaper(scene, picture, position + glm::ivec2(3, 4), size, {0, 0, 0, 0.35f}); // the shadow: the same shape in black
    FillPaper(scene, picture, position, size, glm::vec4(1));
}

void DrawTape(vox::Scene& scene, const std::string& name, glm::ivec2 position, float peeled)
{
    auto& ui = scene.Get<vox::Ui>();
    const auto& art = scene.Get<Art>();
    const Picture& picture = FindPicture(art, name);
    const int loose = static_cast<int>(glm::round(static_cast<float>(picture.size.x) * 0.7f * peeled)); // so much of its right end
    const int stuck = picture.size.x - loose;
    ui.Image(position, art.image, picture.position, {stuck, picture.size.y});
    if (loose == 0) return;

    // The loose end bends up like a part of a circle, and we look at it from above. So it gets shorter, and higher on the screen.
    const float radius = static_cast<float>(loose) / (1.7f * peeled); // the more is loose, the further it bends
    const auto drawColumn = [&](int i, glm::ivec2 shift, glm::vec4 tint) {
        ui.Image(position + glm::ivec2(stuck, 0) + shift, art.image, picture.position + glm::ivec2(stuck + i, 0), {1, picture.size.y}, tint);
    };
    int last = -1;
    for (int i = 0; i < loose; ++i) // its shadow on the paper
    {
        const int x = static_cast<int>(glm::round(radius * glm::sin(static_cast<float>(i) / radius))) + i / 6; // higher parts throw it further away
        while (last < x) drawColumn(i, {++last, 1 + i / 6}, {0, 0, 0, 0.3f});
    }
    last = -1;
    for (int i = 0; i < loose; ++i)
    {
        const float angle = static_cast<float>(i) / radius;
        const int x = static_cast<int>(glm::round(radius * glm::sin(angle)));
        if (x <= last) continue; // the tape is a bit transparent, so two columns in one place would be seen
        last = x;
        const int height = static_cast<int>(glm::round(radius * (1 - glm::cos(angle)) * 0.7f));
        drawColumn(i, {x, -height}, glm::vec4(glm::vec3(1 + 0.25f * glm::sin(angle)), 1)); // the light comes from above
    }
}

void DrawUnderline(vox::Scene& scene, glm::ivec2 position, int width)
{
    const auto& art = scene.Get<Art>();
    const Picture& picture = FindPicture(art, "underline");
    for (const Slice& x : Cut(picture.size.x, width, picture.border))
        scene.Get<vox::Ui>().Image(position + glm::ivec2(x.to, 0), art.image, picture.position + glm::ivec2(x.from, 0), {x.size, picture.size.y});
}

void DrawPencilLine(vox::Scene& scene, glm::ivec2 position, int length)
{
    const auto& art = scene.Get<Art>();
    const Picture& picture = FindPicture(art, "underline");
    scene.Get<vox::Ui>().Image(position, art.image, picture.position, {std::min(length, picture.size.x), picture.size.y});
}

void DrawRing(vox::Scene& scene, glm::ivec2 position, glm::ivec2 size)
{
    const glm::vec2 middle = glm::vec2(position) + glm::vec2(size) / 2.0f;
    const glm::vec2 radius(size.x / 2.0f + 0.35f * size.y + 2, size.y / 2.0f - 0.5f);
    const float phase = 1.7f * size.x; // where in its waves it starts, so each width looks different
    const float wobble = size.y / 20.0f;
    const float start = -2.4f + 0.5f * glm::sin(phase);
    const float length = 1.85f * glm::two_pi<float>();

    const int steps = static_cast<int>(1.8f * length * radius.x) + 40; // enough to leave no gaps
    glm::ivec2 last(-1);
    for (int i = 0; i <= steps; ++i)
    {
        const float part = static_cast<float>(i) / static_cast<float>(steps);
        const float angle = start + part * length;

        glm::vec2 way(glm::cos(angle), glm::sin(angle));
        way.x = glm::sign(way.x) * glm::pow(glm::abs(way.x), 0.8f); // a bit square, or it cuts through the first and the last letter
        glm::vec2 place = way * radius * (1 + 0.05f * glm::sin(angle * 0.5f + phase));
        place.x += wobble * 1.6f * glm::sin(angle * 0.7f + phase);
        place.y += wobble * (glm::sin(angle * 0.45f + 2 * phase) + 0.5f * glm::sin(angle * 2.3f + phase));
        place.y -= place.x * 0.03f; // up to the right

        const glm::ivec2 pixel(glm::round(middle + place));
        if (pixel == last) continue;
        last = pixel;
        float solid = 0.8f + 0.2f * glm::sin(angle * 1.3f + phase); // how hard he presses
        if (part > 0.93f) solid *= 0.5f;                            // and lifts the pencil at the end
        scene.Get<vox::Ui>().Box(pixel, {1, 1}, glm::vec4(redPencil, solid));
    }
}

static const Letter& FindLetter(const Art& art, Font font, char letter)
{
    const auto& letters = art.letters[int(font)];
    const auto found = letters.find(letter);
    return found != letters.end() ? found->second : letters.at('?');
}

static constexpr float rollWait = 0.8f; // seconds until a text that is too long starts to roll
static constexpr float rollSpeed = 45; // pixels of the ui per second
static constexpr int rollGap = 24;      // between its end and its next start

int GetTextWidth(vox::Scene& scene, Font font, const std::string& text)
{
    int width = 0;
    for (char letter : text) width += FindLetter(scene.Get<Art>(), font, letter).advance;
    return width;
}

// Only what is between left and right, so a letter can be cut off.
static void WriteTextBetween(vox::Scene& scene, Font font, glm::ivec2 position, const std::string& text, glm::vec4 color, int left, int right)
{
    const auto& art = scene.Get<Art>();
    for (char character : text)
    {
        const Letter& letter = FindLetter(art, font, character);
        const glm::ivec2 corner = position + letter.offset;
        const int cut = std::max(left - corner.x, 0); // from its left side
        const int width = std::min(letter.picture.size.x, right - corner.x) - cut;
        if (width > 0)
            scene.Get<vox::Ui>().Image(corner + glm::ivec2(cut, 0), art.image, letter.picture.position + glm::ivec2(cut, 0), {width, letter.picture.size.y}, color);
        position.x += letter.advance;
    }
}

void WriteText(vox::Scene& scene, Font font, glm::ivec2 position, const std::string& text, glm::vec4 color)
{
    WriteTextBetween(scene, font, position, text, color, std::numeric_limits<int>::min() / 2, std::numeric_limits<int>::max() / 2);
}

static std::string Shorten(vox::Scene& scene, Font font, std::string text, int room)
{
    while (!text.empty() && GetTextWidth(scene, font, text + "...") > room) text.pop_back();
    while (!text.empty() && text.back() == ' ') text.pop_back();
    return text + "...";
}

void WriteTextInRoom(vox::Scene& scene, Font font, glm::ivec2 position, int room, const std::string& text, glm::vec4 color, float rollSeconds)
{
    const int width = GetTextWidth(scene, font, text);
    if (width <= room) return WriteText(scene, font, position, text, color);
    if (rollSeconds <= 0) return WriteText(scene, font, position, Shorten(scene, font, text, room), color);

    // Each round it waits at the start, and then moves until the next copy of the text is there.
    const int round = width + rollGap;
    const float seconds = std::fmod(rollSeconds, rollWait + static_cast<float>(round) / rollSpeed);
    const int moved = static_cast<int>(std::max(seconds - rollWait, 0.0f) * rollSpeed);
    for (int copy = 0; copy < 2; ++copy)
        WriteTextBetween(scene, font, position + glm::ivec2(copy * round - moved, 0), text, color, position.x, position.x + room);
}

void WriteTextOverWorld(vox::Scene& scene, glm::ivec2 position, const std::string& text, float solid)
{
    position -= glm::ivec2(GetTextWidth(scene, Font::Hand, text) / 2, 20); // the height of a line
    WriteText(scene, Font::Hand, position + 1, text, {0, 0, 0, solid});
    WriteText(scene, Font::Hand, position, text, {0.95f, 0.90f, 0.75f, solid});
}
