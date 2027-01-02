#include "vox/assets/Assets.h"

#include "vox/assets/LoadTexture.h"

#include <stdexcept>

namespace vox
{
    Assets::Assets(const std::string& folder)
        : m_Folder(folder), m_Meshes(LoadMesh), m_Pieces(LoadMeshPieces), m_Data(LoadMeshDataPieces), m_Textures(LoadTexture)
    {
    }

    std::shared_ptr<const Mesh> Assets::GetMesh(const std::string& path)
    {
        return m_Meshes.Get(GetFullPath(path));
    }

    std::shared_ptr<const Mesh> Assets::GetMesh(const std::string& path, const std::string& piece)
    {
        const std::shared_ptr<const MeshPieces> file = m_Pieces.Get(GetFullPath(path)); // read only once for all its pieces
        const auto found = file->find(piece);
        if (found == file->end()) throw std::runtime_error("There is no \"" + piece + "\" in the model: " + path);

        // Points to the piece, but holds the whole file. So the file counts as used, and stays in the cache, as long as one piece is.
        return std::shared_ptr<const Mesh>(file, found->second.get());
    }

    std::shared_ptr<const MeshDataPieces> Assets::GetMeshData(const std::string& path)
    {
        return m_Data.Get(GetFullPath(path));
    }

    std::shared_ptr<const Texture> Assets::GetTexture(const std::string& path)
    {
        return m_Textures.Get(GetFullPath(path));
    }

    void Assets::RemoveUnused()
    {
        m_Meshes.RemoveUnused();
        m_Pieces.RemoveUnused();
        m_Data.RemoveUnused();
        m_Textures.RemoveUnused();
    }

    // Without parts such as "./", so each file has only one path and is loaded only once.
    std::string Assets::GetFullPath(const std::string& path) const
    {
        return (m_Folder / path).lexically_normal().generic_string();
    }
}
