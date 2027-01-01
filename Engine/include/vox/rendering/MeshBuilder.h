#pragma once

#include "vox/rendering/Mesh.h"

#include <glm/glm.hpp>
#include <map>
#include <memory>
#include <vector>

namespace vox
{
    // A shape that isn't on the graphics card yet, so it can become a part of a mesh
    struct MeshData
    {
        std::vector<Vertex> vertices;
        std::vector<Surface> surfaces;
    };

    // Where a piece goes in the new mesh
    struct PiecePlace
    {
        glm::vec3 position{0};
        glm::vec3 stretch{1};
        glm::vec2 uvStretch{1}; // the same as above for the side that u follows, and the texture repeats instead of getting longer
    };

    // Puts pieces of models together into one mesh, such as a wall out of boards. That is faster to draw than one entity for each piece.
    class MeshBuilder
    {
    public:
        void Add(const MeshData& piece, const PiecePlace& place = {});
        std::shared_ptr<const Mesh> Build() const;

    private:
        std::map<std::shared_ptr<const Texture>, std::vector<Vertex>> m_Groups; // what shares a texture is drawn together
    };
}
