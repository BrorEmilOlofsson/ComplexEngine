#pragma once
#include "Engine/Utility/StrongType.hpp"
#include "Engine/Utility/Clamper.hpp"

namespace CLX
{
	template<std::floating_point T>
	using Percent = StrongCheckedType<T, Clamper<T, T{0}, T{1}>, struct PercentTag>;

	template<std::floating_point T>
	constexpr auto Compare(const Percent<T>& a, const Percent<T>& b) -> bool;

	using Percentf = Percent<float>;
	using Percentd = Percent<double>;
}
