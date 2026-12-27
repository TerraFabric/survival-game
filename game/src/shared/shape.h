#pragma once
#include "data_file.h"
#include <glm/glm.hpp>
#include <vector>

// A simple shape made of boxes, as the data files describe it. It stands on the ground, which is at 0.
struct Box {
    glm::vec3 center, size, color;
};

std::vector<Box> readShape(Entry& entry); // the "shape" of an entry
