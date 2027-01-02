#define _CRT_SECURE_NO_WARNINGS // for getenv
#include "ui/PaperWindowsClient.h"

#include "controls/Controls.h"
#include "items/ItemClient.h"
#include "ui/ArtClient.h"

#include <vox/ui/Ui.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

static constexpr int edge = 6;       // this much stays free around a paper, for its tape and its shadow
static constexpr float peelSeconds = 0.15f; // until the tape is off
static constexpr glm::ivec2 textRoom(130, 50); // for a text above our player, with the progress of his task
static constexpr int textFromBottom = 14;     // if it has to go to the lower edge of the window
static constexpr int cornerSize = 16;
static constexpr int tabsWidth = 34;
static constexpr glm::ivec2 tapeSize(42, 17); // as the largest one
static constexpr int tapeAbove = 6;           // this much of it is above the paper

enum class PaperPart
{
    None,
    Inside,
    Tape,
    Corner
};

// ---- The file ----

// Each player has his own, so it isn't in the folder of the game. Empty if the system doesn't say where that is
static std::filesystem::path GetFile()
{
#ifdef _WIN32
    const char* folder = std::getenv("APPDATA");
    return folder ? std::filesystem::path(folder) / "survival-game" / "papers.json" : std::filesystem::path();
#else
    const char* folder = std::getenv("HOME");
    return folder ? std::filesystem::path(folder) / ".config" / "survival-game" / "papers.json" : std::filesystem::path();
#endif
}

