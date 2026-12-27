#include "recipe_text.h"

std::string partsText(const std::vector<Work::Part>& parts) {
    std::string text;
    for (const Work::Part& part : parts) text += (text.empty() ? "" : ", ") + nameOf(Item{part.item, part.count});
    return text;
}

std::vector<std::string> recipeTip(const Recipe& recipe) {
    std::vector<std::string> tip{"Uses " + partsText(recipe.materials)};
    for (const std::string& use : recipe.tools) tip.push_back("Needs a tool for " + use);
    return tip;
}

std::string recipeProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe, bool isFar) {
    if (!isFar) return craftProblem(registry, player, usable, recipe);
    return hasLevel(registry, player, recipe) ? "" : "Your skill is too low";
}
