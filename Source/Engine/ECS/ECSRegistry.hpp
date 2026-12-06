#pragma once
#include <cstdint>
#include <unordered_map>
#include <span>
#include <vector>
#include <memory>
#include <type_traits>

#include "ECSSystem.hpp"
#include "ComponentPool.hpp"
#include "EntityID.hpp"
#include "Engine/Reflection/DataTypeID.hpp"
#include "Engine/CLXSTL/enum_utility.hpp"

namespace CLX
{
    struct ECSRegisterComponentHelper
    {
        template<typename T>
        inline static std::size_t ComponentPoolID{ 1 };
    };

    enum class eECSComponentTrait : uint8_t
    {
        None = 0,
        Default = 1 << 0,
        NoManualAdd = 1 << 1
    };

    using clxstd::operator|;
    using clxstd::operator|=;
}

template<>
struct clxstd::is_enum_bitfield<CLX::eECSComponentTrait> : std::true_type {};

namespace CLX
{

    struct ECSComponentType final
    {
        ComponentPoolSBO(*createComponentPoolFunction)() = nullptr;
        void(*copyComponentFunction)(void* destination, const void* source) = nullptr;
        void* (*addComponentFunction)(ECS& ecs, const EntityID entityID, const void* defaultValue) = nullptr;
        void(*removeComponentFunction)(ECS& ecs, const EntityID entityID) = nullptr;
        eECSComponentTrait traits = eECSComponentTrait::None;
    };


    template<typename T>
    concept IsSystem = (StaticUpdateFunctionExists<T> || StaticRenderFunctionExists<T>) && sizeof(T) == 1;

    class ECSRegistry final
    {
    public:

        template<typename T>
        void RegisterComponentType(eECSComponentTrait traits = eECSComponentTrait::None);

        template<IsSystem T>
        void RegisterSystem()
        {
            mSystemRegistrationFunctions.push_back([]() -> System
                {
                    return System(std::type_identity<T>{});
                });
        }

        [[nodiscard]] std::span<const ECSComponentType> GetComponentTypes() const
        {
            return mComponentTypes;
        }

        [[nodiscard]] std::span<System(* const)()> GetSystemRegistrationFunctions() const
        {
            return mSystemRegistrationFunctions;
        }

        [[nodiscard]] std::size_t GetComponentTypeIndex(std::type_index typeIndex) const
        {
            return mComponentTypeToIDMap.at(typeIndex);
        }

        [[nodiscard]] const ECSComponentType& GetComponentType(std::type_index typeIndex) const
        {
            const std::size_t index = mComponentTypeToIDMap.at(typeIndex);
            return mComponentTypes[index - 1];
        }

        void SetBlackboard(std::shared_ptr<Blackboard> blackboard)
        {
            mBlackboard = blackboard;
        }

        [[nodiscard]] const Blackboard& GetBlackboard() const
        {
            return *mBlackboard;
        }

        void InitializeEntity(ECS& ecs, EntityID entityID) const
        {
            for (const std::type_index& typeIndex : mDefaultComponentTypeIndices)
            {
                const ECSComponentType& componentType = GetComponentType(typeIndex);
                componentType.addComponentFunction(ecs, entityID, nullptr);
            }
        }

    private:

        std::unordered_map<std::type_index, std::size_t> mComponentTypeToIDMap;
        std::vector<ECSComponentType> mComponentTypes;
        std::vector<System(*)()> mSystemRegistrationFunctions;
        std::size_t mCurrentID = 1;
        std::shared_ptr<Blackboard> mBlackboard;
        std::vector<std::type_index> mDefaultComponentTypeIndices;
    };
}