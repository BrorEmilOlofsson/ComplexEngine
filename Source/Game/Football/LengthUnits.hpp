#pragma once
#include "Engine/CLXSTL/strong_type.hpp"

template<typename T>
using Length = clxstd::strong_type<T, struct STLength>;

template<typename T>
using Meter = clxstd::strong_type<T, struct STMeter,
    clxstd::st::addable, clxstd::st::subtractable, clxstd::st::scalar_multiplicable>;

template<typename T>
using Centimeter = clxstd::strong_type<T, struct STCentimeter,
    clxstd::st::addable, clxstd::st::subtractable, clxstd::st::scalar_multiplicable>;
