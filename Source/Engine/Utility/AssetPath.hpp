#pragma once
#include <string_view>
#include "Engine/Utility/StrongType.hpp"
#include "Engine/Utility/FixedString.hpp"
#include "Engine/Asset/AssetTypes/AssetTypes.hpp"
#include "Engine/Asset/AssetExtensions.hpp"

namespace CLX
{
	template<typename Tag>
	using AssetPathOld = StrongType<FixedString<256>, Tag>;

	using AssetPath_OBJ = AssetPathOld<struct Tag_OBJ>;

	template<typename T>
	struct AssetPathMapper;

    template<>
    struct AssetPathMapper<AssetPath_OBJ>
    {
        static constexpr std::wstring_view extension = L".obj";
    };

	
}