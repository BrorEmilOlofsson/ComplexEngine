#pragma once
#include "Engine/CLXSTL/strong_type.hpp"
#include "Engine/Math/MathConstants.hpp"

namespace CLX
{
	
	template<typename T>
	using Radians = clxstd::strong_type<T, struct STRadians, clxstd::st::equality_comparable,
		clxstd::st::arithmetic, clxstd::st::negatable, clxstd::st::scalar_multiplicable, clxstd::st::scalar_divisable>;

	using Radiansf = Radians<float>;
	using Radiansd = Radians<double>;

	template<typename T>
	using Degrees = clxstd::strong_type<T, struct STDegrees, clxstd::st::equality_comparable,
		clxstd::st::arithmetic, clxstd::st::negatable, clxstd::st::arithmetic_scalar>;

	using Degreesf = Degrees<float>;
	using Degreesd = Degrees<double>;

	template<typename T>
	[[nodiscard]] constexpr Degrees<T> ToDegrees(const Radians<T>& radians) noexcept
	{
		return Degrees<T>(radians.value() * RAD_TO_DEG<T>);
	}

	template<typename T>
	[[nodiscard]] constexpr Radians<T> ToRadians(const Degrees<T>& degrees) noexcept
	{
		return Radians<T>(degrees.value() * DEG_TO_RAD<T>);
	}

	constexpr Degreesf WholeRotationDeg = Degreesf(360);
	constexpr Radiansf WholeRotationRad = ToRadians(WholeRotationDeg);
}
