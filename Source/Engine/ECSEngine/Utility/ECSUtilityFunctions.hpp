#pragma once
#include <vector>
#include <algorithm>
#include <variant>

#include "Engine/CLXSTL/assert.hpp"
#include "Engine/CLXSTL/visitor.hpp"
#include "Engine/CLXSTL/index.hpp"
#include "Engine/CLXSTL/index_variant.hpp"

#include "Engine/Math/Transform3.hpp"
#include "Engine/ECS/EntityID.hpp"
#include "Engine/ECS/ECS.hpp"
#include "Engine/ECSEngine/Components/TransformHierarchyComponent.hpp"
#include "Engine/ECSEngine/Components/TransformComponent.hpp"
#include "Engine/ECSEngine/Components/NameComponent.hpp"
#include "Engine/Math/RotationMath.hpp"

namespace CLX
{

    template<typename T>
    [[nodiscard]] constexpr bool Contains(const std::ranges::range auto& a, const T& value)
    {
        return std::ranges::find(a, value) != end(a);
    }

    inline bool IsEntityDescendant(const ECS& ecs, const EntityID isChildID, const EntityID parentID)
    {
        const TransformHierarchyComponent* hiererchyChild = ecs.GetComponent<TransformHierarchyComponent>(isChildID);
        ASSERT(hiererchyChild != nullptr, "Hierarchy component is null");

        if (hiererchyChild->parent == parentID)
        {
            return true;
        }

        if (hiererchyChild->parent == InvalidEntityID)
        {
            return false;
        }

        return IsEntityDescendant(ecs, hiererchyChild->parent, parentID);
    }

    inline bool IsEntityChildable(const ECS& ecs, const EntityID parentID, const EntityID childID)
    {
        if (parentID == InvalidEntityID || childID == InvalidEntityID)
        {
            return false;
        }
        if (parentID == childID)
        {
            return false;
        }
        if (IsEntityDescendant(ecs, parentID, childID))
        {
            return false;
        }
        return true;
    }

    constexpr void AddBasedOnChildIndexVariant(std::vector<EntityID>& entities, const EntityID entityID, clxstd::index_variant childIndex)
    {
        std::visit(clxstd::visitor
            {
                [&](const clxstd::first_index&)
                {
                    entities.insert(begin(entities), entityID);
                },
                [&](const clxstd::index& index)
                {
                    ASSERT(index.value <= entities.size(), "Index is out of bounds");
                    entities.insert(begin(entities) + index.value, entityID);
                },
                [&](const clxstd::last_index&)
                {
                    entities.push_back(entityID);
                }
            }, childIndex);
    }

    constexpr void RemoveBasedOnIndexVariant(std::vector<EntityID>& entities, clxstd::index_variant childIndex)
    {
        std::visit(clxstd::visitor
            {
                [&](const clxstd::first_index&)
                {
                    entities.erase(entities.begin());
                },
                [&](const clxstd::index& index)
                {
                   entities.erase(begin(entities) + index.value);
                },
                [&](const clxstd::last_index&)
                {
                   entities.pop_back();
                }
            }, childIndex);
    }

    inline bool SetParentEntity(ECS& ecs, const EntityID childID, const EntityID parentID, clxstd::index_variant childIndex = clxstd::last_index{})
    {
        if (parentID == InvalidEntityID)
        {
            auto hierarchyComponent = ecs.GetComponent<TransformHierarchyComponent>(childID);
            if (hierarchyComponent->parent != InvalidEntityID)
            {
                auto parentHierarchyComponent = ecs.GetComponent<TransformHierarchyComponent>(hierarchyComponent->parent);
                std::erase(parentHierarchyComponent->children, childID);
            }
            hierarchyComponent->parent = InvalidEntityID;
        }
        if (!IsEntityChildable(ecs, parentID, childID))
        {
            return false;
        }
        {
            ecs.InsertComponent<TransformHierarchyComponent>(parentID);
        }
        TransformHierarchyComponent& hierachyComponentChild = ecs.InsertComponent<TransformHierarchyComponent>(childID);
        TransformHierarchyComponent& hierarchyComponentParent = *ecs.GetComponent<TransformHierarchyComponent>(parentID);

        if (Contains(hierarchyComponentParent.children, childID))
        {
            return false;
        }

        const EntityID previousParentID = hierachyComponentChild.parent;
        if (previousParentID != InvalidEntityID)
        {
            TransformHierarchyComponent& hierarchyComponentPreviousParent = *ecs.GetComponent<TransformHierarchyComponent>(previousParentID);

            std::erase(hierarchyComponentPreviousParent.children, childID);
        }
        hierachyComponentChild.parent = parentID;

        AddBasedOnChildIndexVariant(hierarchyComponentParent.children, childID, childIndex);

        return true;
    }

    [[nodiscard]] inline std::vector<EntityID> GetRootEntities(const ECS& ecs)
    {
        std::vector<EntityID> rootEntities;
        for (auto entityView : ecs.ViewEntities())
        {
            rootEntities.push_back(entityView.GetEntityID());
        }
        ecs.ForEach([&rootEntities](const EntityID entityID, const TransformHierarchyComponent& hierarchyComponent)
            {
                if (hierarchyComponent.parent != InvalidEntityID)
                {
                    std::erase(rootEntities, entityID);
                }
            });
        return rootEntities;
    }

