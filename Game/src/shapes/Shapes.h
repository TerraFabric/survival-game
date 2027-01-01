#pragma once

#include <vox/rendering/Mesh.h>

#include <memory>

std::shared_ptr<const vox::Mesh> CreateBox(glm::vec3 size, glm::vec3 color);