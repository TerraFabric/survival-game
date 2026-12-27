#include "player_outfit.h"
#include "shared/day.h"
#include "shared/items.h"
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
    letGo(carried);
    held = carried = entt::null;

    // The parts of the model have the ids of the items.
    Animator& animator = get<Animator>();
    const AnimatedModel& model = *animator.model;
    animator.parts = {model.part("body")};
    const bool asleep = isAsleep(registry(), entity()); // then he puts everything down that would go through the mattress
    for (entt::entity container : get<Carrier>().containers) {
        if (const Item* worn = registry().try_get<Item>(container)) {
            if (asleep && worn->type().wear == Slot::Back) continue;
            if (const ModelPart* part = model.part(worn->type().id)) animator.parts.push_back(part);
            continue;
        }
        if (asleep) continue;
        for (entt::entity item : registry().get<Container>(container).items) { // the hands
            const ItemType& type = registry().get<Item>(item).type();
            if (type.size == Size::Bulky) carried = item;
            else if (held == entt::null || (type.grip != 0 && registry().get<Item>(held).type().grip == 0)) held = item; // rather a tool
        }
    }
    const int hand = model.bone("Hand.R");
    if (held != entt::null) registry().emplace_or_replace<Attached>(held, entity(), hand, inHand(model, hand, registry().get<Item>(held).type(), *registry().get<Model>(held).mesh));
    if (carried != entt::null) registry().emplace_or_replace<Attached>(carried, entity(), model.bone("Chest"), onShoulder(model));
    const bool needsBothHands = animator.clip && animator.clip->name == "Slash";
    animator.playOnTop(carried != entt::null && !needsBothHands ? "Carry" : "", "UpperArm.L"); // his left arm holds it
}
