#pragma once
#include <cstdint>
#include <type_traits>
#include <vector>
#include <concepts>
#include <tuple>
#include <utility>
#include <bitset>
#include <array>
#include <ranges>
#include <map>
#include <queue>
#include <span>
#include <optional>

#include "Engine/ECS/ECSRegistryNew.hpp"
#include "Engine/ECS/EntityID.hpp"
#include "Engine/ECS/EntitySerializationIDGenerator.hpp"
#include "Engine/ECS/ComponentPoolNew.hpp"
#include "Engine/CLXSTL/type_list.hpp"
#include "Engine/CLXSTL/dynamic_bitset.hpp"


namespace CLX
{

    struct MultiComponentSentinel final
    {

    };

    template<typename T>
    struct ECSIteratorData
    {
        std::span<T> components;
        std::span<const EntityID> entityIDs;
        std::span<const uint32_t> entityIDToComponentIndex;
    };

    template<typename... Types>
    class MultiComponentIterator final
    {
    public:

        static constexpr std::size_t TypeCount = sizeof...(Types);
        static_assert(TypeCount > 0, "MultiComponentIterator requires at least one type");
        static_assert((std::same_as<Types, std::remove_reference_t<Types>> && ...), "MultiComponentIterator requires non-reference types");

        using ValueType = std::conditional_t<TypeCount == 1, std::add_lvalue_reference_t<std::tuple_element_t<0, std::tuple<Types...>>>, std::tuple<std::add_lvalue_reference_t<Types>...>>;
        using PrimaryType = std::tuple_element_t<0, std::tuple<Types...>>;

        MultiComponentIterator() = default;

        static std::tuple<ECSIteratorData<Types>...> CreateDataTuple(ECSArchetype& archetype, const std::array<size_t, TypeCount>& componentIndices)
        {
            return std::tuple<ECSIteratorData<Types>...>(
                ECSIteratorData<Types>{ 
                    .components = archetype.pools[componentIndices[clxstd::type_list_index<Types, Types...>::value]]->template GetComponents<Types>(),
                    .entityIDs = archetype.pools[componentIndices[clxstd::type_list_index<Types, Types...>::value]]->GetComponentIndexToEntityIDList(), 
                    .entityIDToComponentIndex = archetype.pools[componentIndices[clxstd::type_list_index<Types, Types...>::value]]->GetEntityIDsToComponentIndexList() 
                }...
            );
        }

        constexpr MultiComponentIterator(ECSArchetype& archetype, std::array<size_t, TypeCount> componentIndices)
            : mIterator(GetFirstPool(archetype, componentIndices).template Iterate<PrimaryType>().begin())
            , mBeginIterator(GetFirstPool(archetype, componentIndices).template Iterate<PrimaryType>().begin())
            , mEndIterator(GetFirstPool(archetype, componentIndices).template Iterate<PrimaryType>().end())
            , mData(CreateDataTuple(archetype, componentIndices))
        {}

        MultiComponentIterator& operator++()
        {
            ++mIterator;
            return *this;
        }

        [[nodiscard]] ValueType operator*() const
        {
            const EntityID entityID = GetCurrentEntityID();

            auto getAt = [this, entityID]<std::size_t I>() -> decltype(auto)
            {
                using T = std::tuple_element_t<I, std::tuple<Types...>>;
                const auto& d = std::get<I>(mData);
                return ComponentPoolNew::GetComponentUnsafe<T>(d.entityIDToComponentIndex, d.components, entityID);
            };

            if constexpr (TypeCount == 1)
            {
                return getAt.template operator() < 0 > ();
            }
            else
            {
                return[&]<std::size_t... I>(std::index_sequence<I...>) -> ValueType
                {
                    return ValueType(getAt.template operator() < I > ()...);
                }(std::make_index_sequence<TypeCount>{});
            }
        }

        [[nodiscard]] constexpr bool operator==(const MultiComponentIterator& other) const
        {
            return mIterator == other.mIterator;
        }

