#pragma once
#include <ranges>
#include <concepts>
#include <type_traits>

namespace clxstd
{
    template<typename T, typename ValueT>
    concept range_of = std::ranges::range<T> && std::same_as<std::remove_cvref_t<std::ranges::range_value_t<T>>, ValueT>;
}