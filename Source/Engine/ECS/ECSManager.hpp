#pragma once
#include <map>
#include <cstdint>
#include <limits>

#include "Engine/ECS/ECS.hpp"
#include "Engine/CLXSTL/id.hpp"

namespace CLX
{

    using ECSID = clxstd::id<uint32_t, struct ECSIDTag>;

    constexpr ECSID InvalidECSID = clxstd::invalid_id<ECSID>();

    class ECSManager
    {
        friend class ECSOwningHandle;
    public:

        ECSManager() = default;

        [[nodiscard]] ECS* GetECS(const ECSID ecsID)
        {
            auto it = mECSMap.find(ecsID);
            if (it != mECSMap.end())
            {
                return &it->second;
            }
            else
            {
                return nullptr;
            }
        }

        [[nodiscard]] const ECS* GetECS(const ECSID ecsID) const
        {
            auto it = mECSMap.find(ecsID);
            if (it != mECSMap.end())
            {
                return &it->second;
            }
            else
            {
                return nullptr;
            }
        }

        [[nodiscard]] ECSID CreateECS(const ECSRegistry& registry, EntitySerializationIDGenerator& entityIDGenerator)
        {
            const ECSID ecsID = ECSID{ mECSIDCounter.value++ };
            ASSERT(!mECSMap.contains(ecsID), "ECSID already exists in the map");
            mECSMap.emplace(ecsID, ECS(registry, entityIDGenerator));
            return ecsID;
        }

        [[nodiscard]] ECSID CopyECS(const ECSID& other)
        {
            const ECSID ecsID = ECSID{ mECSIDCounter.value++ };
            ECS* otherECS = GetECS(other);
            ASSERT(otherECS != nullptr, "Other ECS does not exist");
            ASSERT(!mECSMap.contains(ecsID), "ECSID already exists in the map");
            mECSMap.emplace(ecsID, ECS(*otherECS));
            return ecsID;
        }

        [[nodiscard]] std::size_t GetECSCount() const
        {
            return mECSMap.size();
        }

    private:

        std::map<ECSID, ECS> mECSMap;
        ECSID mECSIDCounter = ECSID{ 0 };
    };

    /*
    * Handle with value semantics that manages the lifetime of an ECS.
    When the handle is destroyed, the associated ECS is also destroyed.
    Copying the handle creates a new ECS with the same data.
    */
    class ECSOwningHandle final
    {
    public:

        constexpr ECSOwningHandle(ECSManager& ecsManager, const ECSID ecsID)
            : mECSManager(&ecsManager)
            , mECSID(ecsID)
        {}

        ECSOwningHandle(const ECSOwningHandle& other)
            : mECSManager(other.mECSManager)
        {
            mECSID = mECSManager->CopyECS(other.mECSID);
        }

        ECSOwningHandle(ECSOwningHandle&& other) noexcept
            : mECSManager(std::exchange(other.mECSManager, nullptr))
            , mECSID(std::exchange(other.mECSID, std::numeric_limits<ECSID>::max()))
        {}

        ECSOwningHandle& operator=(const ECSOwningHandle& other)
        {
            if (this != &other)
            {
                mECSManager = other.mECSManager;
                mECSID = other.mECSManager->CopyECS(other.mECSID);
            }
            return *this;
        }

        ECSOwningHandle& operator=(ECSOwningHandle&& other) noexcept
        {
            if (this != &other)
            {
                mECSManager->mECSMap.erase(mECSID);
                mECSManager = std::exchange(other.mECSManager, nullptr);
                mECSID = std::exchange(other.mECSID, std::numeric_limits<ECSID>::max());
            }
            return *this;
        }

        ~ECSOwningHandle()
        {
            if (mECSID != InvalidECSID)
            {
                mECSManager->mECSMap.erase(mECSID);
            }
            mECSID = InvalidECSID;
            mECSManager = nullptr;
        }

        [[nodiscard]] ECS& Get()
        {
            ECS* ecs = mECSManager->GetECS(mECSID);
            ASSERT(ecs != nullptr, "ECS does not exist");
            return *ecs;
        }

        [[nodiscard]] const ECS& Get() const
        {
            const ECS* ecs = mECSManager->GetECS(mECSID);
            ASSERT(ecs != nullptr, "ECS does not exist");
            return *ecs;
        }

        [[nodiscard]] ECSID GetID() const
        {
            return mECSID;
        }

        [[nodiscard]] ECSManager& GetManager()
        {
            return *mECSManager;
        }

        [[nodiscard]] const ECSManager& GetManager() const
        {
            return *mECSManager;
        }

        [[nodiscard]] constexpr bool operator==(const ECSOwningHandle& other) const
        {
            return mECSManager == other.mECSManager && mECSID == other.mECSID;
        }

    private:

        ECSManager* mECSManager = nullptr;
        ECSID mECSID = std::numeric_limits<ECSID>::max();
    };


    inline ECSOwningHandle CreateECS(ECSManager& ecsManager, const ECSRegistry& registry, EntitySerializationIDGenerator& entityIDGenerator)
    {
        return ECSOwningHandle(ecsManager, ecsManager.CreateECS(registry, entityIDGenerator));
    }
}