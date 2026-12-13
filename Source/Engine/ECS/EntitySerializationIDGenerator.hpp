#pragma once
#include <unordered_set>
#include <optional>
#include "Engine/CLXSTL/bounds.hpp"
#include "EntitySerializationID.hpp"

namespace CLX
{

    class EntitySerializationIDGenerator
    {
    public:

        EntitySerializationIDGenerator() = default;

        [[nodiscard]] EntitySerializationID Generate()
        {
            EntitySerializationID id;
            if (mUsedBounds.get_min() > 0)
            {
                id = EntitySerializationID{ mUsedBounds.get_min() - 1 };
                mUsedBounds.set_min(id.value);
            }
            else if (mUsedBounds.get_max() < std::numeric_limits<uint64_t>::max())
            {
                id = EntitySerializationID{ mUsedBounds.get_max() + 1 };
                mUsedBounds.set_max(id.value);
            }
            else
            {
                ASSERT(false, "No available IDs to generate");
            }

            mUsedIDs.insert(id);
            return id;
        }

        void MarkIDAsUsed(const EntitySerializationID id)
        {
            mUsedBounds.expand_to_contain(id.value);
            auto [_, inserted] = mUsedIDs.insert(id);
            ASSERT(inserted, "ID has already been marked as used");
        }

        [[nodiscard]] bool IsIDUsed(const EntitySerializationID id) const
        {
            return mUsedIDs.contains(id);
        }

        void SetUsedIDBounds(const clxstd::bounds<uint64_t>& bounds)
        {
            mUsedBounds = bounds;
        }

        [[nodiscard]] std::optional<clxstd::bounds<uint64_t>> GetUsedIDBounds() const
        {
            if (mUsedBounds.get_extent() == 0)
            {
                return std::nullopt;
            }

            return mUsedBounds;
        }

    private:

        std::unordered_set<EntitySerializationID> mUsedIDs;
        clxstd::bounds<uint64_t> mUsedBounds = clxstd::bounds<uint64_t>::from_min_and_max(0, 0);
    };

}
