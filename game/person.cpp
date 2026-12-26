#include "person.h"

std::vector<Vertex> makePerson() {
    const glm::vec3 skin(0.85f, 0.62f, 0.48f), hair(0.24f, 0.17f, 0.15f), jacket(0.25f, 0.45f, 0.62f),
                    pants(0.27f, 0.27f, 0.34f), boots(0.42f, 0.26f, 0.18f), backpack(0.80f, 0.45f, 0.20f);

    std::vector<Vertex> person;
    for (float side : {-1.0f, 1.0f}) {
        addBox(person, {side * 0.12f, 0.06f, 0.04f}, {0.20f, 0.12f, 0.32f}, boots);
        addBox(person, {side * 0.12f, 0.48f, 0.00f}, {0.18f, 0.72f, 0.22f}, pants);
        addBox(person, {side * 0.32f, 1.13f, 0.00f}, {0.16f, 0.58f, 0.20f}, jacket);
        addBox(person, {side * 0.32f, 0.78f, 0.00f}, {0.13f, 0.12f, 0.16f}, skin);
    }
    addBox(person, {0, 1.14f, 0.00f}, {0.46f, 0.60f, 0.28f}, jacket);
    addBox(person, {0, 1.59f, 0.00f}, {0.28f, 0.30f, 0.28f}, skin);
    addBox(person, {0, 1.72f, -0.03f}, {0.34f, 0.16f, 0.36f}, hair);
    addBox(person, {0, 1.18f, -0.23f}, {0.36f, 0.44f, 0.18f}, backpack);
    return person;
}
