#pragma once

#include "vox/rendering/Mesh.h"
#include "vox/rendering/MeshBuilder.h"

#include <memory>
#include <string>
#include <unordered_map>

namespace vox
{
    // Reads a 3D model from a .glb or .gltf file, such as Blender exports. All objects in the file become one mesh.
    // It takes the colors of the materials and of the vertices, and the images inside a .glb file, but no bones or animations yet.
    // Throws a std::runtime_error if it can't.
    std::shared_ptr<Mesh> LoadMesh(const std::string& path);

    // The same, but each object is a mesh of its own, by the name that it has in Blender.
    // Each piece keeps its place in the file, so put it in the middle of the world in Blender.
    using MeshPieces = std::unordered_map<std::string, std::shared_ptr<const Mesh>>;
    std::shared_ptr<MeshPieces> LoadMeshPieces(const std::string& path);

    // The same as pieces for a MeshBuilder
    using MeshDataPieces = std::unordered_map<std::string, MeshData>;
    std::shared_ptr<MeshDataPieces> LoadMeshDataPieces(const std::string& path);
}
