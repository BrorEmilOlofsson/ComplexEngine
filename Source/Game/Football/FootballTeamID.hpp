#pragma once
#include "Engine/CLXSTL/strong_type.hpp"
#include <functional>

using FootballTeamID = clxstd::strong_type<std::size_t, struct STFootballTeamID, clxstd::st::equatable>;

template<>
struct std::hash<FootballTeamID>
{
    std::size_t operator()(const FootballTeamID& id) const noexcept
    {
        return std::hash<std::size_t>{}(id.value());
    }
};
