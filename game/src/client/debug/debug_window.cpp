#include "debug_window.h"
#include "client/world/mouse_ray.h"
#include "shared/components.h"
#include "shared/health.h"
#include "shared/items.h"
#include "shared/needs.h"
#include "shared/professions.h"
#include "shared/skills.h"
#include "shared/zombies.h"
#include <engine/platform/input.h>
#include <engine/scene/components.h>
#include <imgui.h>

// A list that opens with a click. Name: gives the text of each line.
template <typename Name>
static void choose(const char* label, int& chosen, int count, const Name& name) {
    if (!ImGui::BeginCombo(label, name(chosen).c_str())) return;
    for (int i = 0; i < count; ++i)
        if (ImGui::Selectable((name(i) + "##" + std::to_string(i)).c_str(), i == chosen)) chosen = i; // what comes after ## is not shown, and makes each line unique
    ImGui::EndCombo();
}

std::optional<DebugAction> DebugWindow::update(const entt::registry& registry, entt::entity player, const Input& input, float hour) {
    wanted.reset();
    clicked = false;
    if (ImGui::IsKeyPressed(ImGuiKey_F1, false)) open = !open;
    if (!open) return {};

    ImGui::SetNextWindowSize({380, 520}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Debug (F1)", &open) && ImGui::BeginTabBar("tabs")) {
        if (registry.get<Player>(player).dead || !registry.all_of<Profession, Skills, Condition, Health>(player) || !registry.get<Profession>(player).id) {
            ImGui::TextWrapped("Start a survivor first.");
        } else {
            if (ImGui::BeginTabItem("Items")) {
                showItems();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Skills")) {
                showSkills(registry, player);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Body")) {
                showBody(registry, player);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("World")) {
                showWorld(registry, player, hour);
                clickInWorld(registry, input); // only while this tab is open, so it is never on by accident
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
    return wanted;
}

void DebugWindow::showItems() {
    ImGui::InputTextWithHint("##search", "Search", search, sizeof(search));
    ImGui::SliderInt("How many", &count, 1, 100);
    count = glm::clamp(count, 1, DebugAction::mostItems); // Ctrl and a click on the slider lets you type any number
    ImGui::TextDisabled("Click one to get it. What doesn't fit lands on the ground.");
    const ImGuiTextFilter filter(search);
    if (ImGui::BeginChild("items"))
        for (int i = 0; i < itemTypeCount(); ++i) {
            const ItemType& type = typeOf(ItemId(i));
            const std::string line = type.name + "  (" + type.id + ")";
            if (filter.PassFilter(line.c_str()) && ImGui::Selectable(line.c_str())) wanted = {.kind = DebugAction::GiveItem, .what = i, .amount = float(count)};
        }
    ImGui::EndChild();
}

void DebugWindow::showSkills(const entt::registry& registry, entt::entity player) {
    const ProfessionId now = *registry.get<Profession>(player).id;
    ImGui::Text("Profession: %s", typeOf(now).name.c_str());
    choose("##profession", profession, professionCount(), [](int i) { return typeOf(ProfessionId(i)).name; });
    ImGui::SameLine();
    if (ImGui::Button("Change")) wanted = {.kind = DebugAction::ChangeProfession, .what = profession};
    ImGui::TextDisabled("This also resets the skills to what it starts with.");

    ImGui::SeparatorText("Skills");
    if (ImGui::Button("Reset")) wanted = {.kind = DebugAction::ChangeProfession, .what = int(now)};
    ImGui::SetItemTooltip("Back to the start of this profession");
    ImGui::SameLine();
    if (ImGui::Button("All to 0")) wanted = {.kind = DebugAction::SetSkill, .what = DebugAction::all};
    ImGui::SameLine();
    if (ImGui::Button("All to the most")) wanted = {.kind = DebugAction::SetSkill, .what = DebugAction::all, .amount = float(maxLevel)};
    if (ImGui::Button("Learn all recipes and buildings")) wanted = {.kind = DebugAction::LearnAll};
    ImGui::SameLine();
    if (ImGui::Button("Forget them")) wanted = {.kind = DebugAction::ForgetAll};
    ImGui::SetItemTooltip("All but what everyone knows, and what the skills teach");
    for (int i = 0; i < skillCount(); ++i) {
        const int before = registry.get<Skills>(player).list[i].level;
        int level = before;
        ImGui::SliderInt(typeOf(SkillId(i)).name.c_str(), &level, 0, maxLevel, "%d", ImGuiSliderFlags_AlwaysClamp);
        if (level != before) wanted = {.kind = DebugAction::SetSkill, .what = i, .amount = float(level)};
    }
}

void DebugWindow::showBody(const entt::registry& registry, entt::entity player) {
    ImGui::ProgressBar(registry.get<Health>(player).whole / mostHealth, {-1, 0}, ("Health " + std::to_string(int(registry.get<Health>(player).whole))).c_str());
    if (ImGui::Button("Heal")) wanted = {.kind = DebugAction::Heal};
    ImGui::SameLine();
    if (ImGui::Button("Damage 10")) wanted = {.kind = DebugAction::Damage, .amount = 10};
    ImGui::SameLine();
    if (ImGui::Button("Damage 50")) wanted = {.kind = DebugAction::Damage, .amount = 50};
    ImGui::SameLine();
    if (ImGui::Button("Kill me")) wanted = {.kind = DebugAction::Damage, .amount = 2 * mostHealth};
    if (ImGui::Checkbox("Nothing hurts me", &unhurt)) wanted = {.kind = DebugAction::SetUnhurt, .amount = unhurt ? 1.0f : 0.0f};
    if (ImGui::Checkbox("Zombies don't see me", &unseen)) wanted = {.kind = DebugAction::SetUnseen, .amount = unseen ? 1.0f : 0.0f};

    ImGui::SeparatorText("Wounds");
    choose("Wound", wound, woundTypeCount(), [](int i) { return typeOf(WoundId(i)).name; });
    choose("Where", part, partCount(), [](int i) { return typeOf(PartId(i)).name; });
    if (ImGui::Button("Hurt me")) wanted = {.kind = DebugAction::Hurt, .what = wound, .part = part};

    ImGui::SeparatorText("Sickness"); // the client never knows how sick he is, so this can't show it
    choose("Sickness", sickness, sicknessCount(), [](int i) { return typeOf(SicknessId(i)).id; });
    ImGui::SliderFloat("How bad", &sick, 0, 1, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::Button("Make me this sick")) wanted = {.kind = DebugAction::SetSickness, .what = sickness, .amount = sick};

    ImGui::SeparatorText("Needs");
    if (ImGui::Button("All fine")) wanted = {.kind = DebugAction::SetNeed, .what = DebugAction::all};
    for (int i = 0; i < needCount(); ++i) {
        const NeedType& type = typeOf(NeedId(i));
        if (type.measures != NeedType::Nothing) continue; // his wounds and sicknesses decide these
        const float before = registry.get<Condition>(player).needs[i];
        float need = before;
        if (ImGui::SliderFloat((type.name + "##" + type.id).c_str(), &need, 0, mostNeed, "%.0f", ImGuiSliderFlags_AlwaysClamp))
            wanted = {.kind = DebugAction::SetNeed, .what = i, .amount = need};
    }
}

void DebugWindow::showWorld(const entt::registry& registry, entt::entity player, float hour) {
    int zombies = 0;
    for (auto [entity, zombie] : registry.view<const Zombie>(entt::exclude<Corpse>).each()) ++zombies;
    const glm::vec3 feet = registry.get<Transform>(player).position;
    ImGui::Text("Frames per second: %.0f", ImGui::GetIO().Framerate);
    ImGui::Text("You are at x %.1f, y %.1f, z %.1f", feet.x, feet.y, feet.z);
    ImGui::Text("Things in the world: %d, living zombies: %d", int(registry.view<const Transform>().size()), zombies);

    ImGui::SeparatorText("Time");
    float wantedHour = hour;
    if (ImGui::SliderFloat("Hour", &wantedHour, 0, 23.9f, "%.1f", ImGuiSliderFlags_AlwaysClamp)) wanted = {.kind = DebugAction::SetHour, .amount = wantedHour};

    ImGui::SeparatorText("A left click in the world");
    ImGui::RadioButton("Does what it always does", &click, Nothing);
    ImGui::RadioButton("Takes me there", &click, GoThere);
    ImGui::RadioButton("Puts a zombie there", &click, ZombieThere);
    choose("Zombie", zombie, zombieTypeCount(), [](int i) { return typeOf(ZombieId(i)).name; });

    ImGui::SeparatorText("Everything");
    if (ImGui::Button("Kill all zombies")) wanted = {.kind = DebugAction::KillZombies};
    ImGui::SameLine();
    if (ImGui::Button("Finish all blueprints")) wanted = {.kind = DebugAction::FinishBlueprints};
}

void DebugWindow::clickInWorld(const entt::registry& registry, const Input& input) {
    if (click == Nothing || !input.wasPressed(Key::MouseLeft)) return;
    clicked = true;
    wanted = {.kind = click == GoThere ? DebugAction::GoTo : DebugAction::AddZombie, .what = zombie, .position = mouseRay(registry, input).ground};
}
