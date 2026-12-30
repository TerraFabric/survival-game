#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace vox
{
    // Loads each file only once. Whoever asks for it again gets the same one.
    template <typename T>
    class AssetCache
    {
    public:
        using Loader = std::function<std::shared_ptr<T>(const std::string &path)>; // throws if it can't

        explicit AssetCache(Loader loader) : m_Loader(std::move(loader)) {}

        std::shared_ptr<const T> Get(const std::string &path)
        {
            if (auto found = m_Assets.find(path); found != m_Assets.end())
                return found->second;

            std::shared_ptr<T> asset = m_Loader(path);
            m_Assets.emplace(path, asset);
            return asset;
        }

        // Deletes what nobody but this cache holds.
        void RemoveUnused()
        {
            std::erase_if(m_Assets, [](const auto &entry) { return entry.second.use_count() == 1; });
        }

    private:
        Loader m_Loader;
        std::unordered_map<std::string, std::shared_ptr<T>> m_Assets;
    };
}
