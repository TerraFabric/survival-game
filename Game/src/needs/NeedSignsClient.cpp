#include "needs/NeedSignsClient.h"

#include "needs/Needs.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"
#include "player/PlayerClient.h"

#include <vox/network/Client.h>
#include <vox/ui/Ui.h>

#include <algorithm>
#include <cmath>
#include <string>

static constexpr int margin = 12; // to the edge of the window, in pixels of the ui
static constexpr glm::ivec2 signSize(34, 36);
static constexpr int signStep = 46; // from one to the next above it
static constexpr float shakeSeconds = 1;
static constexpr float shakeWidth = 4;
static constexpr float shakeSpeed = 35;
static constexpr glm::vec4 shadow(0, 0, 0, 0.35f);
static constexpr glm::vec4 worstPaper(1, 0.42f, 0.36f, 1); // multiplied with the color of the paper
static constexpr int worstBreath = 3; // exhausted
static constexpr const char* breathIcon = "icon_exertion";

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

static void DrawSign(vox::Scene& scene, glm::ivec2 position, const std::string& icon, int level, int worst)
{
    const float bad = worst > 1 ? static_cast<float>(level - 1) / static_cast<float>(worst - 1) : 1.0f;
    DrawPicture(scene, "sign", position + glm::ivec2(2, 3), 1, shadow);
    DrawPicture(scene, "sign", position, 1, glm::mix(glm::vec4(1), worstPaper, bad));
    DrawPicture(scene, "tape4", position + glm::ivec2(7, -6));
    DrawPicture(scene, icon, position + 5);
    for (int mark = 0; mark < level; ++mark) scene.Get<vox::Ui>().Box(position + glm::ivec2(5 + mark * 6, 30), {4, 3}, ink);
}

// On the left of its sign
static void DrawAbout(vox::Scene& scene, glm::ivec2 sign, const std::string& name, const std::string& about)
{
    const int width = 20 + std::max(GetTextWidth(scene, Font::Hand, name), GetTextWidth(scene, Font::Hand, about));
    const glm::ivec2 position = sign - glm::ivec2(width + 6, 8);
    DrawPaper(scene, "note", position, {width, 48});
    WriteText(scene, Font::Hand, position + glm::ivec2(10, 4), name, ink);
    WriteText(scene, Font::Hand, position + glm::ivec2(10, 23), about, softInk);
}

static bool IsPointed(vox::Scene& scene, glm::ivec2 sign)
{
    return scene.Get<vox::Ui>().IsMouseOver(sign, signSize) && !scene.Get<PaperWindows>().pointed; // or a paper lies on it
}

// From 0, which is fine, to worstBreath
static int GetBreathLevel(const Breath& breath)
{
    if (breath.exhausted) return worstBreath;
    return breath.left < 0.25f ? 2 : breath.left < 0.5f ? 1 : 0;
}

// The last one, because it comes and goes all the time and the others shouldn't jump.
// It isn't a need of the server: our game predicts the breath, so the sign is never late.
static void DrawBreathSign(vox::Scene& scene, glm::ivec2 position)
{
    static constexpr const char* names[worstBreath] = {"Breathing hard", "Out of breath", "Exhausted"};
    for (auto [entity, prediction] : scene.Each<Prediction>()) // only our player
    {
        const int level = GetBreathLevel(prediction.movement.breath);
        if (level == 0) return;
        DrawSign(scene, position, breathIcon, level, worstBreath);
        if (!IsPointed(scene, position)) return;
        scene.Get<NeedSigns>().pointed = true;
        DrawAbout(scene, position, names[level - 1], level == worstBreath ? "You can't run until you have rested." : "Running costs breath. Walk or stand still.");
    }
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

        DrawSign(scene, position + glm::ivec2(GetShake(signs.shaking[i]), 0), types[i].icon, level, static_cast<int>(types[i].moods.size()));
        if (IsPointed(scene, position)) // or a paper lies on it
        {
            signs.pointed = true;
            const Mood& mood = types[i].moods[level - 1];
            DrawAbout(scene, position, mood.name, mood.about);
        }
        position.y -= signStep;
    }
    DrawBreathSign(scene, position);
}

void AddNeedSigns(vox::Scene& scene)
{
    const std::vector<NeedType>& types = scene.Get<NeedTypes>().GetAll();
    for (const NeedType& type : types) CheckPicture(scene, type.icon); // now, and not when he gets hungry
    CheckPicture(scene, breathIcon);
    scene.Add<Moods>();
    scene.Add<NeedSigns>().shaking.resize(types.size());
    scene.Get<vox::Client>().On<MoodsMessage>([&scene](const MoodsMessage& message) { ReceiveMoods(scene, message); });
    scene.AddSystem("DrawNeedSigns", DrawNeedSigns);
}
