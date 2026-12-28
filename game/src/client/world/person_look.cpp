#include "person_look.h"
#include <algorithm>

WornPiece wornPiece(const entt::registry& registry, entt::entity item) {
    const Clothing* clothing = registry.try_get<Clothing>(item); // a backpack has none
    return {registry.get<Item>(item).id, clothing ? *clothing : Clothing{}};
}

std::vector<ShownPart> personParts(const AnimatedModel& survivor, const Appearance& look, const std::vector<WornPiece>& clothes, bool isZombie) {
    const float plain = 0.9f; // the color of these parts in the model, see shapes.py
    glm::vec3 skin = chosen(look, Appearance::Skin).color, hair = chosen(look, Appearance::HairColor).color;
    Clothing stains;
    if (isZombie) {
        skin = glm::mix(skin, glm::vec3(0.45f, 0.53f, 0.38f), 0.7f);
        hair = glm::mix(hair, glm::vec3(0.24f, 0.21f, 0.18f), 0.5f);
        stains = {0.25f, 0.2f};
    }
    std::vector<ShownPart> parts;
    auto add = [&](const std::string& name, glm::vec3 tint, Clothing on) {
        if (const ModelPart* part = survivor.part(name)) parts.push_back({part, tint, on.dirt, on.blood}); // someone bald has no hair
    };
    add("body", glm::vec3(1), {});
    add("skin", skin / plain, stains);
    add("eyebrows", hair / plain, {});
    auto colorOf = [&](const AppearanceChoice& choice) { return (choice.faint ? glm::mix(skin, hair, 0.4f) : hair) / plain; };
    const AppearanceChoice& onTop = chosen(look, Appearance::Hair);
    const AppearanceChoice& beard = chosen(look, Appearance::Beard);
    add("hair_" + onTop.id, colorOf(onTop), {});
    const bool hasHat = std::any_of(clothes.begin(), clothes.end(), [](const WornPiece& piece) { return typeOf(piece.id).wear == Slot::Head; });
    if (!hasHat) add("hair_" + onTop.id + "_top", colorOf(onTop), {}); // or it would go through the hat
    add("beard_" + beard.id, colorOf(beard), {});
    if (isZombie) add("bloody_mouth", glm::vec3(1), {});
    for (const WornPiece& piece : clothes) add(typeOf(piece.id).id, glm::vec3(1), piece.stains); // the parts have the ids of the items
    return parts;
}
