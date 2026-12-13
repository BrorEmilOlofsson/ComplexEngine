#pragma once
#include "Engine/Math/MathConstants.hpp"
#include "Engine/Math/Math.hpp"
#include "Engine/Utility/Clamper.hpp"
#include "Engine/Utility/ValueType.hpp"
#include <type_traits>
#include "Engine/CLXSTL/strong_type.hpp"

namespace CLX
{

	template<typename T>
	using Radius = clxstd::strong_type_asserted<T, NonNegativeChecker, struct ST_Radius,
		clxstd::st::equality_comparable, clxstd::st::arithmetic, clxstd::st::scalar_multiplicable>;

	using Radiusf = Radius<float>;
	using Radiusd = Radius<double>;

	template<typename T>
    struct ValueType<Radius<T>> : std::type_identity<T> {};

	template<typename T>
	using Diameter = clxstd::strong_type_asserted<T, NonNegativeChecker, struct ST_Diameter,
		clxstd::st::equality_comparable, clxstd::st::arithmetic, clxstd::st::scalar_multiplicable>;

	using Diameterf = Diameter<float>;
	using Diameterd = Diameter<double>;

	template<typename T>
	using Circumference = clxstd::strong_type_asserted<T, NonNegativeChecker, struct ST_Circumference,
		clxstd::st::equality_comparable, clxstd::st::arithmetic, clxstd::st::scalar_multiplicable>;

	using Circumferencef = Circumference<float>;
	using Circumferenced = Circumference<double>;

	template<typename T>
	constexpr Radius<T> ToRadius(const Circumference<T>& circumference)
	{
		return Radius<T>(circumference.value() / (2 * PI<T>));
	}

	template<typename T>
	constexpr Radius<T> ToRadius(const Diameter<T>& diameter)
	{
		return Radius<T>(diameter.value() * 0.5f);
	}

	template<typename T>
	constexpr Diameter<T> ToDiameter(const Radius<T>& radius)
	{
		return Diameter<T>(radius.value() * 2);
	}

	template<typename T>
	constexpr Circumference<T> ToCircumference(const Radius<T>& radius)
	{
		return Circumference<T>(radius.value() * 2 * PI<T>);
	}

}
