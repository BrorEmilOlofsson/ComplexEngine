#pragma once
#include <cstdint>

namespace clxstd
{

	template<typename... Ts>
	struct type_list
	{
		constexpr static std::size_t Size = sizeof...(Ts);
	};
}