#include "items/ItemClient.h"

#include "controls/Controls.h"
#include "items/ItemTypes.h"
#include "storage/StorageClient.h"
#include "storage/StorageTypes.h"
#include "ui/ArtClient.h"

#include <vox/ui/Ui.h>

#include <algorithm>

static constexpr glm::ivec2 tabSize(34, 25); // in pixels of the ui
static constexpr int tabStep = 27;           // from one to the next
static constexpr int firstTab = 8;           // below the upper edge of the sheet
static constexpr int hidden = 7;             // this much of a tab is under the sheet
static constexpr int chosenLonger = 6;       // the chosen one sticks out further, and is yellow
static constexpr int mostTabs = 10;          // more don't fit into the smallest window

struct Tab
{
    Paper paper;
    std::string icon;
    vox::Entity container; // not valid for the ground
};

static std::string GetIconName(vox::Scene& scene, vox::Entity container)
{
    if (container.Has<Storage>()) return GetStorageType(scene, container).icon;
    return GetIconName(scene.Get<ItemTypes>().Get(container.Get<GroundItem>().item.type));
}

// The ground is always the first. Empty if there is nothing to choose
static std::vector<Tab> GetTabs(vox::Scene& scene)
{
    std::vector<Tab> tabs;
    for (vox::Entity container : FindContainersInReach(scene, FindOwnPlayer(scene)))
        tabs.push_back({{Paper::Kind::Container, {.world = container.Get<vox::Networked>().id}}, GetIconName(scene, container), container});
    if (tabs.empty()) return {};
    tabs.insert(tabs.begin(), {{Paper::Kind::Ground}, "icon_grid_small", {}});
    if (tabs.size() > mostTabs) tabs.resize(mostTabs);
    return tabs;
}

Paper GetSharedPaper(vox::Scene& scene)
{
    const vox::NetworkId open = scene.Get<OpenContainer>().id;
    return open == 0 ? Paper{Paper::Kind::Ground} : Paper{Paper::Kind::Container, {.world = open}};
}

int GetTabsHeight(vox::Scene& scene)
{
    const int count = static_cast<int>(GetTabs(scene).size());
    return count == 0 ? 0 : 2 * firstTab + count * tabStep;
}

void UpdateContainerTabs(vox::Scene& scene, glm::ivec2 corner)
{
    auto& ui = scene.Get<vox::Ui>();
    auto& inventory = scene.Get<Inventory>();
    const std::vector<Tab> tabs = GetTabs(scene);

    Paper chosen = GetSharedPaper(scene);
    const auto isChosen = [&](const Tab& tab) { return tab.paper == chosen; };
    if (std::none_of(tabs.begin(), tabs.end(), isChosen)) chosen = {Paper::Kind::Ground}; // he walked away, or someone took it

    glm::ivec2 position = corner + glm::ivec2(-hidden, firstTab);
    for (const Tab& tab : tabs)
    {
        const bool pointed = ui.IsMouseOver(position + glm::ivec2(hidden, 0), tabSize - glm::ivec2(hidden, 0));
        if (pointed)
        {
            inventory.pointedPaper = tab.paper; // also to drop something there
            inventory.pointedTab = tab.container;
        }
        if (pointed && WasPressed(scene, Action::Select) && !scene.Get<ItemMenu>().IsOpen()) chosen = tab.paper;

        const int longer = isChosen(tab) ? chosenLonger : 0;
        const glm::ivec2 icon = position + glm::ivec2(hidden + 4 + longer, 4);
        DrawPaper(scene, isChosen(tab) ? "tab_chosen" : "tab", position, tabSize + glm::ivec2(longer, 0));
        DrawPicture(scene, tab.icon, icon);
        if (pointed && (!inventory.IsDragging() || !FindProblem(scene, inventory.drag->item, tab.paper))) DrawRing(scene, icon, {16, 16});
        position.y += tabStep;
    }
    LookInto(scene, chosen.container.world); // 0 for the ground
}
