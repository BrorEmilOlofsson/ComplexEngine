#pragma once
#include <concepts>
#include "Engine/CLXSTL/strong_type.hpp"
#include "Engine/Utility/Clamper.hpp"

namespace CLX
{
	template<std::floating_point T>
	using Percent = clxstd::strong_checked_type<T, Clamper<T{0}, T{1}>, struct PercentTag, clxstd::st::equatable, clxstd::st::comparable>;

	using Percentf = Percent<float>;
	using Percentd = Percent<double>;
}