        [[nodiscard]] constexpr bool operator==(const MultiComponentSentinel&) const
        {
            return mIterator == mEndIterator;
        }

        [[nodiscard]] constexpr EntityID GetCurrentEntityID() const
        {
            const size_t index = std::distance(mBeginIterator, mIterator);
            return std::get<0>(mData).entityIDs[index];
        }

        [[nodiscard]] static constexpr ComponentPoolNew& GetFirstPool(ECSArchetype& archetype, std::array<size_t, TypeCount> componentIndices)
        {
            return *archetype.pools[componentIndices[0]];
        }

    private:

        std::span<PrimaryType>::iterator mIterator;
        std::span<PrimaryType>::iterator mBeginIterator;
        std::span<PrimaryType>::iterator mEndIterator;
        std::tuple<ECSIteratorData<Types>...> mData = {};
    };

    template<typename... Types>
    class MultiComponentView final
    {
    public:

        constexpr static std::size_t TypeCount = sizeof...(Types);

        MultiComponentView() = delete;
        constexpr MultiComponentView(ECSArchetype* archetype)
            : mArchetype(archetype)
            , mComponentIndices(GetComponentIndices())
        {}

        static constexpr std::array<size_t, TypeCount> GetComponentIndices()
        {
            return { ECSRegisterComponentHelperNew::ComponentPoolID<Types>... };
        }

        [[nodiscard]] constexpr MultiComponentIterator<Types...> begin()
        {
            return MultiComponentIterator<Types...>(*mArchetype, mComponentIndices);
        }

        [[nodiscard]] constexpr MultiComponentSentinel end()
        {
            return MultiComponentSentinel{};
        }

    private:

        ECSArchetype* mArchetype;
        size_t mPrimaryIndex;
        std::array<size_t, TypeCount> mComponentIndices;
    };

    class ECSArchetypeSentinel final {};

    template<typename... Types>
    class ECSArchetypeIterator final
    {
    public:

        static constexpr std::size_t TypeCount = sizeof...(Types);
        using ValueType = std::conditional_t<TypeCount == 1, std::add_lvalue_reference_t<std::tuple_element_t<0, std::tuple<Types...>>>, std::tuple<std::add_lvalue_reference_t<Types>...>>;

        ECSArchetypeIterator() = delete;
        ECSArchetypeIterator(std::vector<MultiComponentView<Types...>>& multiComponentIteratorViews)
            : mMultiComponentIteratorViews(multiComponentIteratorViews)
            , mCurrentIndex(0)
            , mCurrentIterator(mMultiComponentIteratorViews.empty() ? MultiComponentIterator<Types...>() : mMultiComponentIteratorViews[mCurrentIndex].begin())
        {}


        [[nodiscard]] constexpr ValueType operator*()
        {
            return *mCurrentIterator;
        }

        ECSArchetypeIterator& operator++()
        {
            auto& currentView = mMultiComponentIteratorViews[mCurrentIndex];
            ++mCurrentIterator;
            if (mCurrentIterator == currentView.end())
            {
                mCurrentIndex++;
                if (mCurrentIndex < mMultiComponentIteratorViews.size())
                {
                    mCurrentIterator = mMultiComponentIteratorViews[mCurrentIndex].begin();
                }
            }
            return *this;
        }

        [[nodiscard]] constexpr bool operator==(const ECSArchetypeIterator& other) const
        {
            return mCurrentIndex == other.mCurrentIndex;
        }

        [[nodiscard]] constexpr bool operator==(const ECSArchetypeSentinel&) const
        {
            return mCurrentIndex == mMultiComponentIteratorViews.size();
        }

    private:

        std::span<MultiComponentView<Types...>> mMultiComponentIteratorViews;
        size_t mCurrentIndex = 0;
        MultiComponentIterator<Types...> mCurrentIterator;
    };

