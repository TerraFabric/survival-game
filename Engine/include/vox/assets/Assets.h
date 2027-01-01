#pragma once

#include "vox/assets/AssetCache.h"
#include "vox/assets/LoadMesh.h"
#include "vox/rendering/Mesh.h"
#include "vox/rendering/Texture.h"

#include <filesystem>
#include <memory>
#include <string>

namespace vox
{
    // All files that the game uses, such as models. They stay when the scene changes, if the new one uses them too.
    // Reading a file takes a while, so ask for them while building a scene and not in a system.
    class Assets
    {
    public:
        explicit Assets(const std::string& folder);

        // The path starts in the folder of the assets, such as "items/backpack.glb". Throws a std::runtime_error if it can't be read.
        std::shared_ptr<const Mesh> GetMesh(const std::string& path); // all objects in the file together
        std::shared_ptr<const Mesh> GetMesh(const std::string& path, const std::string& piece); // one object, by its name in Blender
        std::shared_ptr<const MeshDataPieces> GetMeshData(const std::string& path); // all objects by their names, for a MeshBuilder
        std::shared_ptr<const Texture> GetTexture(const std::string& path); // a loose image. Those of a model come with its mesh

        void RemoveUnused(); // SceneManager calls this after a new scene is built

    private:
        std::string GetFullPath(const std::string& path) const;

        std::filesystem::path m_Folder;
        AssetCache<Mesh> m_Meshes;
        AssetCache<MeshPieces> m_Pieces;
        AssetCache<MeshDataPieces> m_Data;
        AssetCache<Texture> m_Textures;
    };
}
