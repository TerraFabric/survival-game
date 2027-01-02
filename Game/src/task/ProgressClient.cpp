#include "task/TaskClient.h"

#include "crafting/RecipeBookClient.h"
#include "crafting/Recipes.h"
#include "items/ItemTypes.h"
#include "player/PlayerClient.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"

#include <vox/ui/Ui.h>

#include <algorithm>
#include <string>
#include <variant>

static constexpr glm::ivec2 barSize(50, 7); // in pixels of the ui. The pencil line is 48 long at most
static constexpr int gap = 4;               // between his head and the bar

static constexpr glm::vec4 paperColor(0.89f, 0.83f, 0.67f, 1);
static constexpr glm::vec4 shadowColor(0, 0, 0, 0.35f);

// What he is doing, for each kind of task. A new kind needs one too, or it doesn't compile.
static std::string GetText(vox::Scene&, const WalkToTask&) { return "Walking"; } // not shown now, walking has no progress
static std::string GetText(vox::Scene&, const OpenTask&) { return "Opening"; }   // neither is this, it is done at once
static std::string GetText(vox::Scene&, const DoorTask&) { return "Opening"; }   // the same
static std::string GetText(vox::Scene&, const GrabTask&) { return "Grabbing"; }
static std::string GetText(vox::Scene&, const TakeTask&) { return "Grabbing"; }
static std::string GetText(vox::Scene&, const WearTask&) { return "Putting on"; }
static std::string GetText(vox::Scene&, const WearOwnTask&) { return "Putting on"; }
static std::string GetText(vox::Scene&, const DropTask& task) { return task.item.IsWorn() ? "Taking off" : "Dropping"; }
static std::string GetText(vox::Scene&, const StowTask& task) { return task.item.IsWorn() ? "Taking off" : "Stowing"; }
static std::string GetText(vox::Scene&, const EquipTask&) { return "Equipping"; }
static std::string GetText(vox::Scene& scene, const CraftTask& task) { return scene.Get<Recipes>().Find(task.recipe)->doing; }
static std::string GetText(vox::Scene& scene, const EatTask& task) { return scene.Get<ItemTypes>().Get(task.item.type).meal->isDrink ? "Drinking" : "Eating"; }
static std::string GetText(vox::Scene&, const DrinkTask&) { return "Drinking"; }
static std::string GetText(vox::Scene&, const BuildTask&) { return "Building"; }
static std::string GetText(vox::Scene&, const TakeApartTask&) { return "Taking apart"; }
static std::string GetText(vox::Scene&, const PickUpTask&) { return "Picking up"; }
static std::string GetText(vox::Scene&, const PutDownTask&) { return "Putting down"; }
static std::string GetText(vox::Scene&, const PushTask&) { return "Taking hold"; }

std::optional<TaskProgress> GetTaskProgress(vox::Scene& scene)
{
    for (auto [entity, queue] : scene.Each<TaskQueue>()) // only our player
    {
        if (queue.seconds <= 0) return {};
        const std::string text = std::visit([&](const auto& task) { return GetText(scene, task); }, queue.tasks.front());
        return TaskProgress{text, std::min(queue.secondsPassed / queue.seconds, 1.0f)}; // it waits at the end if the answer takes longer
    }
    return {};
}

bool IsTaskRunning(vox::Scene& scene)
{
    return GetTaskProgress(scene).has_value();
}

// System: a strip of paper with a pencil line that gets longer, and what he does above it. Only for the task of now, not for the whole queue.
static void DrawProgress(vox::Scene& scene, float)
{
    if (scene.Get<RecipeBook>().open) return; // it covers him, and shows the progress itself
    const auto progress = GetTaskProgress(scene);
    const auto head = GetHeadOnScreen(scene);
    if (!progress || !head) return;
    const glm::ivec2 place = MoveOffPapers(scene, *head);

    auto& ui = scene.Get<vox::Ui>();
    const glm::ivec2 position = place - glm::ivec2(barSize.x / 2, barSize.y + gap);
    ui.Box(position + 1, barSize, shadowColor);
    ui.Box(position, barSize, paperColor);
    WriteTextOverWorld(scene, {place.x, position.y - 2}, progress->text);
    DrawPencilLine(scene, position + glm::ivec2(1, 2), static_cast<int>(progress->part * (barSize.x - 2)));
}

void AddTaskProgress(vox::Scene& scene)
{
    scene.AddSystem("DrawProgress", DrawProgress);
}