    [[nodiscard]] inline std::span<const EntityID> GetEntityChildren(const ECS& ecs, const EntityID entityID)
    {
        return ecs.GetComponent<TransformHierarchyComponent>(entityID)->children;
    }

    [[nodiscard]] inline std::vector<EntityID> GetEntityDescendants(const ECS& ecs, const EntityID entityID)
    {
        std::vector<EntityID> allChildren;
        auto* tch = ecs.GetComponent<TransformHierarchyComponent>(entityID);
        ASSERT(tch != nullptr, "Hierarchy component is null");
        const auto& children = tch->children;
        allChildren.insert(allChildren.end(), children.begin(), children.end());
        for (const auto& child : children)
        {
            const auto& grandChildren = GetEntityDescendants(ecs, child);
            allChildren.insert(allChildren.end(), grandChildren.begin(), grandChildren.end());
        }
        return allChildren;
    }

    [[nodiscard]] inline EntityID GetParentEntity(const ECS& ecs, const EntityID entityID)
    {
        return ecs.GetComponent<TransformHierarchyComponent>(entityID)->parent;
    }

    [[nodiscard]] inline std::vector<EntityID> GetEntityAncestors(const ECS& ecs, const EntityID entityID, bool includeSelf = false)
    {
        std::vector<EntityID> ancestors;
        if (includeSelf)
        {
            ancestors.push_back(entityID);
        }

        EntityID parent = GetParentEntity(ecs, entityID);
        while (parent != InvalidEntityID)
        {
            ancestors.push_back(parent);
            parent = GetParentEntity(ecs, parent);
        }

        return ancestors;
    }

    template<typename T>
    [[nodiscard]] inline bool HasAncestorComponent(const ECS& ecs, const EntityID entityID, const bool includeSelf)
    {
        EntityID entityToCheck = includeSelf ? entityID : GetParentEntity(ecs, entityID);
        while (entityToCheck != InvalidEntityID)
        {
            if (ecs.HasComponent<T>(entityToCheck))
            {
                return true;
            }
            entityToCheck = GetParentEntity(ecs, entityToCheck);
        }
        return false;
    }

    [[nodiscard]] inline const Transform& GetEntityTransform(const ECS& ecs, const EntityID entityID)
    {
        const TransformComponent* transformComponent = ecs.GetComponent<TransformComponent>(entityID);
        ASSERT(transformComponent != nullptr, "Transform component is null");
        return transformComponent->transform;
    }

    [[nodiscard]] inline Transform GetEntityWorldTransform(const ECS& ecs, const EntityID entityID)
    {
        const Transform& localTransform = GetEntityTransform(ecs, entityID);
        const EntityID parentID = GetParentEntity(ecs, entityID);
        if (parentID != InvalidEntityID)
        {
            return ToWorldSpace(localTransform, GetEntityWorldTransform(ecs, parentID));
        }

        return localTransform;
    }

    [[nodiscard]] inline Transform GetEntityLocalTransform(const ECS& ecs, const EntityID entityID, const Transform& worldTransform)
    {
        const TransformHierarchyComponent* hierarchyComponent = ecs.GetComponent<TransformHierarchyComponent>(entityID);
        ASSERT(hierarchyComponent != nullptr, "Hierarchy component is null");
        if (hierarchyComponent->parent != InvalidEntityID)
        {
            return Transform::FromMatrix(ToLocalSpace(worldTransform.GetMatrix(), GetEntityWorldTransform(ecs, hierarchyComponent->parent).GetMatrix()));
        }

        return worldTransform;
    }

    inline void SetEntityTransform(ECS& ecs, const EntityID entityID, const Transform& transform)
    {
        TransformComponent* transformComponent = ecs.GetComponent<TransformComponent>(entityID);
        ASSERT(transformComponent != nullptr, "Transform component is null");
        transformComponent->transform = transform;
    }

    inline void SetEntityWorldTransform(ECS& ecs, const EntityID entityID, const Transform& transform)
    {
        const EntityID parentID = GetParentEntity(ecs, entityID);
        if (parentID == InvalidEntityID)
        {
            SetEntityTransform(ecs, entityID, transform);
            return;
        }

        const Transform parentWorldTransform = GetEntityWorldTransform(ecs, parentID);

        SetEntityTransform(ecs, entityID, ToLocalSpace(transform, parentWorldTransform));
    }

    [[nodiscard]] inline const clxstd::fixed_string_64& GetEntityName(const ECS& ecs, const EntityID entityID)
    {
        const NameComponent* nameComponent = ecs.GetComponent<NameComponent>(entityID);
        ASSERT(nameComponent != nullptr, "Name component is null");
        return nameComponent->name;
    }

    inline void SetEntityName(ECS& ecs, const EntityID entityID, clxstd::fixed_string_64 name)
    {
        NameComponent* nameComponent = ecs.GetComponent<NameComponent>(entityID);
        ASSERT(nameComponent != nullptr, "Name component is null");
        nameComponent->name = std::move(name);
    }

    [[nodiscard]] constexpr EntityID FindFirstEntity(std::ranges::range auto&& range, auto&& predicate)
    {
        auto it = std::ranges::find_if(range, predicate);
        if (it != std::ranges::end(range))
        {
            return *it;
        }
        return InvalidEntityID;
    }

    [[nodiscard]] inline EntityID FindFirstEntityInChildren(const ECS& ecs, EntityID entityID, auto&& predicate)
    {
        return FindFirstEntity(GetEntityChildren(ecs, entityID), predicate);
    }
}