#pragma once
#include "Engine/CLXSTL/strong_type.hpp"

using FootballPlayerID = clxstd::strong_type<std::size_t, struct STFootballPlayerID, clxstd::st::equality_comparable>;
