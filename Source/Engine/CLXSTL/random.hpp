#pragma once
#include <cstdint>
#include <concepts>
#include <random>
#include <iterator>
#include <functional>
#include <algorithm>
#include <ranges>
#include <numeric>
#include <stdexcept>
#include <limits>
#include <vector>
#include <type_traits>
#include "Engine/CLXSTL/bounds.hpp"
#include "Engine/CLXSTL/assert.hpp"
#include "Engine/CLXSTL/outcome_table.hpp"

namespace clxstd
{

    [[nodiscard]] inline auto create_default_random_engine()
    {
        return std::mt19937{ std::random_device{}() };
    }

    // Inclusive of min and max
    template<typename T, typename Rand> requires std::integral<T>
    [[nodiscard]] constexpr T get_random_number(const clxstd::bounds<T>& bounds, Rand&& engine)
    {
        std::uniform_int_distribution<T> dist(bounds.get_min(), bounds.get_max());
        return dist(engine);
    }

    // Inclusive of min and max
    template<typename T, typename Rand> requires std::floating_point<T>
    [[nodiscard]] constexpr T get_random_number(const clxstd::bounds<T>& bounds, Rand&& engine)
    {
        std::uniform_real_distribution<T> dist(bounds.get_min(), bounds.get_max());
        return dist(engine);
    }

    // Inclusive of min and max
    template<typename T, typename Rand> requires std::integral<T> || std::floating_point<T>
    [[nodiscard]] constexpr T get_random_number(const T & min, const T & max, Rand && engine)
    {
        return get_random_number(clxstd::bounds<T>::from_min_and_max(min, max), engine);
    }

    template<typename Rand>
    [[nodiscard]] constexpr bool get_random_bool(Rand&& engine)
    {
        return get_random_number(clxstd::bounds<uint32_t>::from_min_and_max(0, 1), engine) == 1;
    }

    [[nodiscard]] constexpr auto get_random_index(std::ranges::sized_range auto&& range, auto&& random_engine)
    {
        const auto size = std::ranges::size(range);
        ASSERT(size > 0, "Cannot get a random index from an empty range.");
        using SizeT = std::remove_cvref_t<decltype(size)>;
        return get_random_number(static_cast<SizeT>(0), static_cast<SizeT>(size) - 1, random_engine);
    }

    [[nodiscard]] constexpr decltype(auto) get_random_value(std::ranges::contiguous_range auto&& range, auto&& random_engine)
    {
        return range[get_random_index(range, random_engine)];
    }

    template<typename RangeT> requires (std::ranges::forward_range<RangeT> && !std::ranges::contiguous_range<RangeT>) && std::ranges::sized_range<RangeT>
    [[nodiscard]] constexpr decltype(auto) get_random_value(RangeT&& range, auto&& random_engine)
    {
        auto index = get_random_index(range, random_engine);
        return std::get<1>(*std::ranges::find_if(std::views::enumerate(range), [index](const auto& pair)
            {
                const auto& [i, _] = pair;
                return static_cast<decltype(index)>(i) == index;
            }));
    }

    template<std::ranges::input_range Range>
    [[nodiscard]] constexpr decltype(auto) get_random_value(Range&& range, auto&& filter, auto&& random_engine) requires std::predicate<decltype(filter), std::ranges::range_reference_t<Range>>
    {
        using ValueT = std::ranges::range_value_t<Range>;
        using ReferenceT = std::ranges::range_reference_t<Range>;
        using PointerT = std::add_pointer_t<std::remove_reference_t<ReferenceT>>;

        PointerT selectedValue = nullptr;
        size_t count = 0;

        for (auto&& value : range)
        {
            const auto& cValue = value;
            if (std::invoke(filter, cValue))
            {
                ++count;

                if (get_random_number(size_t{ 1 }, count, random_engine) == 1)
                {
                    selectedValue = &value;
                }
            }
        }

        ASSERT(selectedValue != nullptr, "No matching values found.");

        return *selectedValue;
    }

    template<std::ranges::forward_range Range>
    [[nodiscard]] constexpr decltype(auto) get_random_value2(Range&& range, auto&& filter, auto&& random_engine)
    {
        using ValueT = std::ranges::range_value_t<Range>;

        size_t maxWeight = 0;

        for (const auto& value : range)
        {
            if (std::invoke(filter, value))
            {
                ++maxWeight;
            }
        }

        ASSERT(maxWeight > 0, "No matching values found.");

        const size_t randomWeight = get_random_number(size_t{ 1 }, maxWeight, random_engine);

        size_t currentWeight = 0;
        for (auto&& value : range)
        {
            if (std::invoke(filter, value))
            {
                ++currentWeight;
                if (currentWeight == randomWeight)
                {
                    return value;
                }
            }
        }

        ASSERT(false, "No matching values found.");
        throw std::runtime_error("No matching values found.");
    }

    [[nodiscard]] constexpr decltype(auto) get_random_value3(std::ranges::input_range auto&& range, auto&& filter, auto&& random_engine)
    {
        using ValueT = std::ranges::range_value_t<decltype(range)>;

        std::vector<ValueT*> matchingValues;
        matchingValues.reserve(std::ranges::size(range));
        for (auto& value : range)
        {
            const auto& cValue = value;
            if (std::invoke(filter, cValue))
            {
                matchingValues.push_back(&value);
            }
        }

        ASSERT(matchingValues.empty() == false, "No matching values found.");
        return *get_random_value(matchingValues, random_engine);
    }

