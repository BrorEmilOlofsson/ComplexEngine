#pragma once
#include <filesystem>
#include <functional>
#include <fstream>
#include <unordered_map>
#include <optional>
#include <type_traits>
#include "Engine/Asset/AssetLoader.hpp"
#include "Engine/Utility/File/FileUtility.hpp"
#include "Engine/Asset/AssetExtensions.hpp"
#include "Engine/Asset/AssetManagerNew.hpp"
#include "Engine/Asset/AssetTypes/AssetTypes.hpp"

namespace CLX
{

    class AssetManager final
    {
    public:

        AssetManager() = default;

        void SetDefaultLoader(std::function<void(AssetManager&)> defaultLoader)
        {
            mDefaultLoader = std::move(defaultLoader);
        }

        [[nodiscard]] AssetLoader& GetAssetLoader()
        {
            return mAssetLoader;
        }

        [[nodiscard]] const AssetLoader& GetAssetLoader() const
        {
            return mAssetLoader;
        }

        void LoadAssets();

        template<typename T>
        [[nodiscard]] std::optional<std::reference_wrapper<T>> GetAsset(AssetID<T> id)
        {
            return mAssetManagerNew.GetAsset<T>(id);
        }

        template<typename T>
        [[nodiscard]] std::optional<std::reference_wrapper<T>> GetAsset(const AssetPath& path)
        {
            AssetID<T> id = ToAssetID<T>(mAssetManagerNew.GetAssetIDFromPath(path));
            return mAssetManagerNew.GetAsset<T>(id);
        }

        template<typename T>
        [[nodiscard]] AssetID<T> GetAssetID(const AssetPath& path)
        {
            return mAssetManagerNew.GetAssetIDFromPath<T>(path);
        }

        template<typename T>
        [[nodiscard]] std::optional<AssetPath> GetPathFromID(AssetID<T> id)
        {
            return mAssetManagerNew.GetPathFromID(id);
        }

        template<AssetTypeConcept T>
        AssetID<T> StoreAsset(const AssetPath& path, const T& asset) = delete;

        template<AssetTypeConcept T>
        AssetID<T> StoreAsset(const AssetPath& path, T& asset) = delete;

        template<AssetTypeConcept T>
        AssetID<T> StoreAsset(const AssetPath& path, T&& asset)
        {
            return mAssetManagerNew.StoreAsset<T>(path, std::forward<T>(asset));
        }

        template<AssetTypeConcept T>
        AssetID<T> StoreAsset(const AssetPath& path, T&& asset, std::string name)
        {
            return mAssetManagerNew.StoreAsset<T>(path, std::forward<T>(asset), std::move(name));
        }

        template<typename T>
        void RemoveAsset(AssetID<T> id)
        {
            mAssetManagerNew.RemoveAsset<T>(id);
        }

        template<typename T>
        void RemoveAsset(const AssetPath& path)
        {
            mAssetManagerNew.RemoveAsset<T>(path);
        }

        //template<typename T>
        //void RemoveAsset(AssetID<T> id)
        //{
        //    mAssetManagerNew.RemoveAsset(id);
        //}

        //void RemoveAsset(const std::filesystem::path& path)
        //{
        //    mAssetManagerNew.RemoveAsset(path);
        //}

        void RenameAsset(const AssetPath& oldPath, const AssetPath& newPath)
        {
            mAssetManagerNew.RenameAsset(oldPath, newPath);
        }

        template<typename T>
        [[nodiscard]] AssetStorage& GetAssets()
        {
            return mAssetManagerNew.GetAssets<T>();
        }

        template<typename T, typename... Args>
        auto CreateAsset(const AssetPath& path, Args&&... args)
        {
            return mAssetManagerNew.CreateAsset<T>(path, std::forward<Args>(args)...);
        }

        AssetManagerNew& GetAssetManagerNew()
        {
            return mAssetManagerNew;
        }

    private:

        std::function<void(AssetManager&)> mDefaultLoader;

        AssetLoader mAssetLoader;

        AssetManagerNew mAssetManagerNew;
    };
}