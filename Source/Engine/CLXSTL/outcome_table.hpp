#pragma once
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <concepts>
#include <ranges>

namespace clxstd
{
	template<typename ValueType, std::unsigned_integral WeightType>
	class basic_outcome_table final
	{
	public:

		constexpr basic_outcome_table() = default;

		constexpr void insert(const ValueType& value, WeightType weight)
		{
			mOutcomes.push_back({ value, std::move(weight) });
		}

		constexpr void insert(ValueType&& value, WeightType weight)
		{
			mOutcomes[std::move(value)] = std::move(weight);
		}

        void erase(const ValueType& value)
        {
            mOutcomes.erase(value);
        }

		constexpr void clear() noexcept
		{
			mOutcomes.clear();
		}

		[[nodiscard]] constexpr std::size_t count() const noexcept
		{
			return mOutcomes.size();
		}

		[[nodiscard]] WeightType& operator[](ValueType&& value)
		{
			return mOutcomes[std::move(value)];
		}

		[[nodiscard]] WeightType& operator[](const ValueType& value)
		{
			return mOutcomes[value];
		}

		[[nodiscard]] const WeightType& operator[](const ValueType& value) const
        {
            return mOutcomes.at(value);
        }

		[[nodiscard]] constexpr auto values() const
		{
			return std::views::keys(mOutcomes);
		}

		[[nodiscard]] constexpr auto weights() const
		{
			return std::views::values(mOutcomes);
		}

        [[nodiscard]] constexpr const auto& outcomes() const
        {
            return mOutcomes;
        }

	private:

		std::unordered_map<ValueType, WeightType> mOutcomes;
	};

	template<typename ValueType>
	using outcome_table_uint32 = basic_outcome_table<ValueType, uint32_t>;

	template<typename ValueType>
	using outcome_table_uint = outcome_table_uint32<ValueType>;

	template<typename ValueType>
    using outcome_table_uint64 = basic_outcome_table<ValueType, uint64_t>;

	template<typename ValueType>
    using outcome_table = outcome_table_uint64<ValueType>;
}