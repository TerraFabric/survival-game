#include "needs/NeedSignsClient.h"

#include "needs/Needs.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"

#include <vox/network/Client.h>
#include <vox/ui/Ui.h>

#include <algorithm>
#include <cmath>

static constexpr int margin = 12; // to the edge of the window, in pixels of the ui
static constexpr glm::ivec2 signSize(34, 36);
static constexpr int signStep = 46; // from one to the next above it
static constexpr float shakeSeconds = 1;
static constexpr float shakeWidth = 4;
static constexpr float shakeSpeed = 35;
static constexpr glm::vec4 shadow(0, 0, 0, 0.35f);
static constexpr glm::vec4 worstPaper(1, 0.42f, 0.36f, 1); // multiplied with the color of the paper

static void ReceiveMoods(vox::Scene& scene, const MoodsMessage& message)
{
    auto& shaking = scene.Get<NeedSigns>().shaking;
    auto& moods = scene.Get<Moods>();
    if (message.levels.size() != shaking.size()) return;
    for (std::size_t i = 0; i < moods.levels.size(); ++i) // the first message is no news, the list is still empty
        if (message.levels[i] > moods.levels[i]) shaking[i] = shakeSeconds;
    moods.levels = message.levels;
}

static int GetShake(float secondsLeft)
{
    return static_cast<int>(std::round(shakeWidth * secondsLeft * std::sin(shakeSpeed * secondsLeft))); // less and less
}

static void DrawSign(vox::Scene& scene, glm::ivec2 position, const NeedType& type, int level)
{
    const int worst = static_cast<int>(type.moods.size());
    const float bad = worst > 1 ? static_cast<float>(level - 1) / static_cast<float>(worst - 1) : 1.0f;
    DrawPicture(scene, "sign", position + glm::ivec2(2, 3), 1, shadow);
    DrawPicture(scene, "sign", position, 1, glm::mix(glm::vec4(1), worstPaper, bad));
    DrawPicture(scene, "tape4", position + glm::ivec2(7, -6));
    DrawPicture(scene, type.icon, position + 5);
    for (int mark = 0; mark < level; ++mark) scene.Get<vox::Ui>().Box(position + glm::ivec2(5 + mark * 6, 30), {4, 3}, ink);
}

// On the left of its sign
static void DrawAbout(vox::Scene& scene, glm::ivec2 sign, const Mood& mood)
{
    const int width = 20 + std::max(GetTextWidth(scene, Font::Hand, mood.name), GetTextWidth(scene, Font::Hand, mood.about));
    const glm::ivec2 position = sign - glm::ivec2(width + 6, 8);
    DrawPaper(scene, "note", position, {width, 48});
    WriteText(scene, Font::Hand, position + glm::ivec2(10, 4), mood.name, ink);
    WriteText(scene, Font::Hand, position + glm::ivec2(10, 23), mood.about, softInk);
}

// System: one sign above the other, from the lower right corner
static void DrawNeedSigns(vox::Scene& scene, float seconds)
{
    auto& signs = scene.Get<NeedSigns>();
    const std::vector<int>& levels = scene.Get<Moods>().levels;
    const auto& ui = scene.Get<vox::Ui>();
    const std::vector<NeedType>& types = scene.Get<NeedTypes>().GetAll();
    signs.pointed = false;
    glm::ivec2 position = ui.GetSize() - margin - signSize;
    for (std::size_t i = 0; i < levels.size(); ++i)
    {
        signs.shaking[i] = std::max(signs.shaking[i] - seconds, 0.0f);
        const int level = std::min(levels[i], static_cast<int>(types[i].moods.size()));
        if (level <= 0) continue;

        DrawSign(scene, position + glm::ivec2(GetShake(signs.shaking[i]), 0), types[i], level);
        if (ui.IsMouseOver(position, signSize) && !scene.Get<PaperWindows>().pointed) // or a paper lies on it
        {
            signs.pointed = true;
            DrawAbout(scene, position, types[i].moods[level - 1]);
        }
        position.y -= signStep;
    }
}

void AddNeedSigns(vox::Scene& scene)
{
    const std::vector<NeedType>& types = scene.Get<NeedTypes>().GetAll();
    for (const NeedType& type : types) CheckPicture(scene, type.icon); // now, and not when he gets hungry
    scene.Add<Moods>();
    scene.Add<NeedSigns>().shaking.resize(types.size());
    scene.Get<vox::Client>().On<MoodsMessage>([&scene](const MoodsMessage& message) { ReceiveMoods(scene, message); });
    scene.AddSystem(DrawNeedSigns);
}
