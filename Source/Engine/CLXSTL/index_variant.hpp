#pragma once
#include <variant>
#include "index.hpp"

namespace clxstd
{
    struct last_index {};
    struct first_index {};
    using index_variant = std::variant<index, first_index, last_index>;
}