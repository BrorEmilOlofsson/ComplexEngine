#pragma once
#include <cstdint>
#include <type_traits>
#include <string_view>
#include "Engine/CLXSTL/enum_utility.hpp"

namespace CLX
{
	enum class eTransformMode : uint8_t
	{
		Local,
		World
	};

	constexpr std::string_view ToString(eTransformMode transformMode) noexcept
	{
		switch (transformMode)
		{
		case eTransformMode::Local:
			return "Local";
			break;
		case eTransformMode::World:
			return "World";
			break;
		default:
			return "None";
			break;
		}
	}
}

namespace clxstd
{
    template<>
	struct enum_count<CLX::eTransformMode> : std::integral_constant<std::underlying_type_t<CLX::eTransformMode>, 2> {};
}