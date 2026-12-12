#pragma once
#include <string_view>
#include "Engine/CLXSTL/fixed_string.hpp"

namespace CLX
{
	
	struct NameComponent final
	{
		clxstd::fixed_string_64 name = clxstd::fixed_string_64::from_string_view(std::string_view("Entity"));
	};

	void RegisterNameComponent();
}