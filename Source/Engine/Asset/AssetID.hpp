#pragma once
#include "Engine/Utility/IDWrapper.hpp"

namespace CLX
{

    template<typename T>
    concept AssetTypeConcept = requires 
    {
        std::same_as<T, std::remove_cvref_t<T>>;
    };

    template<AssetTypeConcept AssetType>
    using AssetID = IDWrapper<size_t, AssetType>;

    using GenericAssetID = IDWrapper<size_t, struct GenericAssetIDTag>;

    constexpr GenericAssetID InvalidAssetID = InvalidID<GenericAssetID>();

    template<typename T>
    [[nodiscard]] constexpr bool operator==(const GenericAssetID& lhs, const AssetID<T>& rhs) noexcept
    {
        return lhs.id == rhs.id;
    }

    template<typename T>
    [[nodiscard]] constexpr bool operator==(const AssetID<T>& lhs, const GenericAssetID& rhs) noexcept
    {
        return rhs == lhs;
    }

    template<typename T>
    [[nodiscard]] constexpr GenericAssetID ToGenericAssetID(const AssetID<T>& assetID)
    {
        return GenericAssetID{ assetID.id };
    }

    template<typename T>
    [[nodiscard]] constexpr AssetID<T> ToAssetID(const GenericAssetID& genericAssetID)
    {
        return AssetID<T>{ genericAssetID.id };
    }
}