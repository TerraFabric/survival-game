#pragma once

#include <vox/rendering/Mesh.h>

#include <memory>
#include <vector>

// Both boxes stand on the ground.
std::shared_ptr<const vox::Mesh> CreateBox(glm::vec3 size, glm::vec3 color);
void AddBox(std::vector<vox::Vertex>& vertices, glm::vec3 position, glm::vec3 size, glm::vec3 color); // to make a mesh of several. position: the middle of its lower side
