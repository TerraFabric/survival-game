#include "items/ItemClient.h"

#include "items/ItemTypes.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"
#include "ui/PaperWindowsClient.h"
#include "ui/WidgetsClient.h"

#include <algorithm>

static constexpr int mostTabs = 10; // more don't fit into the smallest window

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
    const vox::NetworkId open = scene.Get<Inventory>().openContainer;
    return open == 0 ? Paper{Paper::Kind::Ground} : Paper{Paper::Kind::Container, {.world = open}};
}

int GetTabsHeight(vox::Scene& scene)
{
    const int count = static_cast<int>(GetTabs(scene).size());
    return count == 0 ? 0 : 2 * GetTabPosition({0, 0}, 0).y + count * tabStep; // as much room below them as above
}

void UpdateContainerTabs(vox::Scene& scene, glm::ivec2 corner)
{
    auto& inventory = scene.Get<Inventory>();
    const std::vector<Tab> tabs = GetTabs(scene);

    Paper chosen = GetSharedPaper(scene);
    const auto isChosen = [&](const Tab& tab) { return tab.paper == chosen; };
    if (std::none_of(tabs.begin(), tabs.end(), isChosen)) chosen = {Paper::Kind::Ground}; // he walked away, or someone took it

    for (int i = 0; i < static_cast<int>(tabs.size()); ++i)
    {
        const Tab& tab = tabs[i];
        const glm::ivec2 position = GetTabPosition(corner, i);
        const bool pointed = IsTabPointed(scene, position);
        if (pointed)
        {
            ClaimMouse(scene);
            inventory.pointedPaper = tab.paper; // also to drop something there
            inventory.pointedTab = tab.container;
        }
        if (pointed && WasClicked(scene)) chosen = tab.paper;
        DrawTab(scene, position, tab.icon, isChosen(tab), pointed && (!inventory.IsDragging() || !FindProblem(scene, inventory.drag->item, tab.paper)));
    }
    inventory.openContainer = chosen.container.world; // 0 for the ground
}
