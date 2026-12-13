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
	constexpr void assert_bounds(const BoundsChecker& checker, [[maybe_unused]] const T& min, [[maybe_unused]] const T& max)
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

		constexpr void SetCenterAndExtent(const T& center, const extent_t& extent);
		constexpr void SetCenter(const T& center);
		constexpr void SetExtent(const extent_t& extent);
		constexpr void SetMin(const T& min);
		constexpr void SetMax(const T& max);
		constexpr void SetMinAndMax(const T& min, const T& max);
		constexpr void SetMinAndExtent(const T& min, const extent_t& extent);

		[[nodiscard]] constexpr const T& GetMin() const noexcept;
		[[nodiscard]] constexpr const T& GetMax() const noexcept;
		[[nodiscard]] constexpr T GetCenter() const noexcept;
		[[nodiscard]] constexpr extent_t GetExtent() const noexcept;

		[[nodiscard]] constexpr bool Contains(const T& value) const noexcept;
        constexpr void ExpandToContain(const T& value) noexcept;

	public:

		[[nodiscard]] static constexpr bounds FromMinAndExtent(const T& min, const extent_t& extent);
		[[nodiscard]] static constexpr bounds FromDefaultAndExtent(const extent_t& extent);
		[[nodiscard]] static constexpr bounds FromCenterAndExtent(const T& center, const extent_t& extent);
		[[nodiscard]] static constexpr bounds FromMinAndMax(const T& min, const T& max);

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
	constexpr void bounds<T, BoundsChecker>::SetCenterAndExtent(const T& center, const extent_t& extent)
	{
		auto min = center - extent / static_cast<scalar_t>(2);
		auto max = center + extent / static_cast<scalar_t>(2);

        *this = bounds<T, BoundsChecker>(min, max);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::SetCenter(const T& center)
	{
		SetCenterAndExtent(center, GetExtent());
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::SetExtent(const extent_t& extent)
	{
		SetCenterAndExtent(GetCenter(), extent);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::SetMin(const T& min)
	{
		mMin = min;
		assert_bounds(mBoundsChecker, mMin, mMax);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::SetMax(const T& max)
	{
		mMax = max;
		assert_bounds(mBoundsChecker, mMin, mMax);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::SetMinAndMax(const T& min, const T& max)
	{
		mMin = min;
		mMax = max;
		assert_bounds(mBoundsChecker, mMin, mMax);
	}

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::SetMinAndExtent(const T& min, const extent_t& extent)
	{
		mMin = min;
		mMax = min + extent;
		assert_bounds(mBoundsChecker, mMin, mMax);
	}

	template<typename T, typename BoundsChecker>
	constexpr const T& bounds<T, BoundsChecker>::GetMin() const noexcept
	{
		return mMin;
	}

	template<typename T, typename BoundsChecker>
	constexpr const T& bounds<T, BoundsChecker>::GetMax() const noexcept
	{
		return mMax;
	}

	template<typename T, typename BoundsChecker>
	constexpr T bounds<T, BoundsChecker>::GetCenter() const noexcept
	{
		return mMin + GetExtent() / static_cast<scalar_t>(2);
	}

	template<typename T, typename BoundsChecker>
	constexpr typename bounds<T, BoundsChecker>::extent_t bounds<T, BoundsChecker>::GetExtent() const noexcept
	{
		return static_cast<extent_t>(mMax - mMin);
	}

    template<typename T, typename BoundsChecker>
    constexpr bool bounds<T, BoundsChecker>::Contains(const T& value) const noexcept
    {
		return BoundsChecker{}(mMin, value) && BoundsChecker{}(value, mMax);
    }

	template<typename T, typename BoundsChecker>
	constexpr void bounds<T, BoundsChecker>::ExpandToContain(const T& value) noexcept
	{
		if (!Contains(value))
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
	[[nodiscard]] constexpr bounds<T, BoundsChecker> bounds<T, BoundsChecker>::FromMinAndExtent(const T& min, const extent_t& extent)
	{
		return bounds<T, BoundsChecker>(min, min + extent);
	}

	template<typename T, typename BoundsChecker>
	[[nodiscard]] constexpr bounds<T, BoundsChecker> bounds<T, BoundsChecker>::FromDefaultAndExtent(const extent_t& extent)
	{
		constexpr T d = T{};
		return bounds<T, BoundsChecker>(d, d + extent);
	}

	template<typename T, typename BoundsChecker>
	[[nodiscard]] constexpr bounds<T, BoundsChecker> bounds<T, BoundsChecker>::FromCenterAndExtent(const T& center, const extent_t& extent)
	{
		const auto halfExtent = extent / static_cast<scalar_t>(2);
		return bounds<T, BoundsChecker>(center - halfExtent, center + halfExtent);
	}

	template<typename T, typename BoundsChecker>
	[[nodiscard]] constexpr bounds<T, BoundsChecker> bounds<T, BoundsChecker>::FromMinAndMax(const T& min, const T& max)
	{
		return bounds<T, BoundsChecker>(min, max);
	}

	template<typename T, typename BoundsChecker> requires std::equality_comparable<T>
	[[nodiscard]] constexpr bool operator==(const bounds<T, BoundsChecker>& a, const bounds<T, BoundsChecker>& b)
	{
		return a.GetMin() == b.GetMin() && a.GetMax() == b.GetMax();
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
