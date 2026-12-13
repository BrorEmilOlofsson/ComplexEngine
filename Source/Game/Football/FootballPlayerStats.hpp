#pragma once
#include "Engine/CLXSTL/strong_type.hpp"
#include "Height.hpp"
#include "Engine/Utility/Clamper.hpp"

using FootballPlayerStat = clxstd::strong_checked_type<float, CLX::Clamper_f<0.f, 100.f>, struct STFootballPlayerStat,
    clxstd::st::addable, clxstd::st::subtractable>;

class FootballPlayerStats final
{
public:

	FootballPlayerStats() = default;

	FootballPlayerStat mStamina;
	FootballPlayerStat mShotPower;

	Height mHeight;
};
