#include "player_outfit.h"
#include "client/world/person_look.h"
#include "shared/combat.h"
#include "shared/day.h"
#include "shared/items.h"
#include "shared/lamps.h"
#include <engine/animation/animator.h>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

// From the space of an item that lies on the ground to that of the character, as he was modeled.
static glm::mat4 inHand(const AnimatedModel& model, int hand, const ItemType& item, const Mesh& mesh) {
    glm::mat4 space = model.boneSpace(hand);
    glm::vec3 along = glm::normalize(glm::vec3(space[1])); // a bone points along its own y, here to the fingers
    glm::vec3 palm = glm::vec3(space[3]) + along * 0.085f;
    // Long things point to the side of the thumb, which is the front, and a blade points where the fingers do.
    glm::vec3 front = glm::normalize(glm::vec3(0, 0, 1) - along * along.z);
    glm::mat4 place(glm::vec4(front, 0), glm::vec4(glm::cross(along, front), 0), glm::vec4(along, 0), glm::vec4(palm, 1));
    place = glm::scale(place, glm::vec3(1 / model.scale)); // the character is drawn larger than he is, and the item is not
    return glm::translate(place, -glm::vec3(item.grip, (mesh.low.y + mesh.high.y) / 2, 0));
}

// The same for something that hangs from the fingers by its top, such as a lantern.
static glm::mat4 hangingFrom(const AnimatedModel& model, int hand, const Mesh& mesh) {
    glm::mat4 space = model.boneSpace(hand);
    glm::vec3 along = glm::normalize(glm::vec3(space[1]));
    glm::vec3 palm = glm::vec3(space[3]) + along * 0.085f;
    glm::vec3 front = glm::normalize(glm::vec3(0, 0, 1) - along * along.z);
    glm::mat4 place(glm::vec4(glm::cross(front, along), 0), glm::vec4(front, 0), glm::vec4(along, 0), glm::vec4(palm, 1));
    place = glm::scale(place, glm::vec3(1 / model.scale));
    return glm::translate(place, glm::vec3(0, 0.01f - mesh.high.y, 0));
}

static glm::mat4 onShoulder(const AnimatedModel& model) {
    glm::mat4 place = glm::translate(glm::mat4(1), glm::vec3(0.27f, 1.53f, 0)); // the left one, so the right hand is free for a tool
    place = glm::rotate(place, -glm::half_pi<float>(), glm::vec3(0, 1, 0)); // long things from the back to the front
    return glm::scale(place, glm::vec3(1 / model.scale));
}

// He puts it down or gives it away. It can be gone, or someone else can hold it already.
void PlayerOutfit::letGo(entt::entity item) {
    if (!registry().valid(item)) return;
    const Attached* attached = registry().try_get<Attached>(item);
    if (attached && attached->to == entity()) registry().remove<Attached>(item);
}

void PlayerOutfit::update(float) {
    letGo(held);
    letGo(lamp);
    letGo(carried);
    held = lamp = carried = entt::null;

    Animator& animator = get<Animator>();
    const AnimatedModel& model = *animator.model;
    std::vector<WornPiece> clothes;
    const bool asleep = isAsleep(registry(), entity()); // then he puts everything down that would go through the mattress
    for (entt::entity container : get<Carrier>().containers) {
        if (const Item* worn = registry().try_get<Item>(container)) {
            if (asleep && worn->type().wear == Slot::Back) continue;
            clothes.push_back(wornPiece(registry(), container));
            continue;
        }
        if (asleep) continue;
        for (entt::entity item : registry().get<Container>(container).items) { // the hands
            const ItemType& type = registry().get<Item>(item).type();
            if (type.size == Size::Bulky) carried = item;
            else if (const Lamp* light = registry().try_get<Lamp>(item)) lamp = lamp == entt::null || light->on ? item : lamp; // rather one that burns
            else if (held == entt::null || (type.grip != 0 && registry().get<Item>(held).type().grip == 0)) held = item; // rather a tool
        }
    }
    const TryOn* tried = registry().try_get<TryOn>(entity()); // he is still choosing how he looks
    animator.parts = personParts(model, tried ? tried->look : get<Appearance>(), tried ? tried->clothes : clothes, false);
    if (registry().all_of<Attack>(entity()))
        if (const entt::entity weapon = weaponInHands(registry(), entity()); weapon != entt::null) held = weapon;
    auto putInHand = [&](entt::entity item, const char* bone) {
        const int hand = model.bone(bone);
        const ItemType& type = registry().get<Item>(item).type();
        const Mesh& mesh = *registry().get<Model>(item).mesh;
        const bool hangs = type.light && type.light->hangs;
        registry().emplace_or_replace<Attached>(item, entity(), hand, hangs ? hangingFrom(model, hand, mesh) : inHand(model, hand, type, mesh));
    };
    const bool lampOnRight = lamp != entt::null && carried != entt::null; // then he can't show a tool as well
    if (lampOnRight) held = entt::null;
    if (held != entt::null) putInHand(held, "Hand.R");
    if (lamp != entt::null) putInHand(lamp, lampOnRight ? "Hand.R" : "Hand.L");
    if (carried != entt::null) registry().emplace_or_replace<Attached>(carried, entity(), model.bone("Chest"), onShoulder(model));
    const std::string clip = animator.clip ? animator.clip->name : "";
    const bool needsBothHands = clip == "Slash" || clip == "Swing" || clip == "Shove";
    const std::string leftArm = carried != entt::null ? "Carry" : lamp != entt::null ? "Hold_Light" : "";
    animator.playOnTop(needsBothHands ? "" : leftArm, "UpperArm.L");
}