    template<std::ranges::input_range WeightRangeT>
    [[nodiscard]] constexpr auto get_random_weight_index(const WeightRangeT& weights, auto&& random_engine)
    {
        using WeightType = std::remove_cvref_t<std::ranges::range_value_t<WeightRangeT>>;
        const WeightType totalWeight = std::accumulate(weights.begin(), weights.end(), WeightType{ 0 });
        ASSERT(totalWeight > 0, "Total weight must be greater than zero.");
        return get_random_number(static_cast<WeightType>(0), totalWeight - 1, random_engine);
    }

    template<std::ranges::input_range RangeT>
    [[nodiscard]] constexpr decltype(auto) get_value_at_weight_index(RangeT&& value_weight_range, const auto weight_index)
    {
        using WeightType = std::remove_cvref_t<std::tuple_element_t<1, std::ranges::range_value_t<RangeT>>>;
        WeightType cumulative_weight{ 0 };
        for (const auto& [value, weight] : value_weight_range)
        {
            cumulative_weight += weight;
            if (weight_index < cumulative_weight)
            {
                return (value);
            }
        }
        ASSERT(false, "Weight index exceeds total weight.");
        throw std::out_of_range("Weight index exceeds total weight.");
    }

    template<typename RangeT, typename WeightRangeT>
    [[nodiscard]] constexpr decltype(auto) get_random_value(RangeT&& range, const WeightRangeT& weights, auto&& random_engine) requires (std::ranges::sized_range<RangeT>&& std::ranges::sized_range<WeightRangeT>&& std::ranges::input_range<WeightRangeT>)
    {
        [[maybe_unused]] const auto size = std::ranges::size(range);
        ASSERT(size > 0, "Cannot get a random value from an empty range.");
        ASSERT(size == std::ranges::size(weights), "Range and weights must be of the same size.");
        using WeightType = std::remove_cvref_t<std::ranges::range_value_t<WeightRangeT>>;
        const WeightType weightIndex = get_random_weight_index(weights, random_engine);
        return get_value_at_weight_index(std::views::zip(range, weights), weightIndex);
    }

    [[nodiscard]] constexpr auto get_random_value_and_remove(std::ranges::range auto& values, auto&& random_engine)
    {
        const auto index = get_random_index(values, random_engine);
        if constexpr (std::ranges::contiguous_range<decltype(values)>)
        {
            auto value = std::move(values[index]);
            values.erase(std::ranges::begin(values) + index);
            return value;
        }
        else
        {
            auto it = std::ranges::begin(values);
            std::advance(it, index);
            auto value = std::move(*it);
            values.erase(it);
            return value;
        }
    }

    [[nodiscard]] constexpr auto get_random_list(std::ranges::range auto&& values, const size_t count, auto&& random_engine)
    {
        ASSERT(count <= values.size(), "Count cannot be greater than the size of the input vector.");
        using ValueType = std::remove_cvref_t<std::ranges::range_value_t<decltype(values)>>;
        std::vector<ValueType> result;
        result.reserve(count);
        for (size_t i = 0; i < count; ++i)
        {
            result.push_back(get_random_value(values, random_engine));
        }
        return result;
    }

    [[nodiscard]] constexpr auto get_random_unique_list(std::ranges::range auto&& values, const size_t count, auto&& random_engine)
    {
        ASSERT(count <= values.size(), "Count cannot be greater than the size of the input vector.");
        using ValueType = std::remove_cvref_t<std::ranges::range_value_t<decltype(values)>>;
        std::vector<ValueType> result;
        result.reserve(count);
        if constexpr (std::ranges::contiguous_range<decltype(values)>)
        {
            for (size_t i = 0; i < count; ++i)
            {
                const auto index = get_random_number(i, values.size() - 1, random_engine);
                if (index != i)
                {
                    std::swap(values[index], values[i]);
                }
                result.push_back(std::move(values[i]));
            }
            return result;
        }
        else
        {
            for (size_t i = 0; i < count; ++i)
            {
                auto value = get_random_value_and_remove(values, random_engine);
                result.push_back(std::move(value));
            }
            return result;
        }
    }

    [[nodiscard]] constexpr auto get_random_unique_list(const std::ranges::range auto& values, const size_t count, auto&& random_engine)
    {
        auto copy = values;
        return get_random_unique_list(std::move(copy), count, random_engine);
    }

    template<typename ValueType, typename WeightType, typename Rand>
    [[nodiscard]] constexpr const ValueType& get_random_value(const basic_outcome_table<ValueType, WeightType>& table, Rand&& random_engine)
    {
        const auto weightIndex = get_random_weight_index(table.weights(), random_engine);
        return get_value_at_weight_index(table.outcomes(), weightIndex);
    }

    template<std::same_as<uint32_t> T>
    constexpr uint32_t xor_shift(T& state)
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    template<std::same_as<uint64_t> T>
    constexpr uint64_t xor_shift(T& state)
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    }

    template<std::unsigned_integral T>
    class xor_shift_engine
    {
    public:

        xor_shift_engine() : m_state(get_random_number(T{ 1 }, std::numeric_limits<T>::max(), create_default_random_engine())) {}
        constexpr xor_shift_engine(T seed) : m_state(seed)
        {
            ASSERT(seed != 0, "Seed must be non-zero for xor_shift_engine.");
        }

        constexpr T operator()()
        {
            return xor_shift(m_state);
        }

        static constexpr T min() noexcept
        {
            return std::numeric_limits<T>::min();
        }

        static constexpr T max() noexcept
        {
            return std::numeric_limits<T>::max();
        }

    private:

        T m_state;
    };

    using xor_shift_32 = xor_shift_engine<uint32_t>;
    using xor_shift_64 = xor_shift_engine<uint64_t>;
}