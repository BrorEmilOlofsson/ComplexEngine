#pragma once
#include <type_traits>
#include <concepts>
#include <format>
#include <string>
#include "assert.hpp"
#include "rebind.hpp"

namespace clxstd
{

	template<typename BoundsChecker, typename T>
	constexpr void assert_bounds([[maybe_unused]] const BoundsChecker& checker, [[maybe_unused]] const T& min, [[maybe_unused]] const T& max)
	{
		ASSERT(checker(min, max), "Bounds are invalid");
	}

	template<typename T>
	concept HasValueType = requires
	{
		typename T::value_type;
	};

	template<typename T>
	struct make_extent_scalar
	{
		using type = T;
	};

	template<std::signed_integral T>
	struct make_extent_scalar<T>
	{
		using type = std::make_unsigned_t<T>;
	};

	template<typename T>
	using make_extent_scalar_t = typename make_extent_scalar<T>::type;

	template<typename T>
	struct make_extent
	{
		using type = make_extent_scalar_t<T>;
	};

	template<typename T>
		requires HasValueType<T>
	struct make_extent<T>
	{
		using type = rebind_t<T, make_extent_scalar_t<typename T::value_type>>;
	};

	template<typename T>
	using make_extent_t = typename make_extent<T>::type;

	template<typename T, typename BoundsChecker = std::less_equal<T>>
	class bounds final
	{
		template<typename U>
		struct scalar_resolve;

		template<typename U> requires std::is_arithmetic_v<U>
		struct scalar_resolve<U>
		{
			using type = U;
		};

		template<typename U> requires (!std::is_arithmetic_v<U>)
		struct scalar_resolve<U>
		{
			using type = typename U::value_type;
		};

		template<typename U>
		struct extent_resolve
		{
			using difference_type = decltype(U{} - U{});
			using type = make_extent_t<difference_type>;
		};

		constexpr bounds(const T& min, const T& max);

	public:

		using extent_t = extent_resolve<T>::type;
		using scalar_t = scalar_resolve<T>::type;

		constexpr bounds() = default;

		constexpr void set_center_and_extent(const T& center, const extent_t& extent);
		constexpr void set_center(const T& center);
		constexpr void set_extent(const extent_t& extent);
		constexpr void set_min(const T& min);
		constexpr void set_max(const T& max);
		constexpr void set_min_and_max(const T& min, const T& max);
		constexpr void set_min_and_extent(const T& min, const extent_t& extent);

		[[nodiscard]] constexpr const T& get_min() const noexcept;
		[[nodiscard]] constexpr const T& get_max() const noexcept;
		[[nodiscard]] constexpr T get_center() const noexcept;
		[[nodiscard]] constexpr extent_t get_extent() const noexcept;

		[[nodiscard]] constexpr bool contains(const T& value) const noexcept;
        constexpr void expand_to_contain(const T& value) noexcept;

	public:

		[[nodiscard]] static constexpr bounds from_min_and_extent(const T& min, const extent_t& extent);
		[[nodiscard]] static constexpr bounds from_default_and_extent(const extent_t& extent);
		[[nodiscard]] static constexpr bounds from_center_and_extent(const T& center, const extent_t& extent);
		[[nodiscard]] static constexpr bounds from_min_and_max(const T& min, const T& max);

	private:

		T mMin{};
		T mMax{};
        [[no_unique_address]] BoundsChecker mBoundsChecker{};
	};