    template<typename... Types>
    class ECSArchetypeView final
    {
    public:

        ECSArchetypeView() = delete;
        ECSArchetypeView(std::vector<MultiComponentView<Types...>>&& multiComponentIteratorViews)
            : mMultiComponentIteratorViews(std::move(multiComponentIteratorViews))
        {}


        ECSArchetypeIterator<Types...> begin()
        {
            return ECSArchetypeIterator<Types...>(mMultiComponentIteratorViews);
        }

        ECSArchetypeSentinel end()
        {
            return ECSArchetypeSentinel{};
        }

    private:

        std::vector<MultiComponentView<Types...>> mMultiComponentIteratorViews;
    };

    class ECSNew final
    {
    public:

        ECSNew() = delete;
        explicit ECSNew(const ECSRegistryNew& ecsRegistry, EntitySerializationIDGenerator& entityIDGenerator);

        EntityID CreateEntity();
        EntityID CreateEntity(EntitySerializationID serializationID);

        // Adds or replaces a component of type T to the specified entity. If the entity already has a component of type T, it will be replaced with the new component.
        template<typename T>
        T& AddComponent(EntityID entityID, T&& component);

        template<typename T>
        T& AddComponent(EntityID entityID);

        template<typename T>
        void RemoveComponent(EntityID entityID);

        template<typename T>
        T* GetComponent(EntityID entityID);

        template<typename... Types> requires (sizeof...(Types) > 0)
            [[nodiscard]] ECSArchetypeView<Types...> ForEach();

        struct EntityData
        {
            ComponentMaskNew mask = {};
            EntitySerializationID serializationID = clxstd::invalid_id<EntitySerializationID>();
            uint32_t generation = 0;
            bool isActive = true;
        };

        [[nodiscard]] const EntityData& GetEntityData(const EntityID entityID) const
        {
            return mEntityData[entityID.id];
        }

        [[nodiscard]] ECSArchetype* GetArchetype(const clxstd::dynamic_bitset& mask)
        {
            const auto it = mArchetypes.find(mask);
            if (it == mArchetypes.end())
            {
                return nullptr;
            }
            return &it->second;
        }

        [[nodiscard]] const ECSArchetype* GetArchetype(const clxstd::dynamic_bitset& mask) const
        {
            const auto it = mArchetypes.find(mask);
            if (it == mArchetypes.end())
            {
                return nullptr;
            }
            return &it->second;
        }

        [[nodiscard]] const std::map<clxstd::dynamic_bitset, ECSArchetype>& GetArchetypes() const
        {
            return mArchetypes;
        }

    private:

        std::reference_wrapper<const ECSRegistryNew> mRegistry;
        std::reference_wrapper<EntitySerializationIDGenerator> mEntityIDGenerator;
        std::map<clxstd::dynamic_bitset, ECSArchetype> mArchetypes;
        std::queue<uint32_t> mFreeEntityIDs;
        std::vector<EntityData> mEntityData;
    };

