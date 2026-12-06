#pragma once
#include <cstdint>
#include <vector>
#include <memory>
#include <array>
#include <cstddef>
#include <typeindex>
#include <span>
#include <typeinfo>
#include <type_traits>
#include "EntityID.hpp"
#include "Engine/Utility/ByteOffset.hpp"
#include "Engine/Utility/Assert.hpp"
#include "Engine/CLXSTL/sparse_map.hpp"

namespace CLX
{

    class ComponentPoolNew final
    {
    public:

        static constexpr uint32_t InvalidComponentIndex = std::numeric_limits<uint32_t>::max();

        template<typename T>
        using ComponentRangeT = std::vector<T>;

        template<typename T>
        constexpr explicit ComponentPoolNew(std::type_identity<T>)
            : mType(std::type_index(typeid(T)))
        {
            using M = Model<T>;
            static_assert(sizeof(M) == BufferSize);
            static_assert(alignof(M) <= BufferAlignment);
            static_assert(std::is_nothrow_move_constructible_v<M>, "Model<T> must be nothrow move constructible");
            static_assert(std::is_nothrow_move_assignable_v<M>, "Model<T> must be nothrow move assignable");
            std::construct_at(reinterpret_cast<M*>(GetConcept()));
        }

        template<typename T>
        [[nodiscard]] static ComponentPoolNew Create()
        {
            return ComponentPoolNew(std::type_identity<T>{});
        }

        ~ComponentPoolNew()
        {
            GetConcept()->~Concept();
        }

        ComponentPoolNew(const ComponentPoolNew& other)
            : mType(other.mType)
        {
            other.GetConcept()->Clone(GetConcept());
        }

        ComponentPoolNew& operator=(const ComponentPoolNew& other)
        {
            ComponentPoolNew temp(other);
            mBuffer.swap(temp.mBuffer);
            mType = other.mType;
            return *this;
        }

        ComponentPoolNew(ComponentPoolNew&& other) noexcept
            : mType(std::exchange(other.mType, typeid(void)))
        {
            other.GetConcept()->Move(GetConcept());
        }

        ComponentPoolNew& operator=(ComponentPoolNew&& other) noexcept
        {
            mType = std::exchange(other.mType, typeid(void));
            GetConcept()->~Concept(); // destroy current
            ComponentPoolNew temp(std::move(other));
            temp.GetConcept()->Move(GetConcept());

            return *this;
        }

        template<typename T>
        T& Add(const EntityID entityID)
        {
            ASSERT(mType == std::type_index(typeid(T)), "ComponentPoolNew::GetComponent: Type mismatch");
            void* componentPtr = GetConcept()->Add(entityID);
            return *reinterpret_cast<T*>(componentPtr);
        }

        template<typename T>
        T& Add(const EntityID entityID, const T& defaultValuePtr)
        {
            ASSERT(mType == std::type_index(typeid(T)), "ComponentPoolNew::GetComponent: Type mismatch");
            void* componentPtr = GetConcept()->Add(entityID, &defaultValuePtr);
            return *reinterpret_cast<T*>(componentPtr);
        }

        template<typename T>
        T& Add(const EntityID entityID, T&& defaultValuePtr)
        {
            ASSERT(mType == std::type_index(typeid(T)), "ComponentPoolNew::GetComponent: Type mismatch");
            void* componentPtr = GetConcept()->AddMoved(entityID, &defaultValuePtr);
            return *reinterpret_cast<T*>(componentPtr);
        }

        template<typename T, typename... Args> requires std::is_default_constructible_v<T>
        T& Add(const EntityID entityID, Args&&... args)
        {
            ASSERT(mType == std::type_index(typeid(T)), "ComponentPoolNew::GetComponent: Type mismatch");
            return Add(entityID, T{ std::forward<Args>(args)... });
        }

        void* AddMoved(const EntityID entityID, void* defaultValuePtr)
        {
            return GetConcept()->AddMoved(entityID, defaultValuePtr);
        }

        template<typename T>
        [[nodiscard]] T* Get(const EntityID entityID)
        {
            ASSERT(mType == std::type_index(typeid(T)), "ComponentPoolNew::Get: Type mismatch");
            void* componentPtr = GetConcept()->Get(entityID);
            return reinterpret_cast<T*>(componentPtr);
        }

        template<typename T>
        [[nodiscard]] const T* Get(const EntityID entityID) const
        {
            ASSERT(mType == std::type_index(typeid(T)), "ComponentPoolNew::Get: Type mismatch");
            const void* componentPtr = GetConcept()->Get(entityID);
            return reinterpret_cast<const T*>(componentPtr);
        }

        [[nodiscard]] void* Get(const EntityID entityID)
        {
            return GetConcept()->Get(entityID);
        }

        [[nodiscard]] const void* Get(const EntityID entityID) const
        {
            return GetConcept()->Get(entityID);
        }

        [[nodiscard]] bool Has(const EntityID entityID) const
        {
            return Get(entityID) != nullptr;
        }

