#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/Asset/AssetPath.hpp"

using namespace CLX;

TEST_CASE("AssetPath::ResolveAssetPath")
{
    SECTION("Absolute path")
    {
        const std::filesystem::path filePath = "texts/test_asset.txt";
        const std::filesystem::path resolvedPath = ResolveAssetPath(GetAbsoluteAssetPath(filePath));
        const std::filesystem::path expectedPath = filePath;
        REQUIRE(resolvedPath == expectedPath);
    }
    SECTION("Relative path")
    {
        const std::filesystem::path filePath = "texts/test_asset.txt";
        const std::filesystem::path resolvedPath = ResolveAssetPath(filePath);
        const std::filesystem::path expectedPath = filePath;
        REQUIRE(resolvedPath == expectedPath);
    }
    SECTION("Relative path 2")
    {
        const std::filesystem::path filePath = "Shaders/test_asset.txt";
        const std::filesystem::path resolvedPath = ResolveAssetPath(GetRelativeAssetPath(filePath));
        const std::filesystem::path expectedPath = GetRelativeAssetPath(filePath);
        REQUIRE(resolvedPath == expectedPath);
    }
}