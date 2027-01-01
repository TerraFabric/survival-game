#include "notice/NoticeClient.h"

#include "player/PlayerClient.h"
#include "task/TaskClient.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"

#include <algorithm>

static constexpr float showSeconds = 2;
static constexpr float fadeSeconds = 0.5f;  // the last part of it
static constexpr float pixelsPerSecond = 6; // it goes up slowly
static constexpr int gap = 2;               // between his head and the text, in pixels of the ui

// Data of the scene
struct Notice
{
    std::string text;
    float secondsLeft = 0; // 0: there is none
};

void ShowNotice(vox::Scene& scene, const std::string& text)
{
    if (!text.empty()) scene.Get<Notice>() = {text, showSeconds};
}

// System
static void DrawNotice(vox::Scene& scene, float seconds)
{
    auto& notice = scene.Get<Notice>();
    notice.secondsLeft -= seconds;
    if (notice.secondsLeft <= 0) return;

    const auto head = GetHeadOnScreen(scene);
    if (!head) return;
    const glm::ivec2 place = MoveOffPapers(scene, *head);

    const int up = static_cast<int>((showSeconds - notice.secondsLeft) * pixelsPerSecond);
    const int room = IsTaskRunning(scene) ? progressHeight : gap; // the progress of a task is there
    WriteTextOverWorld(scene, place - glm::ivec2(0, room + up), notice.text, std::min(notice.secondsLeft / fadeSeconds, 1.0f));
}

void AddNotices(vox::Scene& scene)
{
    scene.Add<Notice>();
    scene.AddSystem("DrawNotice", DrawNotice);
}
