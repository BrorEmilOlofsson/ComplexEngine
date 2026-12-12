#include <External/Catch2/catch_amalgamated.hpp>
#include  "Engine/Asset/AssetManagerNew.hpp"

using namespace CLX;

class TestAsset
{

};

using TestAssetID = AssetID<TestAsset>;

TEST_CASE("AssetStorage can store and retrieve assets of different types", "[AssetStorage]")
{
    AssetManagerNew manager;

    auto asset = manager.GetAsset(TestAssetID(0));
    REQUIRE(!asset.has_value());
}

TEST_CASE("AssetManagerNew::StoreAsset")
{
    AssetManagerNew manager;
    auto assetId = manager.StoreAsset<TestAsset>(AssetPath::FromPath("TestAsset"), TestAsset{});
    REQUIRE(assetId == TestAssetID(0));
    auto asset = manager.GetAsset(TestAssetID(assetId));
    REQUIRE(asset.has_value());
}