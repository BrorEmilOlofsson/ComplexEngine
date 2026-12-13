#pragma once
#include "Engine/Math/Math.hpp"

namespace CLX
{

    template<auto Min, auto Max>
    struct Clamper
    {
        template<typename T>
        constexpr T operator()(const T& value) const
        {
            return Clamp(value, static_cast<T>(Min), static_cast<T>(Max));
        }
    };

    template<int Min, int Max>
    using Clamper_i = Clamper<Min, Max>;

    template<unsigned int Min, unsigned int Max>
    using Clamper_ui = Clamper<Min, Max>;

    template<unsigned long long Min, unsigned long long Max>
    using Clamper_ull = Clamper<Min, Max>;

    template<float Min, float Max>
    using Clamper_f = Clamper<Min, Max>;

    template<double Min, double Max>
    using Clamper_d = Clamper<Min, Max>;

    template<typename T, T N>
    using MaxF = decltype([](const T& value) -> T { return Max(value, N); });

    template<typename T, T N>
    using MinF = decltype([](const T& value) -> T { return Min(value, N); });

    template<typename T>
    using PositiveOrZeroChecker = MaxF<T, 0>;

    template<typename T>
    using NegativeOrZeroChecker = MinF<T, 0>;

    struct NonNegativeChecker
    {
        template<typename T>
        [[nodiscard]] constexpr bool operator()(const T& value) const
        {
            return value >= 0;
        }
    };

}
