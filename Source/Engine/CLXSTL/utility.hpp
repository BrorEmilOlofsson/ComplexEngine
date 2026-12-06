#pragma once
#include <concepts>

namespace clxstd
{

    struct is_even_t
    {
        template<std::integral T>
        [[nodiscard]] constexpr bool operator()(const T& v) const noexcept
        {
            return v % 2 == 0;
        }
    };

    struct is_odd_t
    {
        template<std::integral T>
        [[nodiscard]] constexpr bool operator()(const T& v) const noexcept
        {
            return v % 2 != 0;
        }
    };

    constexpr auto is_even = is_even_t{};
    constexpr auto is_odd = is_odd_t{};
}