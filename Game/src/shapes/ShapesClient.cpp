#include "shapes/Shapes.h"

void AddBox(std::vector<vox::Vertex>& vertices, glm::vec3 position, glm::vec3 size, glm::vec3 color)
{
    for (int axis = 0; axis < 3; ++axis)
        for (float side : {-1.0f, 1.0f})
        {
            glm::vec3 normal(0), right(0), up(0);
            normal[axis] = side;
            right[(axis + 1) % 3] = 1;
            up[(axis + 2) % 3] = 1;

            for (glm::vec2 corner : {glm::vec2(-1, -1), {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}})
            {
                const glm::vec3 place = (normal + right * corner.x + up * corner.y) * size * 0.5f;
                vertices.push_back({position + place + glm::vec3(0, size.y / 2, 0), normal, color});
            }
        }
}

std::shared_ptr<const vox::Mesh> CreateBox(glm::vec3 size, glm::vec3 color)
{
    std::vector<vox::Vertex> vertices;
    AddBox(vertices, glm::vec3(0), size, color);
    return std::make_shared<vox::Mesh>(vertices);
}