    template<typename T>
    T& ECSNew::AddComponent(EntityID entityID, T&& component)
    {
        using ComponentType = std::remove_cvref_t<T>;

        ASSERT(static_cast<size_t>(entityID.id) < mEntityData.size(), "ECSNew::AddComponent: Invalid entity ID");

        EntityData& entityData = mEntityData[entityID.id];
        const std::size_t componentTypeIndex = mRegistry.get().GetComponentTypeIndex<ComponentType>();

        auto ensureArchetypePools = [this](const clxstd::dynamic_bitset& archetypeMask) -> ECSArchetype&
            {
                auto [it, inserted] = mArchetypes.try_emplace(archetypeMask);
                if (inserted)
                {
                    ECSArchetype& newArchetype = it->second;
                    newArchetype = mRegistry.get().CreateArchetype(archetypeMask);
                }

                return it->second;
            };

        const ComponentMaskNew oldMask = entityData.mask;
        ComponentMaskNew newMask = oldMask;
        newMask[componentTypeIndex] = true;

        ECSArchetype& destinationArchetype = ensureArchetypePools(newMask);

        if (oldMask == newMask)
        {
            return destinationArchetype.pools[componentTypeIndex]->Add<ComponentType>(entityID, std::forward<T>(component));
        }

        if (oldMask.any())
        {
            // Move components from the old archetype to the new archetype
            auto oldIt = mArchetypes.find(oldMask);
            ASSERT(oldIt != mArchetypes.end(), "Entity archetype pools are missing");


            ECSArchetype& sourceArchetype = oldIt->second;
            //ASSERT(sourceArchetype.componentTypeIndices.size() == oldMask.Count(), "Source archetype component type indices size does not match old mask count");
            for (size_t componentIndex = 0; componentIndex < sourceArchetype.pools.size(); componentIndex++)
            {
                std::optional<ComponentPoolNew>& sourcePoolOpt = sourceArchetype.pools[componentIndex];
                if (!sourcePoolOpt.has_value())
                {
                    continue;
                }
                ComponentPoolNew& sourcePool = *sourcePoolOpt;
                void* sourcePtr = sourcePool.Get(entityID);
                ASSERT(sourcePtr != nullptr, "Entity component is missing in source archetype");

                ComponentPoolNew& destinationPool = *destinationArchetype.pools[componentIndex];
                destinationPool.AddMoved(entityID, sourcePtr);
                sourcePool.Remove(entityID);
            }
        }

        ComponentType& addedComponent = destinationArchetype.pools[componentTypeIndex]->Add<ComponentType>(entityID, std::forward<T>(component));
        entityData.mask = std::move(newMask);
        return addedComponent;
    }

    template<typename T>
    T& ECSNew::AddComponent(const EntityID entityID)
    {
        return AddComponent(entityID, T{});
    }

    template<typename T>
    void ECSNew::RemoveComponent(const EntityID entityID)
    {

        auto ensureArchetypePools = [this](const clxstd::dynamic_bitset& archetypeMask) -> ECSArchetype&
            {
                auto [it, inserted] = mArchetypes.try_emplace(archetypeMask);
                if (inserted)
                {
                    ECSArchetype& newArchetype = it->second;
                    newArchetype = mRegistry.get().CreateArchetype(archetypeMask);
                }

                return it->second;
            };

        ASSERT(static_cast<size_t>(entityID.id) < mEntityData.size(), "ECSNew::RemoveComponent: Invalid entity ID");

        const size_t componentTypeIndex = mRegistry.get().GetComponentTypeIndex<T>();
        EntityData& entityData = mEntityData[entityID.id];
        if (!entityData.mask[componentTypeIndex])
        {
            return; // Component not present, nothing to remove
        }
        ComponentMaskNew oldMask = entityData.mask;
        ECSArchetype* sourceArchetypePtr = GetArchetype(oldMask);
        ASSERT(sourceArchetypePtr != nullptr, "Entity archetype pools are missing");
        ECSArchetype& sourceArchetype = *sourceArchetypePtr;
        ComponentMaskNew newMask = oldMask;
        newMask[componentTypeIndex] = false;

        sourceArchetype.pools[componentTypeIndex]->RemoveComponent(entityID);

        if (newMask.any())
        {
            auto& newArchetype = ensureArchetypePools(newMask);
            for (size_t componentIndex = 0; componentIndex < sourceArchetype.pools.size(); componentIndex++)
            {
                std::optional<ComponentPoolNew>& sourcePoolOpt = sourceArchetype.pools[componentIndex];
                if (!sourcePoolOpt.has_value() || componentIndex == componentTypeIndex)
                {
                    continue;
                }
                ComponentPoolNew& sourcePool = *sourcePoolOpt;
                void* sourcePtr = sourcePool.Get(entityID);
                ASSERT(sourcePtr != nullptr, "Entity component is missing in source archetype");

                ComponentPoolNew& destinationPool = *newArchetype.pools[componentIndex];
                destinationPool.AddMoved(entityID, sourcePtr);
                sourcePool.Remove(entityID);
            }
        }
        entityData.mask = std::move(newMask);
    }