	template<typename T, typename BoundsChecker>
	constexpr bounds<T, BoundsChecker>::bounds(const T& min, const T& max)
		: mMin(min)
		, mMax(max)
	{
		assert_bounds(mBoundsChecker, mMin, mMax);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::set_center_and_extent(const T& center, const extent_t& extent)
	{
		auto min = center - extent / static_cast<scalar_t>(2);
		auto max = center + extent / static_cast<scalar_t>(2);

        *this = bounds<T, BoundsChecker>(min, max);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::set_center(const T& center)
	{
		set_center_and_extent(center, get_extent());
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::set_extent(const extent_t& extent)
	{
		set_center_and_extent(get_center(), extent);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::set_min(const T& min)
	{
		mMin = min;
		assert_bounds(mBoundsChecker, mMin, mMax);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::set_max(const T& max)
	{
		mMax = max;
		assert_bounds(mBoundsChecker, mMin, mMax);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::set_min_and_max(const T& min, const T& max)
	{
		mMin = min;
		mMax = max;
		assert_bounds(mBoundsChecker, mMin, mMax);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::set_min_and_extent(const T& min, const extent_t& extent)
	{
		mMin = min;
		mMax = min + extent;
		assert_bounds(mBoundsChecker, mMin, mMax);
	}

	template<typename T, typename BoundsChecker>
	constexpr const T& bounds<T, BoundsChecker>::get_min() const noexcept
	{
		return mMin;
	}

	template<typename T, typename BoundsChecker>
	constexpr const T& bounds<T, BoundsChecker>::get_max() const noexcept
	{
		return mMax;
	}

	template<typename T, typename BoundsChecker>
	constexpr T bounds<T, BoundsChecker>::get_center() const noexcept
	{
		return mMin + get_extent() / static_cast<scalar_t>(2);
	}

	template<typename T, typename BoundsChecker>
	constexpr typename bounds<T, BoundsChecker>::extent_t bounds<T, BoundsChecker>::get_extent() const noexcept
	{
		return static_cast<extent_t>(mMax - mMin);
	}

    template<typename T, typename BoundsChecker>
    constexpr bool bounds<T, BoundsChecker>::contains(const T& value) const noexcept
    {
		return BoundsChecker{}(mMin, value) && BoundsChecker{}(value, mMax);
    }

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::expand_to_contain(const T& value) noexcept
	{
		if (!contains(value))
		{
			if (BoundsChecker{}(value, mMin))
			{
				mMin = value;
			}
			else
			{
				mMax = value;
			}
		}
	}

	template<typename T, typename BoundsChecker>
	[[nodiscard]] constexpr bounds<T, BoundsChecker> bounds<T, BoundsChecker>::from_min_and_extent(const T& min, const extent_t& extent)
	{
		return bounds<T, BoundsChecker>(min, min + extent);
	}

	template<typename T, typename BoundsChecker>
	[[nodiscard]] constexpr bounds<T, BoundsChecker> bounds<T, BoundsChecker>::from_default_and_extent(const extent_t& extent)
	{
		constexpr T d = T{};
		return bounds<T, BoundsChecker>(d, d + extent);
	}

	template<typename T, typename BoundsChecker>
	[[nodiscard]] constexpr bounds<T, BoundsChecker> bounds<T, BoundsChecker>::from_center_and_extent(const T& center, const extent_t& extent)
	{
		const auto halfExtent = extent / static_cast<scalar_t>(2);
		return bounds<T, BoundsChecker>(center - halfExtent, center + halfExtent);
	}

	template<typename T, typename BoundsChecker>
	[[nodiscard]] constexpr bounds<T, BoundsChecker> bounds<T, BoundsChecker>::from_min_and_max(const T& min, const T& max)
	{
		return bounds<T, BoundsChecker>(min, max);
	}

	template<typename T, typename BoundsChecker> requires std::equality_comparable<T>
	[[nodiscard]] constexpr bool operator==(const bounds<T, BoundsChecker>& a, const bounds<T, BoundsChecker>& b)
	{
		return a.get_min() == b.get_min() && a.get_max() == b.get_max();
	}
}

template<typename T, typename BoundsChecker>
struct std::formatter<clxstd::bounds<T, BoundsChecker>> : std::formatter<std::string>
{
	auto format(const clxstd::bounds<T, BoundsChecker>& bounds, auto& ctx) const
	{
		return std::format_to(
			ctx.out(),
			"AABB2(Min: {}, Max: {})",
			bounds.GetMin(), bounds.GetMax()
		);
	}
};