        void Remove(const EntityID entityID)
        {
            GetConcept()->Remove(entityID);
        }

        [[nodiscard]] std::size_t GetCount() const
        {
            return GetConcept()->GetCount();
        }

        void Reserve(size_t size)
        {
            GetConcept()->Reserve(size);
        }

        template<typename T>
        [[nodiscard]] std::span<T> GetComponents()
        {
            ASSERT(mType == std::type_index(typeid(T)), "ComponentPoolNew::GetComponents: Type mismatch");
            static_assert(std::same_as<ComponentRangeT<T>, std::vector<T>>, "ComponentRangeT<T> must be std::vector<T>");
            return std::span<T>(reinterpret_cast<T*>(GetConcept()->Data()), GetConcept()->GetCount());
        }

        template<typename T>
        [[nodiscard]] const std::vector<T>& GetComponents() const
        {
            ASSERT(mType == std::type_index(typeid(T)), "ComponentPoolNew::GetComponents: Type mismatch");
            static_assert(std::same_as<ComponentRangeT<T>, std::vector<T>>, "ComponentRangeT<T> must be std::vector<T>");
            return *reinterpret_cast<const std::vector<T>*>(GetConcept()->GetComponentRangePtr());
        }

        [[nodiscard]] std::span<const uint32_t> GetEntityIDsToComponentIndexList() const
        {
            return GetConcept()->GetEntityIDsToComponentIndexList();
        }

        [[nodiscard]] std::span<const EntityID> GetComponentIndexToEntityIDList() const
        {
            return GetConcept()->GetComponentIndexToEntityIDList();
        }

        [[nodiscard]] std::type_index GetType() const
        {
            return mType;
        }

        template<typename T>
        [[nodiscard]] static T* GetComponentPtr(std::span<const uint32_t> entityIDToComponentIndex, std::span<T> components, EntityID entityID)
        {
            const uint32_t componentIndex = entityIDToComponentIndex[entityID.id];
            if (componentIndex == InvalidComponentIndex)
            {
                return nullptr;
            }
            return &components[componentIndex];
        }

        template<typename T>
        [[nodiscard]] static const T* GetComponentPtr(std::span<const uint32_t> entityIDToComponentIndex, std::span<const T> components, EntityID entityID)
        {
            const uint32_t componentIndex = entityIDToComponentIndex[entityID.id];
            if (componentIndex == InvalidComponentIndex)
            {
                return nullptr;
            }
            return &components[componentIndex];
        }

        template<typename T>
        [[nodiscard]] static T& GetComponentUnsafe(std::span<const uint32_t> entityIDToComponentIndex, std::span<T> components, uint32_t entityID)
        {
            const uint32_t componentIndex = entityIDToComponentIndex[entityID];
            return components[componentIndex];
        }

        template<typename T>
        [[nodiscard]] static const T& GetComponentUnsafe(std::span<const uint32_t> entityIDToComponentIndex, std::span<const T> components, uint32_t entityID)
        {
            const uint32_t componentIndex = entityIDToComponentIndex[entityID];
            return components[componentIndex];
        }

        template<typename T>
        [[nodiscard]] static T& GetComponentUnsafe(std::span<const uint32_t> entityIDToComponentIndex, std::span<T> components, EntityID entityID)
        {
            return GetComponentUnsafe(entityIDToComponentIndex, components, entityID.id);
        }

        template<typename T>
        [[nodiscard]] static const T& GetComponentUnsafe(std::span<const uint32_t> entityIDToComponentIndex, std::span<const T> components, EntityID entityID)
        {
            return GetComponentUnsafe(entityIDToComponentIndex, components, entityID.id);
        }

        [[nodiscard]] bool IsMovedFrom() const
        {
            return mType == std::type_index(typeid(void));
        }

        [[nodiscard]] bool operator==(const ComponentPoolNew& other) const
        {
            if (mType != other.mType)
            {
                return false;
            }
            return GetConcept()->Equals(other.GetConcept());
        }

        template<typename T>
        constexpr std::span<T> Iterate()
        {
            ASSERT(mType == std::type_index(typeid(T)), "ComponentPoolSBO::Iterate: Type mismatch");
            auto c = GetConcept();
            return std::span<T>(reinterpret_cast<T*>(c->Data()), c->GetCount());
        }

    private:

        class Concept
        {
        public:

            Concept() = default;
            virtual ~Concept() = default;

            virtual void* Add(EntityID entityID) = 0;
            virtual void* Add(EntityID entityID, const void* defaultValuePtr) = 0;
            virtual void* AddMoved(EntityID entityID, void* defaultValuePtr) = 0;
            [[nodiscard]] virtual void* Get(EntityID entityID) = 0;
            [[nodiscard]] virtual const void* Get(EntityID entityID) const = 0;
            virtual void Remove(const EntityID entityID) = 0;
            virtual void Reserve(const size_t size) = 0;
            [[nodiscard]] virtual void* Data() = 0;
            [[nodiscard]] virtual const void* Data() const = 0;
            [[nodiscard]] virtual size_t GetSize() const = 0;
            [[nodiscard]] virtual size_t GetCount() const = 0;
            [[nodiscard]] virtual const void* GetComponentRangePtr() const = 0;
            [[nodiscard]] virtual const std::vector<uint32_t>& GetEntityIDsToComponentIndexList() const = 0;
            [[nodiscard]] virtual const std::vector<EntityID>& GetComponentIndexToEntityIDList() const = 0;