static void Load(std::map<std::string, PaperPlace>& places)
{
    std::ifstream file(GetFile());
    if (!file) return; // he hasn't moved any yet
    try
    {
        const nlohmann::json json = nlohmann::json::parse(file);
        for (const auto& [id, value] : json.items())
        {
            PaperPlace place;
            if (value.contains("position")) place.position = glm::ivec2(value.at("position").at(0).get<int>(), value.at("position").at(1).get<int>());
            if (value.contains("size")) place.size = glm::ivec2(value.at("size").at(0).get<int>(), value.at("size").at(1).get<int>());
            place.fromRight = value.value("fromRight", false);
            places[id] = place;
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << "The papers are where they belong, because their file is damaged: " << error.what() << std::endl; // no reason not to play
        places.clear();
    }
}

static void Save(const std::map<std::string, PaperPlace>& places)
{
    nlohmann::json json = nlohmann::json::object();
    for (const auto& [id, place] : places)
    {
        nlohmann::json& value = json[id] = nlohmann::json::object();
        if (place.position) value["position"] = {place.position->x, place.position->y};
        if (place.size) value["size"] = {place.size->x, place.size->y};
        value["fromRight"] = place.fromRight;
    }
    const std::filesystem::path path = GetFile();
    std::error_code error; // then it can't be written either, and he only loses the places
    std::filesystem::create_directories(path.parent_path(), error);
    std::ofstream(path) << json.dump(2) << '\n';
}

// ---- Where a paper is ----

static const PaperPlace& GetPlace(vox::Scene& scene, const std::string& id)
{
    static const PaperPlace nowhere;
    const auto& places = scene.Get<PaperWindows>().places;
    const auto found = places.find(id);
    return found != places.end() ? found->second : nowhere;
}

// The closest size that is possible
static glm::ivec2 FitSize(vox::Scene& scene, const PaperWindow& window, glm::ivec2 size)
{
    const glm::ivec2 most = scene.Get<vox::Ui>().GetSize() - 2 * edge;
    const int mostRows = (most.y - window.withoutRows) / paperRowHeight;
    const int rows = static_cast<int>(glm::round(static_cast<float>(size.y - window.withoutRows) / paperRowHeight));
    size.y = window.withoutRows + std::min(rows, mostRows) * paperRowHeight;
    return glm::max(glm::min(size, most), window.leastSize);
}

glm::ivec2 GetWindowSize(vox::Scene& scene, const PaperWindow& window)
{
    const PaperPlace& place = GetPlace(scene, window.id);
    return place.size ? FitSize(scene, window, *place.size) : glm::max(window.size, window.leastSize);
}

// Or something of it would be outside of the window
static glm::ivec2 GetLeastPosition(const PaperWindow& window)
{
    return glm::ivec2(edge) - glm::ivec2(0, window.tabsAbove ? window.tabsAbove->position.y : 0);
}

static Rectangle GetRectangle(vox::Scene& scene, const PaperWindow& window)
{
    const glm::ivec2 room = scene.Get<vox::Ui>().GetSize();
    const PaperPlace& place = GetPlace(scene, window.id);
    const glm::ivec2 size = GetWindowSize(scene, window);
    glm::ivec2 position = place.position.value_or(window.position);
    if (place.position && place.fromRight) position.x = room.x - size.x - position.x;
    return {glm::max(glm::min(position, room - size - edge), GetLeastPosition(window)), size};
}

static void SetPosition(vox::Scene& scene, const PaperWindow& window, Rectangle rectangle)
{
    PaperPlace& place = scene.Get<PaperWindows>().places[window.id];
    const int fromRight = scene.Get<vox::Ui>().GetSize().x - rectangle.position.x - rectangle.size.x;
    place.fromRight = fromRight < rectangle.position.x;
    place.position = {place.fromRight ? fromRight : rectangle.position.x, rectangle.position.y};
}

// ---- The mouse ----

void ClaimMouse(vox::Scene& scene)
{
    scene.Get<PaperWindows>().claimed = true;
}

static Rectangle GetTape(const PaperWindow& window, const Rectangle& paper)
{
    const int middle = static_cast<int>(static_cast<float>(paper.size.x) * window.tapePlace);
    return {paper.position + glm::ivec2(middle - 14, -tapeAbove), tapeSize};
}

static Rectangle GetCorner(const Rectangle& paper)
{
    return {paper.position + paper.size - cornerSize, glm::ivec2(cornerSize)};
}

static PaperPart FindPointedPart(vox::Scene& scene, const PaperWindow& window)
{
    auto& ui = scene.Get<vox::Ui>();
    const Rectangle paper = GetRectangle(scene, window);
    const Rectangle tape = GetTape(window, paper), corner = GetCorner(paper);
    ui.SetTilt(paper.position + paper.size / 2, window.tilt);
    const bool onTape = ui.IsMouseOver(tape.position, tape.size);
    const bool onCorner = ui.IsMouseOver(corner.position, corner.size);
    const bool inside = ui.IsMouseOver(paper.position, paper.size) || ui.IsMouseOver(paper.position + glm::ivec2(paper.size.x, 0), {tabsWidth, window.tabsHeight}) ||
                        (window.tabsAbove && ui.IsMouseOver(paper.position + window.tabsAbove->position, window.tabsAbove->size));
    ui.ResetTilt();
    if (onTape) return PaperPart::Tape;
    if (onCorner) return PaperPart::Corner;
    return inside ? PaperPart::Inside : PaperPart::None;
}

static void StartGrab(vox::Scene& scene, const PaperWindow& window, bool resizes)
{
    const Rectangle paper = GetRectangle(scene, window);
    const glm::ivec2 corner = resizes ? paper.position + paper.size : paper.position;
    scene.Get<PaperWindows>().grab = PaperGrab{window.id, resizes, corner - scene.Get<vox::Ui>().GetMouse()};
}

// He holds it: it follows the mouse until he lets go.
static void UpdateGrab(vox::Scene& scene)
{
    auto& windows = scene.Get<PaperWindows>();
    if (!windows.grab) return;
    const PaperGrab grab = *windows.grab;
    const auto window = std::find_if(windows.shown.begin(), windows.shown.end(), [&](const PaperWindow& window) { return window.id == grab.id; });
    if (window == windows.shown.end() || !IsDown(scene, Action::Select)) // he closed it, or he let go
    {
        windows.grab.reset();
        Save(windows.places);
        return;
    }

    const glm::ivec2 corner = scene.Get<vox::Ui>().GetMouse() + grab.offset;
    Rectangle paper = GetRectangle(scene, *window);
    if (grab.resizes)
    {
        const glm::ivec2 room = scene.Get<vox::Ui>().GetSize() - edge - paper.position; // or it would push itself to the left
        paper.size = FitSize(scene, *window, glm::min(corner - paper.position, room));
        windows.places[grab.id].size = paper.size;
    }
    else
        paper.position = glm::max(glm::min(corner, scene.Get<vox::Ui>().GetSize() - paper.size - edge), GetLeastPosition(*window));
    SetPosition(scene, *window, paper); // also if it only grows, because some belong to the right edge
}

// ---- All of them ----

// Those that are new come to the front.
static void UpdateOrder(PaperWindows& windows)
{
    const auto isShown = [&](const std::string& id) { return std::any_of(windows.shown.begin(), windows.shown.end(), [&](const PaperWindow& window) { return window.id == id; }); };
    std::erase_if(windows.order, [&](const std::string& id) { return !isShown(id); });
    for (const PaperWindow& window : windows.shown)
        if (std::find(windows.order.begin(), windows.order.end(), window.id) == windows.order.end()) windows.order.push_back(window.id);

    const auto getHeight = [&](const PaperWindow& window) { return std::find(windows.order.begin(), windows.order.end(), window.id); };
    std::sort(windows.shown.begin(), windows.shown.end(), [&](const PaperWindow& a, const PaperWindow& b) { return getHeight(a) < getHeight(b); });
}

static void BringToFront(PaperWindows& windows, const std::string& id)
{
    std::erase(windows.order, id);
    windows.order.push_back(id);
}

// Three pencil strokes across the corner
static void DrawCorner(vox::Scene& scene, const Rectangle& corner, bool pointed)
{
    const glm::ivec2 end = corner.position + corner.size - 5; // where the paper isn't torn
    for (int stroke = 1; stroke <= 3; ++stroke)
        for (int i = 0; i <= stroke * 3; ++i) scene.Get<vox::Ui>().Box(end - glm::ivec2(i, stroke * 3 - i), {1, 1}, pointed ? ink : paleInk);
}

// The tape comes off a bit under the mouse, and further while he moves the paper.
static float UpdateTape(PaperWindows& windows, const std::string& id, bool pointed, bool moves, float seconds)
{
    const float wanted = moves ? 1.0f : pointed ? 0.55f : 0.0f;
    const float step = seconds / peelSeconds;
    float& peeled = windows.peeled[id];
    peeled += glm::clamp(wanted - peeled, -step, step);
    return peeled;
}

static void DrawWindow(vox::Scene& scene, const PaperWindow& window, PaperPart pointed, float seconds)
{
    auto& ui = scene.Get<vox::Ui>();
    const auto& grab = scene.Get<PaperWindows>().grab;
    const bool held = grab && grab->id == window.id;
    const Rectangle paper = GetRectangle(scene, window);
    const Rectangle tape = GetTape(window, paper);

    ui.SetTilt(paper.position + paper.size / 2, window.tilt);
    ui.HideMouse(pointed != PaperPart::Inside);
    window.draw(paper.position, paper.size);
    ui.HideMouse(false);
    DrawTape(scene, window.tape, tape.position, UpdateTape(scene.Get<PaperWindows>(), window.id, pointed == PaperPart::Tape, held && !grab->resizes, seconds));
    DrawCorner(scene, GetCorner(paper), pointed == PaperPart::Corner || (held && grab->resizes));
    ui.ResetTilt();
}

// What a click on this one does, if it wasn't for something on it
static void UpdateClicks(vox::Scene& scene, const PaperWindow& window, PaperPart part)
{
    auto& windows = scene.Get<PaperWindows>();
    if (WasClicked(scene))
    {
        BringToFront(windows, window.id);
        if (part != PaperPart::Inside || !windows.claimed) StartGrab(scene, window, part == PaperPart::Corner);
    }
    else if (WasPressed(scene, Action::OpenMenu) && part != PaperPart::Inside && windows.places.erase(window.id) > 0)
        Save(windows.places);
}

void UpdatePaperWindows(vox::Scene& scene, float seconds)
{
    auto& windows = scene.Get<PaperWindows>();
    UpdateOrder(windows);
    UpdateGrab(scene);

    int pointed = -1;
    PaperPart part = PaperPart::None;
    for (int i = static_cast<int>(windows.shown.size()) - 1; i >= 0 && pointed < 0 && !windows.grab; --i)
    {
        part = FindPointedPart(scene, windows.shown[i]);
        if (part != PaperPart::None) pointed = i;
    }
    const bool holdsSomething = IsDown(scene, Action::Select) && !WasPressed(scene, Action::Select); // such as an item, which can go below the tape too
    if (pointed >= 0 && holdsSomething) part = PaperPart::Inside;

    windows.pointed = pointed >= 0 || windows.grab;
    windows.claimed = false;
    for (int i = 0; i < static_cast<int>(windows.shown.size()); ++i) DrawWindow(scene, windows.shown[i], i == pointed ? part : PaperPart::None, seconds);
    if (pointed >= 0) UpdateClicks(scene, windows.shown[pointed], part);
    windows.drawn.clear();
    for (const PaperWindow& window : windows.shown) windows.drawn.push_back(GetRectangle(scene, window));
    windows.shown.clear();
}

glm::ivec2 MoveOffPapers(vox::Scene& scene, glm::ivec2 position)
{
    const glm::ivec2 corner = position - glm::ivec2(textRoom.x / 2, textRoom.y);
    const auto covers = [&](const Rectangle& paper) {
        return glm::all(glm::lessThan(corner, paper.position + paper.size)) && glm::all(glm::lessThan(paper.position, corner + textRoom));
    };
    const std::vector<Rectangle>& drawn = scene.Get<PaperWindows>().drawn;
    if (std::none_of(drawn.begin(), drawn.end(), covers)) return position;
    const glm::ivec2 room = scene.Get<vox::Ui>().GetSize();
    return {room.x / 2, room.y - textFromBottom};
}

void ShowPaper(vox::Scene& scene, PaperWindow window)
{
    scene.Get<PaperWindows>().shown.push_back(std::move(window));
}

void AddPaperWindows(vox::Scene& scene)
{
    Load(scene.Add<PaperWindows>().places);
}
