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
            if (mUsedBounds.GetMin() > 0)
            {
                id = EntitySerializationID{ mUsedBounds.GetMin() - 1 };
                mUsedBounds.SetMin(id.id);
            }
            else if (mUsedBounds.GetMax() < std::numeric_limits<uint64_t>::max())
            {
                id = EntitySerializationID{ mUsedBounds.GetMax() + 1 };
                mUsedBounds.SetMax(id.id);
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
            mUsedBounds.ExpandToContain(id.id);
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
            if (mUsedBounds.GetExtent() == 0)
            {
                return std::nullopt;
            }

            return mUsedBounds;
        }

    private:

        std::unordered_set<EntitySerializationID> mUsedIDs;
        clxstd::bounds<uint64_t> mUsedBounds = clxstd::bounds<uint64_t>::FromMinAndMax(0, 0);
    };

}
