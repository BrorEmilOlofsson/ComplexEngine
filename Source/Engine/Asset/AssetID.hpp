#pragma once
#include <type_traits>
#include <concepts>
#include "Engine/CLXSTL/id.hpp"

namespace CLX
{

    template<typename T>
    concept AssetTypeConcept = requires 
    {
        std::same_as<T, std::remove_cvref_t<T>>;
    };

    template<AssetTypeConcept AssetType>
    using AssetID = clxstd::id<size_t, AssetType>;

    using GenericAssetID = clxstd::id<size_t, struct GenericAssetIDTag>;

    constexpr GenericAssetID InvalidAssetID = clxstd::invalid_id<GenericAssetID>();

    template<typename T>
    [[nodiscard]] constexpr bool operator==(const GenericAssetID& lhs, const AssetID<T>& rhs) noexcept
    {
        return lhs.value == rhs.value;
    }

    template<typename T>
    [[nodiscard]] constexpr bool operator==(const AssetID<T>& lhs, const GenericAssetID& rhs) noexcept
    {
        return rhs == lhs;
    }

    template<typename T>
    [[nodiscard]] constexpr GenericAssetID ToGenericAssetID(const AssetID<T>& assetID)
    {
        return GenericAssetID{ assetID.value };
    }

    template<typename T>
    [[nodiscard]] constexpr AssetID<T> ToAssetID(const GenericAssetID& genericAssetID)
    {
        return AssetID<T>{ genericAssetID.value };
    }
}