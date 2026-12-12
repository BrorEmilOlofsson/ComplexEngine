#pragma once
#include <filesystem>
#include <utility>
#include "Engine/Utility/File/FileUtility.hpp"


namespace CLX
{

    [[nodiscard]] inline std::filesystem::path GetRelativeAssetPath(const std::filesystem::path& absolutePath)
    {
        return std::filesystem::relative(absolutePath, SIMPLE_DIR_ASSETS);
    }

    [[nodiscard]] inline std::filesystem::path GetRelativeAssetPath()
    {
        return std::filesystem::path(SIMPLE_DIR_ASSETS);
    }

    [[nodiscard]] inline std::filesystem::path GetAbsoluteAssetPath(const std::filesystem::path& relativePath)
    {
        return std::filesystem::absolute(SIMPLE_DIR_ASSETS / relativePath);
    }

    [[nodiscard]] inline std::filesystem::path GetAbsoluteAssetPath()
    {
        return std::filesystem::absolute(SIMPLE_DIR_ASSETS);
    }

    [[nodiscard]] inline std::filesystem::path ResolveAssetPath(const std::filesystem::path& path)
    {
        if (path.is_absolute())
        {
            return GetRelativeAssetPath(path);
        }
        else if (path.is_relative())
        {
            return path;
        }
        else
        {
            throw std::invalid_argument("Path is neither absolute nor relative");
        }
    }

    class AssetPath
    {
        explicit AssetPath(std::filesystem::path&& path)
            : mPath(std::move(path))
        {}
    public:

        [[nodiscard]] static AssetPath FromPath(const std::filesystem::path& path)
        {
            return AssetPath(ResolveAssetPath(path));
        }

        [[nodiscard]] const std::filesystem::path& GetPath() const
        {
            return mPath;
        }

    private:

        std::filesystem::path mPath;
    };
}