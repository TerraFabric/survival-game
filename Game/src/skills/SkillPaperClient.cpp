#include "skills/SkillPaperClient.h"

#include "controls/Controls.h"
#include "items/ItemClient.h"
#include "skills/SkillTypes.h"
#include "skills/Skills.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"
#include "ui/WidgetsClient.h"

#include <vox/ui/Ui.h>

#include <string>

static constexpr glm::ivec2 paperPosition(258, 12); // between the tabs of the sheet on the left and the backpack
static constexpr int paperWidth = 202;
static constexpr int leftText = 14;
static constexpr int firstRow = 30;                       // below the title
static constexpr int rowHeight = paperRowHeight;
static constexpr int rowsPerSkill = 3;                    // the name, the boxes, and how it grows
static constexpr int belowRows = 10;
static constexpr int iconWidth = 21;                      // with the space after it
static constexpr glm::ivec2 boxSize(12, 10);              // one for each level
static constexpr int boxStep = 14;
static constexpr glm::vec4 pencil(0.70f, 0.18f, 0.14f, 0.75f); // fills the boxes

static void WriteAtRight(vox::Scene& scene, glm::ivec2 row, int width, const std::string& text, glm::vec4 color)
{
    WriteText(scene, Font::Hand, row + glm::ivec2(width - leftText - GetTextWidth(scene, Font::Hand, text), 0), text, color);
}

// filled: from 0 to 1
static void DrawLevelBox(vox::Scene& scene, glm::ivec2 position, float filled)
{
    auto& ui = scene.Get<vox::Ui>();
    const glm::ivec2 inside = boxSize - 2;
    ui.Box(position + 1, {static_cast<int>(filled * static_cast<float>(inside.x)), inside.y}, pencil);
    ui.Box(position, {boxSize.x, 1}, softInk);
    ui.Box(position + glm::ivec2(0, boxSize.y - 1), {boxSize.x, 1}, softInk);
    ui.Box(position + glm::ivec2(0, 1), {1, inside.y}, softInk);
    ui.Box(position + glm::ivec2(boxSize.x - 1, 1), {1, inside.y}, softInk);
}

// One box for each level. The one that he works on is filled as far as he is
static void DrawLevels(vox::Scene& scene, glm::ivec2 position, const Skill& skill)
{
    for (int level = 0; level < maxLevel; ++level)
    {
        float filled = level < skill.level ? 1.0f : 0.0f;
        if (level == skill.level) filled = skill.experience / experienceForNextLevel[level];
        DrawLevelBox(scene, position + glm::ivec2(level * boxStep, 0), filled);
    }
}

static std::string GetProgressText(const Skill& skill)
{
    if (skill.level >= maxLevel) return "the best";
    return std::to_string(static_cast<int>(skill.experience)) + " / " + std::to_string(static_cast<int>(experienceForNextLevel[skill.level]));
}

static void DrawSkill(vox::Scene& scene, glm::ivec2 row, int width, const SkillType& type, const Skill& skill)
{
    const glm::ivec2 left(leftText, 0);
    DrawPicture(scene, type.icon, row + left + glm::ivec2(0, 2));
    WriteText(scene, Font::Hand, row + left + glm::ivec2(iconWidth, 0), type.name, ink);
    WriteAtRight(scene, row, width, "level " + std::to_string(skill.level), ink);

    row.y += rowHeight;
    DrawLevels(scene, row + left + glm::ivec2(0, 5), skill);
    WriteAtRight(scene, row, width, GetProgressText(skill), softInk);

    row.y += rowHeight;
    WriteText(scene, Font::Hand, row + left, type.about, softInk);
}

static void DrawSkills(vox::Scene& scene, glm::ivec2 position, glm::ivec2 size)
{
    DrawPaper(scene, "paper_squares", position, size);
    DrawTitle(scene, position + glm::ivec2(leftText, 5), "Skills");

    const std::vector<SkillType>& types = scene.Get<SkillTypes>().GetAll();
    const std::vector<Skill>& skills = scene.Get<Skills>().list;
    for (std::size_t i = 0; i < types.size() && i < skills.size(); ++i) // none until the server has sent them
        DrawSkill(scene, position + glm::ivec2(0, firstRow + static_cast<int>(i) * rowsPerSkill * rowHeight), size.x, types[i], skills[i]);
}

static void ShowSkills(vox::Scene& scene)
{
    PaperWindow window;
    window.id = "skills";
    window.position = paperPosition;
    window.withoutRows = firstRow + belowRows;
    window.size = {paperWidth, window.withoutRows + static_cast<int>(scene.Get<SkillTypes>().GetAll().size()) * rowsPerSkill * rowHeight};
    window.leastSize = window.size;
    window.tape = "tape2";
    window.tilt = -0.012f;
    window.draw = [&scene](glm::ivec2 position, glm::ivec2 size) { DrawSkills(scene, position, size); };
    ShowPaper(scene, window);
}

// System: opens and closes the SkillPaper, and shows it
static void UpdateSkillPaper(vox::Scene& scene, float)
{
    auto& paper = scene.Get<SkillPaper>();
    paper.pointed = DrawRoundButton(scene, 2, "icon_skills", Action::OpenSkills, paper.open);
    if (WasPressed(scene, Action::OpenSkills) || (paper.pointed && WasClicked(scene))) paper.open = !paper.open;
    if (paper.open) ShowSkills(scene);
}

void AddSkillPaper(vox::Scene& scene)
{
    scene.Add<SkillPaper>();
    scene.AddSystem(UpdateSkillPaper);
}
