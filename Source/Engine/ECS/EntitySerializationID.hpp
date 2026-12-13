#pragma once
#include <cstdint>
#include <format>
#include "Engine/CLXSTL/id.hpp"

namespace CLX
{

    using EntitySerializationID = clxstd::id<uint64_t, struct EntitySerializationIDTag>;

}

namespace std
{
    template<>
    struct formatter<CLX::EntitySerializationID> : std::formatter<CLX::EntitySerializationID::value_type>
    {
        auto format(const CLX::EntitySerializationID& id, auto& ctx) const
        {
            return std::formatter<CLX::EntitySerializationID::value_type>::format(id.id, ctx);
        }
    };
}