            virtual void Clone(Concept* memory) const = 0;
            virtual void Move(Concept* memory) noexcept = 0;
            virtual bool Equals(const Concept* other) const = 0;
            virtual std::type_index GetType() const = 0;
        };

        template<typename T>
        class Model final : public Concept
        {
        public:

            Model() = default;

            void* Add(const EntityID entityID) override
            {
                return &AddInternal(entityID, T{});
            }

            void* Add(const EntityID entityID, const void* defaultValuePtr) override
            {
                ASSERT(defaultValuePtr != nullptr, "ComponentPoolSBO::Add: defaultValuePtr is nullptr");
                return &AddInternal(entityID, *reinterpret_cast<const T*>(defaultValuePtr));
            }

            void* AddMoved(const EntityID entityID, void* defaultValuePtr) override
            {
                ASSERT(defaultValuePtr != nullptr, "ComponentPoolSBO::AddMoved: defaultValuePtr is nullptr");
                T& defaultValue = *reinterpret_cast<T*>(defaultValuePtr);
                return &AddInternal(entityID, std::move(defaultValue));
            }

            template<typename U>
            T& AddInternal(const EntityID entityID, U&& defaultValue)
            {
                return mComponents.insert(entityID, std::forward<U>(defaultValue));
            }

            [[nodiscard]] void* Get(const EntityID entityID) override
            {
                if (auto v = mComponents.lookup(entityID))
                {
                    return &v->get();
                }
                return nullptr;
            }

            [[nodiscard]] const void* Get(const EntityID entityID) const override
            {
                if (auto v = mComponents.lookup(entityID))
                {
                    return &v->get();
                }
                return nullptr;
            }

            void Remove(const EntityID entityID) override
            {
                mComponents.erase(entityID);
            }

            void Reserve(const size_t size) override
            {
                mComponents.reserve(size);
            }

            [[nodiscard]] void* Data() override
            {
                return mComponents.data();
            }

            [[nodiscard]] const void* Data() const override
            {
                return mComponents.data();
            }

            [[nodiscard]] size_t GetSize() const override
            {
                return sizeof(T);
            }

            [[nodiscard]] size_t GetCount() const override
            {
                return mComponents.size();
            }

            [[nodiscard]] const void* GetComponentRangePtr() const override
            {
                return &mComponents;
            }

            [[nodiscard]] const std::vector<uint32_t>& GetEntityIDsToComponentIndexList() const override
            {
                return mComponents.GetObjectIndexToArrayIndexList();
            }

            [[nodiscard]] const std::vector<EntityID>& GetComponentIndexToEntityIDList() const override
            {
                return mComponents.GetArrayIndexToObjectIndexList();
            }

            void Clone(Concept* memory) const override
            {
                std::construct_at(reinterpret_cast<Model*>(memory), *this);
            }

            void Move(Concept* memory) noexcept override
            {
                std::construct_at(reinterpret_cast<Model*>(memory), std::move(*this));
            }

            [[nodiscard]] bool Equals(const Concept* other) const override
            {
                if (typeid(T) != other->GetType())
                {
                    return false;
                }
                const Model* otherModel = reinterpret_cast<const Model*>(other);
                if constexpr (std::equality_comparable<T>)
                {
                    return std::ranges::equal(mComponents, otherModel->mComponents);
                }
                else
                {
                    throw std::runtime_error("ComponentPoolNew::Model<T>::Equals: Type T is not equality comparable");
                }
            }

            [[nodiscard]] std::type_index GetType() const override
            {
                return std::type_index(typeid(T));
            }

        private:

            struct EntityIDToComponentIndexTransformFunc final
            {
                [[nodiscard]] constexpr std::size_t operator()(EntityID entityID) const noexcept
                {
                    return static_cast<std::size_t>(entityID.id);
                }
            };

            clxstd::sparse_map<T, EntityID, EntityIDToComponentIndexTransformFunc> mComponents;
        };

    private:

        [[nodiscard]] Concept* GetConcept()
        {
            return reinterpret_cast<Concept*>(mBuffer.data());
        }

        [[nodiscard]] const Concept* GetConcept() const
        {
            return reinterpret_cast<const Concept*>(mBuffer.data());
        }


    private:

        static constexpr std::size_t BufferSize = sizeof(Model<std::byte>);
        static constexpr std::size_t BufferAlignment = 16;

        static_assert(BufferSize == sizeof(Model<std::string>), "BufferSize must be equal for all Model types");

        alignas(BufferAlignment) std::array<std::byte, BufferSize> mBuffer = {};
        std::type_index mType;
    };
}