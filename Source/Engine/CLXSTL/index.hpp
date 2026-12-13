#pragma once
#include <cstddef>

namespace clxstd
{
	struct index { std::size_t value = 0; };

    [[nodiscard]] constexpr bool operator==(const index& lhs, const index& rhs)
    {
        return lhs.value == rhs.value;
    }
}