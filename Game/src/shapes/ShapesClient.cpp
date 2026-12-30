#include "shapes/Shapes.h"

std::shared_ptr<const vox::Mesh> CreateBox(glm::vec3 size, glm::vec3 color)
{
    std::vector<vox::Vertex> vertices;
    for (int axis = 0; axis < 3; ++axis)
        for (float side : {-1.0f, 1.0f})
        {
            glm::vec3 normal(0), right(0), up(0);
            normal[axis] = side;
            right[(axis + 1) % 3] = 1;
            up[(axis + 2) % 3] = 1;

            for (glm::vec2 corner : {glm::vec2(-1, -1), {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}})
            {
                const glm::vec3 position = (normal + right * corner.x + up * corner.y) * size * 0.5f;
                vertices.push_back({position + glm::vec3(0, size.y / 2, 0), normal, color});
            }
        }
    return std::make_shared<vox::Mesh>(vertices);
}