    template<typename T>
    T* ECSNew::GetComponent(const EntityID entityID)
    {
        using ComponentType = std::remove_cvref_t<T>;
        const std::size_t componentTypeIndex = mRegistry.get().GetComponentTypeIndex(typeid(ComponentType));
        const EntityData& entityData = mEntityData[entityID.id];
        if (!entityData.mask[componentTypeIndex])
        {
            return nullptr;
        }
        ECSArchetype* archetype = GetArchetype(entityData.mask);
        ASSERT(archetype != nullptr, "Entity archetype pools are missing");
        std::optional<ComponentPoolNew>& pool = archetype->pools[componentTypeIndex];
        ASSERT(pool.has_value(), "Component pool is missing for the specified component type");
        return pool->Get<ComponentType>(entityID);
    }

    template<typename... Types> requires (sizeof...(Types) > 0)
        ECSArchetypeView<Types...> ECSNew::ForEach()
    {
        const auto mask = mRegistry.get().CreateComponentMaskFromTypeList<Types...>();
        std::vector<MultiComponentView<Types...>> multiComponentViews;
        for (auto& [existingMask, archetype] : mArchetypes)
        {
            if ((existingMask & mask) == mask)
            {
                bool hasAnyComponent = false;
                for (size_t componentIndex = 0; componentIndex < archetype.pools.size(); componentIndex++)
                {
                    std::optional<ComponentPoolNew>& poolOpt = archetype.pools[componentIndex];
                    if (!poolOpt.has_value())
                    {
                        continue;
                    }
                    ComponentPoolNew& pool = *poolOpt;
                    if (pool.GetCount() > 0)
                    {
                        hasAnyComponent = true;
                        break;
                    }
                }
                if (hasAnyComponent)
                {
                    multiComponentViews.emplace_back(&archetype);
                }
            }
        }
        return ECSArchetypeView<Types...>(std::move(multiComponentViews));
    }

    template<typename T>
    void ECSRegistryNew::RegisterComponentType(const eECSComponentTraitNew traits)
    {
        [[maybe_unused]] const bool hasBeenRegistered = mComponentTypeToIDMap.contains(std::type_index(typeid(T)));
        ASSERT(!hasBeenRegistered, "Component type has already been registered");

        ECSComponentTypeNew componentType;

        componentType.traits = traits;

        componentType.createComponentPool = []() -> ComponentPoolNew
            {
                return ComponentPoolNew::Create<T>();
            };

        componentType.copyAssign = clxstd::create_copy_assign_func<T>();

        //componentType.addComponent = [](ECS& ecs, const EntityID entityID, const void* defaultValuePtr) -> void*
        //    {
        //        if (defaultValuePtr != nullptr)
        //        {
        //            const T& defaultValue = *reinterpret_cast<const T*>(defaultValuePtr);
        //            T& component = ecs.AddComponent<T>(entityID, defaultValue);
        //            return &component;
        //        }
        //        else
        //        {
        //            T& component = ecs.AddComponent<T>(entityID);
        //            return &component;
        //        }
        //    };

        //componentType.removeComponent = [](ECSNew& ecs, const EntityID entityID)
        //    {
        //        ecs.RemoveComponent<T>(entityID);
        //    };

        mComponentTypes.push_back(componentType);

        mComponentTypeToIDMap.emplace(std::type_index(typeid(T)), mCurrentID);

        ECSRegisterComponentHelperNew::ComponentPoolID<T> = mCurrentID;
        mCurrentID++;

        if (clxstd::has_flag(traits, eECSComponentTraitNew::Default))
        {
            mDefaultComponentTypeIndices.push_back(std::type_index(typeid(T)));
        }
    }

}
