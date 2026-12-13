#pragma once
#include "Engine/CLXSTL/strong_type.hpp"
#include "Engine/Utility/Clamper.hpp"

namespace CLX
{
    template<typename T>
    using Height = clxstd::strong_type_asserted<T, NonNegativeChecker, struct ST_Height, clxstd::st::equatable, clxstd::st::comparable, clxstd::st::scalar_multiplicable>;

    using Heightf = Height<float>;
    using Heightd = Height<double>;
}
