#include "Editor/Precompiled/EditorPch.hpp"
#include "ECSEditorFunctions.hpp"
#include "Editor/Command/Core/EditorCommandTracker.hpp"
#include "Engine/ECSEngine/Components/NameComponent.hpp"
#include "Engine/ECSEngine/Components/TransformHierarchyComponent.hpp"
#include "Editor/Command/Commands/SetDataPtrCommand.hpp"
#include "Engine/ECSEngine/Components/MeshComponent.hpp"
#include "Engine/ECSEngine/Utility/ECSUtilityFunctions.hpp"
#include "Engine/Utility/Camera.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include "Engine/Reflection/DataTypeRegistry.hpp"
#include "Engine/Asset/AssetTypes/EntityCompositionAsset.hpp"
#include "Engine/ECS/EntityComposition.hpp"
#include "Engine/ECSEngine/Components/EntityCompositionInstantiationComponent.hpp"
#include "Engine/ECSEngine/Utility/ECSEntityCompositionUtility.hpp"
#include "Engine/Utility/Visitor.hpp"
#include "Engine/Reflection/PropertyPath.hpp"
#include "Engine/Utility/AssetPath.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/ECS/ECSManager.hpp"
#include "Editor/EntityCompositionInstantiationManager.hpp"
#include "Editor/Command/Commands/SetEntityTransformCommand.hpp"
#include "Engine/Utility/Memory/DynamicMemoryArena.hpp"

namespace CLX
{

    constexpr bool CaseInsensitiveContains(const std::string& str, const std::string& searchString)
    {
        auto it = std::search(
            str.begin(), str.end(),
            searchString.begin(), searchString.end(),
            [](char ch1, char ch2) { return std::tolower(ch1) == std::tolower(ch2); }
        );
        return (it != str.end());
    }

    void InsertRange(std::ranges::range auto& range, std::ranges::range auto&& range2)
    {
        range.insert(range.end(), range2.begin(), range2.end());
    }

    bool AreEntitiesEqual(const ECS& ecs1, const EntityID entityID1, const ECS& ecs2, const EntityID entityID2, const DataTypeRegistry& dataTypeRegistry)
    {
        for (auto [type1, type2] : std::views::zip(ecs1.ViewEntity(entityID1), ecs2.ViewEntity(entityID2)))
        {
            if (type1.first != type2.first)
            {
                return false;
            }
            else
            {
                if (!dataTypeRegistry.EqualsData(GetDataTypeID(type1.first), type1.second, type2.second))
                {
                    return false;
                }
            }
        }

        return true;
    }


    std::size_t GetEntityIndexInParent(const ECS& ecs, const EntityID entityID, const std::vector<EntityID>& rootEntities)
    {
        const EntityID parentID = GetParentEntity(ecs, entityID);
        if (parentID == InvalidEntityID)
        {
            auto it = std::ranges::find(rootEntities, entityID);
            ASSERT(it != end(rootEntities), "Entity ID not found in root entities");
            return std::ranges::distance(begin(rootEntities), it);
        }
        else
        {
            auto parentTransformComponent = ecs.GetComponent<TransformHierarchyComponent>(parentID);
            ASSERT(parentTransformComponent != nullptr, "Invalid parent transform component");
            auto it = std::ranges::find(parentTransformComponent->children, entityID);
            ASSERT(it != end(parentTransformComponent->children), "Entity ID not found in parent's children");
            return std::ranges::distance(begin(parentTransformComponent->children), it);
        }
    }

    //static void SwapEntities(ECS& ecs1, ECS& ecs2, EntityID entityID1, EntityID entityID2)
    //{
    //    const EntityID tempCopy = ecs1.CopyEntity(entityID1, ecs2);
    //    ecs1.ReplaceEntity(entityID1, ecs2, entityID2);
    //    ecs2.ReplaceEntity(entityID2, ecs2, tempCopy);
    //    ecs2.DestroyEntity(tempCopy);
    //}

    void DestroyEntityHierarchy(ECS& ecs, const EntityID entityID)
    {
        auto children = GetEntityDescendants(ecs, entityID);
        for (auto child : children)
        {
            ecs.DestroyEntity(child);
        }
        ecs.DestroyEntity(entityID);
    }

    std::map<EntityID, EntityID> DuplicateEntityHierarchy(ECS& ecs, const EntityID entityID, const IndexVariant childIndex, const DataTypeRegistry& dataTypeRegistry)
    {
        const EntityID createdEntityID = ecs.DuplicateEntity(entityID);
        std::map<EntityID, EntityID> oldToNewEntityIDMap;
        oldToNewEntityIDMap[entityID] = createdEntityID;
        std::vector<EntityID> children = GetEntityDescendants(ecs, entityID);

        for (auto child : children)
        {
            const EntityID createdChildEntityID = ecs.DuplicateEntity(child);
            oldToNewEntityIDMap[child] = createdChildEntityID;
        }

        // Remap parent-child relationships in the duplicated entities
        RemapComponentEntityIDs(ecs, createdEntityID, oldToNewEntityIDMap, dataTypeRegistry);

        for (auto child : children)
        {
            const EntityID createdChildEntityID = oldToNewEntityIDMap.at(child);
            RemapComponentEntityIDs(ecs, createdChildEntityID, oldToNewEntityIDMap, dataTypeRegistry);
        }

        const EntityID parentID = GetParentEntity(ecs, entityID);
        ASSERT(parentID == GetParentEntity(ecs, createdEntityID), "Parent ID mismatch");
        if (parentID != InvalidEntityID)
        {
            AddBasedOnChildIndexVariant(ecs.GetComponent<TransformHierarchyComponent>(parentID)->children, createdEntityID, childIndex);
        }

        return oldToNewEntityIDMap;
    }


    static std::map<EntityID, EntityID> PasteEntityHierarchy(ECS& targetECS, const ECS& sourceECS, const EntityID entityID, const EntityID targetParentID,
        const IndexVariant childIndex, const DataTypeRegistry& dataTypeRegistry)
    {
        const EntityID createdEntityID = sourceECS.CopyEntity(entityID, targetECS);
        std::map<EntityID, EntityID> oldToNewEntityIDMap;
        oldToNewEntityIDMap[entityID] = createdEntityID;
        std::vector<EntityID> children = GetEntityDescendants(sourceECS, entityID);

        for (auto child : children)
        {
            const EntityID createdChildEntityID = sourceECS.CopyEntity(child, targetECS);
            oldToNewEntityIDMap[child] = createdChildEntityID;
        }

        // Remap parent-child relationships in the duplicated entities
        RemapComponentEntityIDs(targetECS, createdEntityID, oldToNewEntityIDMap, dataTypeRegistry);

        for (auto child : children)
        {
            const EntityID createdChildEntityID = oldToNewEntityIDMap.at(child);
            RemapComponentEntityIDs(targetECS, createdChildEntityID, oldToNewEntityIDMap, dataTypeRegistry);
        }

        if (targetParentID != InvalidEntityID)
        {
            SetParentEntity(targetECS, targetParentID, createdEntityID, childIndex);

        }
        /*   const EntityID parentID = GetParentEntity(targetECS, entityID);
           ASSERT(parentID == GetParentEntity(targetECS, createdEntityID));
           if (parentID != InvalidEntityID)
           {
               AddBasedOnChildIndexVariant(targetECS.GetComponent<TransformHierarchyComponent>(parentID)->children, createdEntityID, childIndex);
           }*/

        return oldToNewEntityIDMap;
    }

    void ActivateEntityHierarchy(ECS& ecs, const EntityID entityID)
    {
        ecs.ActivateEntity(entityID);
        auto children = GetEntityDescendants(ecs, entityID);
        for (auto child : children)
        {
            ecs.ActivateEntity(child);
        }
    }

    void DeactivateEntityHierarchy(ECS& ecs, const EntityID entityID)
    {
        ecs.DeactivateEntity(entityID);
        auto children = GetEntityDescendants(ecs, entityID);
        for (auto child : children)
        {
            ecs.DeactivateEntity(child);
        }
    }

    EntityID PasteEntityHierarchy(ECS& ecs, const ECS& sourceECS, const EntityID entityID, const EntityID targetParentID, std::vector<EntityID>& rootEntities, const IndexVariant childIndex, const DataTypeRegistry& dataTypeRegistry, EditorCommandTracker& commandTracker)
    {
        std::map<EntityID, EntityID> oldToNewEntityIDMap = PasteEntityHierarchy(ecs, sourceECS, entityID, targetParentID, childIndex, dataTypeRegistry);
        const EntityID newEntityID = oldToNewEntityIDMap.at(entityID);

        struct DuplicateEntityHierarchyData final
        {
            EntityID entityID;
            EntityID duplicatedEntityID;
            std::reference_wrapper<ECS> ecs;
            std::reference_wrapper<std::vector<EntityID>> rootEntities;
            EntityID parentID;
            IndexVariant indexVariant;
        };

        DuplicateEntityHierarchyData data
        {
            .entityID = entityID,
            .duplicatedEntityID = newEntityID,
            .ecs = ecs,
            .rootEntities = rootEntities,
            .parentID = targetParentID,
            .indexVariant = childIndex
        };

        auto doCommand = [](const DuplicateEntityHierarchyData& data)
            {
                ActivateEntityHierarchy(data.ecs.get(), data.duplicatedEntityID);

                if (data.parentID == InvalidEntityID)
                {
                    AddBasedOnChildIndexVariant(data.rootEntities.get(), data.duplicatedEntityID, data.indexVariant);
                }
            };

        auto undoCommand = [](const DuplicateEntityHierarchyData& data)
            {
                DeactivateEntityHierarchy(data.ecs.get(), data.duplicatedEntityID);

                if (data.parentID == InvalidEntityID)
                {
                    RemoveBasedOnIndexVariant(data.rootEntities.get(), data.indexVariant);
                }
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Duplicate Entity and Children"));

        return newEntityID;
    }


    EntityID DuplicateEntityHierarchy(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, const IndexVariant indexVariant, const DataTypeRegistry& dataTypeRegistry, EditorCommandTracker& commandTracker)
    {
        return PasteEntityHierarchy(
            ecs,
            ecs,
            entityID,
            GetParentEntity(ecs, entityID),
            rootEntities,
            indexVariant,
            dataTypeRegistry,
            commandTracker
        );
    }

    static EntityID CreateRootEntity(ECS& ecs, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker)
    {
        const EntityID createdEntityID = ecs.CreateEntity();

        struct CreateEntityData final
        {
            EntityID createdEntityID;
            std::reference_wrapper<ECS> ecs;
            std::reference_wrapper<std::vector<EntityID>> rootEntities;
            std::size_t rootIndex = 0;
        };

        CreateEntityData data
        {
             .createdEntityID = createdEntityID,
             .ecs = ecs,
             .rootEntities = rootEntities,
             .rootIndex = rootEntities.size()
        };

        auto doCommand = [](const CreateEntityData& data)
            {
                data.rootEntities.get().insert(begin(data.rootEntities.get()) + data.rootIndex, data.createdEntityID);
                data.ecs.get().ActivateEntity(data.createdEntityID);
            };

        auto undoCommand = [](const CreateEntityData& data)
            {
                data.rootEntities.get().erase(begin(data.rootEntities.get()) + data.rootIndex);
                data.ecs.get().DeactivateEntity(data.createdEntityID);
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Create Root Entity"));

        return createdEntityID;
    }

    EntityID CreateChildEntity(ECS& ecs, const EntityID parentID, EditorCommandTracker& commandTracker)
    {
        const EntityID createdEntityID = ecs.CreateEntity();
        struct CreateEntityData final
        {
            EntityID createdEntityID;
            std::reference_wrapper<ECS> ecs;
            EntityID parentID;
            std::size_t index = 0;
        };

        CreateEntityData data
        {
            .createdEntityID = createdEntityID,
            .ecs = ecs,
            .parentID = parentID,
            .index = ecs.GetComponent<TransformHierarchyComponent>(parentID)->children.size()
        };

        auto doCommand = [](const CreateEntityData& data)
            {
                TransformHierarchyComponent* parentComponent = data.ecs.get().GetComponent<TransformHierarchyComponent>(data.parentID);
                parentComponent->children.insert(begin(parentComponent->children) + data.index, data.createdEntityID);
                TransformHierarchyComponent* childComponent = data.ecs.get().GetComponent<TransformHierarchyComponent>(data.createdEntityID);
                childComponent->parent = data.parentID;
                data.ecs.get().ActivateEntity(data.createdEntityID);
            };

        auto undoCommand = [](const CreateEntityData& data)
            {
                TransformHierarchyComponent* parentComponent = data.ecs.get().GetComponent<TransformHierarchyComponent>(data.parentID);
                parentComponent->children.erase(begin(parentComponent->children) + data.index);
                TransformHierarchyComponent* childComponent = data.ecs.get().GetComponent<TransformHierarchyComponent>(data.createdEntityID);
                childComponent->parent = InvalidEntityID;
                data.ecs.get().DeactivateEntity(data.createdEntityID);
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Create Entity"));

        return createdEntityID;
    }

    EntityID CreateEntity(ECS& ecs, std::vector<EntityID>& rootEntities, const EntityID parentID, EditorCommandTracker& commandTracker)
    {
        if (parentID == InvalidEntityID)
        {
            return CreateRootEntity(ecs, rootEntities, commandTracker);
        }
        else
        {
            return CreateChildEntity(ecs, parentID, commandTracker);
        }
    }

    static void DestroyRootEntity(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker)
    {
        struct DestroyEntityData
        {
            std::reference_wrapper<ECS> ecs;
            EntityID entityID;
            std::size_t index = 0;
            std::reference_wrapper<std::vector<EntityID>> rootEntities;
        };

        DestroyEntityData data
        {
            .ecs = ecs,
            .entityID = entityID,
            .index = static_cast<std::size_t>(std::ranges::distance(begin(rootEntities), std::ranges::find(rootEntities, entityID))),
            .rootEntities = rootEntities
        };

        auto doCommand = [](const DestroyEntityData& data)
            {
                data.rootEntities.get().erase(begin(data.rootEntities.get()) + data.index);
                EntityID entityID = data.entityID;
                entityID.generation = std::numeric_limits<uint32_t>::max();
                data.ecs.get().DeactivateEntity(entityID);
            };

        auto undoCommand = [](const DestroyEntityData& data)
            {
                data.rootEntities.get().insert(begin(data.rootEntities.get()) + data.index, data.entityID);
                data.ecs.get().ActivateEntity(data.entityID);
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Destroy Root Entity"));
    }

    static void DestroyChildEntity(ECS& ecs, const EntityID entityID, EditorCommandTracker& commandTracker)
    {
        TransformHierarchyComponent* hierarchyComponent = ecs.GetComponent<TransformHierarchyComponent>(entityID);
        ASSERT(hierarchyComponent != nullptr, "Invalid hierarchy component");
        ASSERT(hierarchyComponent->parent != InvalidEntityID, "Invalid parent ID");

        struct DestroyEntityData final
        {
            EntityID parentID;
            EntityID childID;
            std::size_t index = 0;
            std::reference_wrapper<ECS> ecs;
        };

        TransformHierarchyComponent* parentChildrenTransformComponent = ecs.GetComponent<TransformHierarchyComponent>(hierarchyComponent->parent);
        ASSERT(parentChildrenTransformComponent != nullptr, "Invalid parent transform component");

        DestroyEntityData data
        {
            .parentID = hierarchyComponent->parent,
            .childID = entityID,
            .index = static_cast<std::size_t>(std::ranges::distance(begin(parentChildrenTransformComponent->children), std::ranges::find(parentChildrenTransformComponent->children, entityID))),
            .ecs = ecs
        };

        auto doCommand = [](const DestroyEntityData& data)
            {
                TransformHierarchyComponent* parentChildrenTransformComponent = data.ecs.get().GetComponent<TransformHierarchyComponent>(data.parentID);
                std::erase(parentChildrenTransformComponent->children, data.childID);
                data.ecs.get().DeactivateEntity(data.childID);
            };

        auto undoCommand = [](const DestroyEntityData& data)
            {
                TransformHierarchyComponent* parentChildrenTransformComponent = data.ecs.get().GetComponent<TransformHierarchyComponent>(data.parentID);
                parentChildrenTransformComponent->children.insert(begin(parentChildrenTransformComponent->children) + data.index, data.childID);
                data.ecs.get().ActivateEntity(data.childID);
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Destroy Child Entity"));
    }

    void DestroyEntity(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker)
    {
        if (std::ranges::find(rootEntities, entityID) != end(rootEntities))
        {
            DestroyRootEntity(ecs, entityID, rootEntities, commandTracker);
        }
        else
        {
            DestroyChildEntity(ecs, entityID, commandTracker);
        }
    }

    void DestroyEntities(ECS& ecs, const std::ranges::range auto& entityIDs, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker)
    {
        commandTracker.BeginComposite("Destroy Entities");
        for (const EntityID entityID : entityIDs)
        {
            DestroyEntity(ecs, entityID, rootEntities, commandTracker);
        }
        commandTracker.EndComposite();
    }

    void DestroyEntities(ECS& ecs, const std::set<EntityID>& entityIDs, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker)
    {
        commandTracker.BeginComposite("Destroy Entities");
        for (const EntityID entityID : entityIDs)
        {
            DestroyEntity(ecs, entityID, rootEntities, commandTracker);
        }
        commandTracker.EndComposite();
    }

    void DestroyEntityHierarchy(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker)
    {
        auto allChildren = GetEntityDescendants(ecs, entityID);
        allChildren.push_back(entityID);

        DestroyEntities(ecs, allChildren, rootEntities, commandTracker);
    }

    void DestroyEntityHierarchies(ECS& ecs, const std::set<EntityID>& entityIDs, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker)
    {
        std::set<EntityID> allEntityIDsToDestroy;

        for (EntityID entityID : entityIDs)
        {
            auto children = GetEntityDescendants(ecs, entityID);
            allEntityIDsToDestroy.insert(entityID);
            allEntityIDsToDestroy.insert(children.begin(), children.end());
        }

        DestroyEntities(ecs, allEntityIDsToDestroy, rootEntities, commandTracker);
    }

    void SetEntitySelection(const std::set<EntityID>& entityIDs, std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker)
    {
        if (entityIDs == selectedEntityIDs)
        {
            return;
        }
        SetDataPtrCommand<std::set<EntityID>> command;
        command.mNewValue = entityIDs;
        command.mOldValue = selectedEntityIDs;
        command.mPtr = &selectedEntityIDs;

        commandTracker.ExecuteCommand(EditorCommand(command, "Select Entities"));
    }

    void SetEntitySelection(const EntityID entityIDs, std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker)
    {
        SetEntitySelection(std::set<EntityID>{ entityIDs }, selectedEntityIDs, commandTracker);
    }

    void ClearEntitySelection(std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker)
    {
        SetEntitySelection(std::set<EntityID>{}, selectedEntityIDs, commandTracker);
    }

    void AppendEntitySelection(const EntityID entityID, std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker)
    {
        if (selectedEntityIDs.contains(entityID))
        {
            return;
        }

        std::set newSelectedEntities = selectedEntityIDs;
        newSelectedEntities.insert(entityID);
        SetEntitySelection(newSelectedEntities, selectedEntityIDs, commandTracker);
    }

    void AppendEntitySelection(const std::set<EntityID>& entityIDs, std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker)
    {
        std::size_t selectedEntityCount = selectedEntityIDs.size();
        std::set newSelectedEntities = selectedEntityIDs;
        newSelectedEntities.insert(entityIDs.begin(), entityIDs.end());
        if (newSelectedEntities.size() == selectedEntityCount)
        {
            return;
        }
        SetEntitySelection(newSelectedEntities, selectedEntityIDs, commandTracker);
    }

    /*void SelectEntity(const EntityID entityID, EntityID& selectedEntityID, EditorCommandTracker& commandTracker)
    {
        if (entityID == selectedEntityID)
        {
            return;
        }

        SetDataPtrCommand<EntityID> command;

        command.mNewValue = entityID;
        command.mOldValue = selectedEntityID;
        command.mPtr = &selectedEntityID;

        commandTracker.ExecuteCommand(EditorCommand(command, "Select Entity"));
    }*/

    static void AddComponentToEntity(ECS& ecs, const EntityID entityID, const DataTypeID dataTypeID, const std::string& componentName/*, ECS& ecsBuffer*/, EditorCommandTracker& commandTracker)
    {
        struct AddComponentData final
        {
            std::reference_wrapper<ECS> ecs;
            EntityID entityID;
            DataTypeID dataTypeID;
        };

        AddComponentData data
        {
            .ecs = ecs,
            .entityID = entityID,
            .dataTypeID = dataTypeID
        };

        auto doCommand = [](const AddComponentData& data)
            {
                data.ecs.get().GetRegistry().GetComponentType(data.dataTypeID.typeIndex).addComponentFunction(data.ecs.get(), data.entityID, nullptr);

            };

        auto undoCommand = [](const AddComponentData& data)
            {
                data.ecs.get().RemoveComponent(data.entityID, data.dataTypeID.typeIndex);
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Add Component (" + componentName + ")"));
    }

    [[nodiscard]] EditorAction CreateAddComponentToEntityAction(ECS& ecs, const EntityID entityID, const DataTypeID dataTypeID, const std::string& componentName)
    {
        return [&ecs, entityID, dataTypeID, componentName](EditorCommandTracker& commandTracker)
            {
                AddComponentToEntity(ecs, entityID, dataTypeID, componentName, commandTracker);
            };
    }

    static void RemoveComponent(ECS& ecs, const EntityID entityID, const DataTypeID dataTypeID, const DataTypeRegistry& dataTypeRegistry, const Blackboard& blackboard, EditorCommandTracker& commandTracker)
    {
        struct RemoveComponentData final
        {
            std::reference_wrapper<ECS> ecs;
            EntityID entityID;
            DataTypeID componentTypeID = InvalidDataTypeID;
            nlohmann::json oldComponentData;
            std::reference_wrapper<const DataTypeRegistry> dataTypeRegistry;
            Blackboard blackboard;
        };

        nlohmann::json oldComponentData = dataTypeRegistry.SaveDataJSON(dataTypeID, ecs.GetComponent(entityID, dataTypeID.typeIndex), blackboard);

        RemoveComponentData data
        {
            .ecs = ecs,
            .entityID = entityID,
            .componentTypeID = dataTypeID,
            .oldComponentData = std::move(oldComponentData),
            .dataTypeRegistry = dataTypeRegistry,
            .blackboard = blackboard
        };


        auto doCommand = [](const RemoveComponentData& data)
            {
                data.ecs.get().RemoveComponent(data.entityID, data.componentTypeID.typeIndex);
            };

        auto undoCommand = [](const RemoveComponentData& data)
            {
                void* componentPtr = data.ecs.get().AddComponent(data.entityID, data.componentTypeID.typeIndex);

                data.dataTypeRegistry.get().LoadDataJSON(data.componentTypeID, componentPtr, data.oldComponentData, data.blackboard);
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Remove Component"));
    }

    struct ShowEntityAddButtonsParams final
    {
        ECS& ecs;
        std::set<EntityID>& selectedEntityIDs;
        std::vector<EntityID>& rootEntities;
        EntityCompositionAssetID entityCompositionAssetID = InvalidID<EntityCompositionAssetID>();
        EntityCompositionInstantiationManager& entityCompositionInstantiationManager;
        EditorCommandTracker& commandTracker;
        std::string imGuiTag;
        EntityID defaultParent = InvalidEntityID;
        AssetManager& assetManager;
    };

    void ShowEntityAddButtons(const ShowEntityAddButtonsParams& params)
    {
        const std::string addEntityPopup = "Add Scene Object" + params.imGuiTag;

        if (ImGui::Button("Add"))
        {
            ImGui::OpenPopup(addEntityPopup.c_str());
        }

        if (ImGui::BeginPopup(addEntityPopup.c_str()))
        {

            if (ImGui::MenuItem("Add Entity"))
            {
                params.commandTracker.BeginComposite("Create Entity + Select Entity");

                const EntityID createdEntityID = CreateEntity(params.ecs, params.rootEntities, params.defaultParent, params.commandTracker);

                SetEntitySelection(createdEntityID, params.selectedEntityIDs, params.commandTracker);

                if (params.entityCompositionAssetID != InvalidID<EntityCompositionAssetID>())
                {
                    auto s = params.entityCompositionInstantiationManager.GetInstantiations(params.entityCompositionAssetID);

                    if (s.has_value())
                    {
                        auto getParentComps = [&](this auto& self, const EntityCompositionInstantiation& inst)
                            {
                                std::vector<EntityCompositionAssetID> parentComps;
                                auto getParentCompsInternal = [&](this auto& self, const EntityCompositionInstantiation& inst, std::vector<EntityCompositionAssetID>& comps) -> void
                                    {
                                        if (inst.parentComposition != InvalidAssetID)
                                        {
                                            comps.push_back(inst.parentComposition);

                                            auto parentInsts = params.entityCompositionInstantiationManager.GetInstantiations(inst.parentComposition);

                                            if (parentInsts.has_value())
                                            {
                                                for (const auto& parentInst : parentInsts.value())
                                                {
                                                    self(parentInst, comps);
                                                }
                                            }
                                        }
                                    };

                                getParentCompsInternal(inst, parentComps);

                                return parentComps;
                            };

                        auto instantiations = s.value();

                        for (const auto& inst : instantiations)
                        {
                            std::vector<EntityCompositionAssetID> parentComps = getParentComps(inst);
                            auto compositionPathOpt = params.assetManager.GetPathFromID(parentComps[0]);
                            ASSERT(compositionPathOpt.has_value(), "Failed to get composition path");
                            std::println("EntityID: {}, ECSHandle: {}, ParentComp: {}", inst.rootEntityID.id, inst.ecsHandle.GetID().id, parentComps.empty() ? "null" : compositionPathOpt->GetPath().string());
                        }
                    }
                }

                params.commandTracker.EndComposite();
            }

            if (ImGui::MenuItem("Add Cube"))
            {
                params.commandTracker.BeginComposite("Create Entity + Select Entity");

                const EntityID createdEntityID = CreateEntity(params.ecs, params.rootEntities, params.defaultParent, params.commandTracker);

                AddComponentToEntity(params.ecs, createdEntityID, GetDataTypeID(typeid(MeshComponent)), "Mesh Component", params.commandTracker);

                SetEntitySelection(createdEntityID, params.selectedEntityIDs, params.commandTracker);

                params.commandTracker.EndComposite();
            }

            ImGui::EndPopup();
        }
    }

    static void ReorderInternal(std::vector<EntityID>& entities, const std::size_t oldIndex, const std::size_t newIndex)
    {
        auto first = entities.begin();
        auto from = first + oldIndex;
        auto to = first + newIndex;

        if (oldIndex < newIndex)
        {
            std::rotate(from, from + 1, to + 1);
        }
        else
        {
            std::rotate(to, from, from + 1);
        }
    }

    void ReorderEntity(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, std::size_t newIndex, EditorCommandTracker& commandTracker)
    {
        ASSERT(entityID != InvalidEntityID, "Invalid entity ID");

        struct ReorderEntityData final
        {
            std::reference_wrapper<ECS> ecs;
            EntityID entityID;
            std::reference_wrapper<std::vector<EntityID>> rootEntities;
            std::size_t newIndex = std::numeric_limits<std::size_t>::max();
            std::size_t oldIndex = std::numeric_limits<std::size_t>::max();
        };

        const EntityID parentID = GetParentEntity(ecs, entityID);

        const std::size_t oldIndex = GetEntityIndexInParent(ecs, entityID, rootEntities);

        if (oldIndex < newIndex)
        {
            // Because the entity will be removed from the old index before being inserted at the new index, we need to adjust the new index accordingly
            newIndex -= 1;
        }

        if (oldIndex == newIndex)
        {
            return;
        }

        ReorderEntityData data
        {
            .ecs = ecs,
            .entityID = entityID,
            .rootEntities = rootEntities,
            .newIndex = newIndex,
            .oldIndex = oldIndex
        };

        auto doCommand = [](const ReorderEntityData& data)
            {
                const EntityID parentID = GetParentEntity(data.ecs, data.entityID);
                auto& rootEntities = data.rootEntities;

                if (parentID != InvalidEntityID)
                {
                    TransformHierarchyComponent* parentTransformComponent = data.ecs.get().GetComponent<TransformHierarchyComponent>(parentID);
                    ASSERT(parentTransformComponent != nullptr, "Invalid parent transform component");
                    ReorderInternal(parentTransformComponent->children, data.oldIndex, data.newIndex);
                }
                else
                {
                    ReorderInternal(rootEntities, data.oldIndex, data.newIndex);
                }
            };

        auto undoCommand = [](const ReorderEntityData& data)
            {
                const EntityID parentID = GetParentEntity(data.ecs, data.entityID);
                auto& rootEntities = data.rootEntities;

                if (parentID != InvalidEntityID)
                {
                    TransformHierarchyComponent* parentTransformComponent = data.ecs.get().GetComponent<TransformHierarchyComponent>(parentID);
                    ASSERT(parentTransformComponent != nullptr, "Invalid parent transform component");
                    ReorderInternal(parentTransformComponent->children, data.oldIndex, data.newIndex);
                }
                else
                {
                    ReorderInternal(rootEntities, data.newIndex, data.oldIndex);
                }
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Reorder Entity"));
    }

    void SetParentEntity(ECS& ecs, const EntityID parentID, const EntityID childID, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker, IndexVariant indexVariant = LastIndex{})
    {
        if (!IsEntityChildable(ecs, parentID, childID))
        {
            if (parentID != InvalidEntityID)
            {
                return;
            }
        }

        struct SetParentEntityData final
        {
            std::reference_wrapper<ECS> ecs;
            EntityID parentID;
            EntityID childID;
            EntityID oldParentID;
            std::reference_wrapper<std::vector<EntityID>> rootEntities;
            std::size_t childIndex = 0;
            IndexVariant indexVariant;
        };

        const EntityID oldParent = GetParentEntity(ecs, childID);
        SetParentEntityData data
        {
            .ecs = ecs,
            .parentID = parentID,
            .childID = childID,
            .oldParentID = oldParent,
            .rootEntities = rootEntities,
            .indexVariant = indexVariant
        };

        if (data.oldParentID == data.parentID)
        {
            return;
        }

        if (oldParent == InvalidEntityID)
        {
            auto it = std::ranges::find(rootEntities, childID);
            if (it == end(rootEntities))
            {
                throw std::runtime_error("Child entity not found in root entities");
            }

            data.childIndex = std::ranges::distance(begin(rootEntities), it);
        }
        else
        {
            auto parentTransformComponent = ecs.GetComponent<TransformHierarchyComponent>(oldParent);
            auto it = std::ranges::find(parentTransformComponent->children, childID);
            if (it == end(parentTransformComponent->children))
            {
                throw std::runtime_error("Child entity not found in parent's children");
            }

            data.childIndex = std::ranges::distance(begin(parentTransformComponent->children), it);
        }

        auto doCommand = [](const SetParentEntityData& data)
            {
                SetParentEntity(data.ecs, data.childID, data.parentID, data.indexVariant);

                if (data.oldParentID == InvalidEntityID)
                {
                    data.rootEntities.get().erase(data.rootEntities.get().begin() + data.childIndex);
                }
                else if (data.parentID == InvalidEntityID)
                {
                    AddBasedOnChildIndexVariant(data.rootEntities, data.childID, data.indexVariant);
                }
            };

        auto undoCommand = [](const SetParentEntityData& data)
            {
                SetParentEntity(data.ecs, data.childID, data.oldParentID, Index{ data.childIndex });

                if (data.oldParentID == InvalidEntityID)
                {
                    data.rootEntities.get().insert(data.rootEntities.get().begin() + data.childIndex, data.childID);
                }
                else if (data.parentID == InvalidEntityID)
                {
                    RemoveBasedOnIndexVariant(data.rootEntities, data.indexVariant);
                }
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Add Child Entity"));
    }

    [[nodiscard]] EditorAction CreateSetParentEntityAction(ECS& ecs, const EntityID parentID, const EntityID childID, std::vector<EntityID>& rootEntities)
    {
        return [&ecs, parentID, childID, &rootEntities](EditorCommandTracker& commandTracker)
            {
                SetParentEntity(ecs, parentID, childID, rootEntities, commandTracker);
            };
    }

    void SetEntityWorldTransform(ECS& ecs, const EntityID entityID, const Transform& newTransform, EditorCommandTracker& commandTracker)
    {
        struct SetEntityWorldTransformData final
        {
            std::reference_wrapper<ECS> ecs;
            EntityID entityID;
            Transform newTransform;
            Transform oldTransform;
        };

        const Transform oldTransform = GetEntityWorldTransform(ecs, entityID);

        SetEntityWorldTransformData data
        {
            .ecs = ecs,
            .entityID = entityID,
            .newTransform = newTransform,
            .oldTransform = oldTransform
        };

        auto doCommand = [](const SetEntityWorldTransformData& data)
            {
                SetEntityWorldTransform(data.ecs, data.entityID, data.newTransform);
            };

        auto undoCommand = [](const SetEntityWorldTransformData& data)
            {
                SetEntityWorldTransform(data.ecs, data.entityID, data.oldTransform);
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Set Entity World Transform"));
    }


    [[nodiscard]] void OnEntityDroppedOnEntity(ECS& ecs, const EntityID parentID, const EntityID childID, std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker)
    {
        commandTracker.BeginComposite("Set Parent Entity + Select Entity");
        const Transform childWorldTransform = GetEntityWorldTransform(ecs, childID);
        SetParentEntity(ecs, parentID, childID, rootEntities, commandTracker);
        SetEntitySelection(childID, selectedEntityIDs, commandTracker);
        SetEntityWorldTransform(ecs, childID, childWorldTransform, commandTracker);
        commandTracker.EndComposite();
    }

    [[nodiscard]] EditorAction CreateEntityDroppedOnEntityAction(ECS& ecs, const EntityID parentID, const EntityID childID, std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs)
    {
        return [&ecs, parentID, childID, &rootEntities, &selectedEntityIDs](EditorCommandTracker& commandTracker)
            {
                OnEntityDroppedOnEntity(ecs, parentID, childID, rootEntities, selectedEntityIDs, commandTracker);
            };
    }

    [[nodiscard]] static std::vector<EditorAction> ShowEntityPayload(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs)
    {
        ObjectSource(entityID, "EntityID");

        if (const std::optional<EntityID> childEntityID = ObjectTarget<EntityID>())
        {
            return
            {
                CreateEntityDroppedOnEntityAction(ecs, entityID, childEntityID.value(), rootEntities, selectedEntityIDs)
            };
        }
        return {};
    }

    static ImGuiTreeNodeFlags GetHierarchyTreeNodeFlags(const bool isSelected, const bool isLeaf, const bool shouldBeOpen)
    {
        ImGuiTreeNodeFlags treeNodeFlags = ImGuiTreeNodeFlags_OpenOnArrow;
        treeNodeFlags |= isSelected ? ImGuiTreeNodeFlags_Selected : ImGuiTreeNodeFlags_None;
        treeNodeFlags |= isLeaf ? ImGuiTreeNodeFlags_Leaf : ImGuiTreeNodeFlags_None;
        treeNodeFlags |= shouldBeOpen ? ImGuiTreeNodeFlags_DefaultOpen : ImGuiTreeNodeFlags_None;
        treeNodeFlags |= ImGuiTreeNodeFlags_SpanAvailWidth;
        return treeNodeFlags;
    }

    [[nodiscard]] static std::vector<EditorAction> ShowEntityOptionsPopUp(const std::string& entityOptionsPopUpName, ECS& ecs, const EntityID entityID, std::set<EntityID>& selectedEntities,
        std::vector<EntityID>& rootEntities, const DataTypeRegistry& dataTypeRegistry, const std::string& imGuiTag)
    {
        std::vector<EditorAction> editorActions;
        if (ImGui::BeginPopup(entityOptionsPopUpName.c_str()))
        {

            if (ImGui::MenuItem(("Create Child Entity" + imGuiTag).c_str()))
            {
                editorActions.push_back([&ecs, entityID, &selectedEntities](EditorCommandTracker& commandTracker)
                    {
                        commandTracker.BeginComposite("Create Child Entity Composite");
                        const EntityID newEntityID = CreateChildEntity(ecs, entityID, commandTracker);
                        SetEntitySelection({ newEntityID }, selectedEntities, commandTracker);
                        commandTracker.EndComposite();
                    });
            }

            const std::string removeItem = "Remove" + imGuiTag;
            if (ImGui::MenuItem(removeItem.c_str()))
            {
                editorActions.push_back([&ecs, entityID, &selectedEntities, &rootEntities](EditorCommandTracker& commandTracker)
                    {
                        commandTracker.BeginComposite("Destroy Entity Composite");
                        DestroyEntity(ecs, entityID, rootEntities, commandTracker);
                        ClearEntitySelection(selectedEntities, commandTracker);
                        commandTracker.EndComposite();
                    });
            }

            std::string moveUpString = "Move Up" + imGuiTag;
            const EntityID parentID = GetParentEntity(ecs, entityID);
            ImGui::BeginDisabled(parentID == InvalidEntityID);
            if (ImGui::MenuItem(moveUpString.c_str()))
            {
                const EntityID parentOfParentID = GetParentEntity(ecs, parentID);

                const std::size_t insertionIndex = GetEntityIndexInParent(ecs, parentID, rootEntities);

                editorActions.push_back([&ecs, entityID, parentOfParentID, &rootEntities, insertionIndex](EditorCommandTracker& commandTracker)
                    {
                        SetParentEntity(ecs, parentOfParentID, entityID, rootEntities, commandTracker, Index{ insertionIndex });
                    });
            }
            ImGui::EndDisabled();

            if (ImGui::MenuItem(("Duplicate" + imGuiTag).c_str()))
            {
                editorActions.push_back([&ecs, entityID, &rootEntities, &selectedEntities, &dataTypeRegistry](EditorCommandTracker& commandTracker)
                    {
                        commandTracker.BeginComposite("Duplicate Entity Composite");
                        const Index index = Index{ GetEntityIndexInParent(ecs, entityID, rootEntities) + 1 };
                        const EntityID newEntityID = DuplicateEntityHierarchy(ecs, entityID, rootEntities, index, dataTypeRegistry, commandTracker);
                        SetEntitySelection({ newEntityID }, selectedEntities, commandTracker);
                        commandTracker.EndComposite();
                    });
            }

            ImGui::EndPopup();
        }

        return editorActions;
    }


    static void OnEntityDroppedBetween(ECS& ecs, const EntityID droppedEntityID, const EntityID droppedBeforeEntityID, std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs, const bool droppedAfter, EditorCommandTracker& commandTracker)
    {
        ASSERT(droppedEntityID != InvalidEntityID, "Invalid dropped entity ID");
        ASSERT(droppedBeforeEntityID != InvalidEntityID, "Invalid dropped before entity ID");
        if (droppedEntityID == droppedBeforeEntityID)
        {
            return;
        }

        const std::size_t insertionIndex = GetEntityIndexInParent(ecs, droppedBeforeEntityID, rootEntities);

        const EntityID parentID = GetParentEntity(ecs, droppedBeforeEntityID);
        const EntityID currentParentID = GetParentEntity(ecs, droppedEntityID);

        commandTracker.BeginComposite("Move Entity + Select Entity");
        if (parentID == currentParentID)
        {
            ReorderEntity(ecs, droppedEntityID, rootEntities, insertionIndex + (droppedAfter ? 1 : 0), commandTracker);
        }
        else
        {
            SetParentEntity(ecs, parentID, droppedEntityID, rootEntities, commandTracker, Index{ insertionIndex + (droppedAfter ? 1 : 0) });
        }

        SetEntitySelection(droppedEntityID, selectedEntityIDs, commandTracker);
        commandTracker.EndComposite();
    }

    [[nodiscard]] EditorAction CreateEntityDropAction(ECS& ecs, const EntityID droppedEntityID, const EntityID droppedBeforeEntityID, bool droppedAfter, std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs)
    {
        return [&ecs, &rootEntities, droppedEntityID, droppedBeforeEntityID, &selectedEntityIDs, droppedAfter](EditorCommandTracker& commandTracker)
            {
                OnEntityDroppedBetween(ecs, droppedEntityID, droppedBeforeEntityID, rootEntities, selectedEntityIDs, droppedAfter, commandTracker);
            };
    }

    [[nodiscard]] static std::vector<EditorAction> ShowEntityDropSpaceTarget(ECS& ecs, const EntityID droppedBesideEntityID, const bool droppedAfter, std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs)
    {
        std::vector<EditorAction> editorActions;
        ImGui::PushID(droppedBesideEntityID.id);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{ 0, 0 });
        ImGui::InvisibleButton(std::to_string(droppedBesideEntityID.id).c_str(), ImVec2{ ImGui::GetContentRegionAvail().x, 3 });
        ImGui::PopStyleVar();
        if (std::optional<EntityID> droppedEntityID = ObjectTarget<EntityID>())
        {
            editorActions.push_back(CreateEntityDropAction(ecs, droppedEntityID.value(), droppedBesideEntityID, droppedAfter, rootEntities, selectedEntityIDs));
        }
        ImGui::PopID();

        return editorActions;
    }

    [[nodiscard]] EditorAction CreateSetEntitySelectionAction(const EntityID entityID, std::set<EntityID>& selectedEntityIDs)
    {
        return [entityID, &selectedEntityIDs](EditorCommandTracker& commandTracker)
            {
                SetEntitySelection(entityID, selectedEntityIDs, commandTracker);
            };
    }

    [[nodiscard]] EditorAction CreateAppendEntitySelectionAction(const EntityID entityID, std::set<EntityID>& selectedEntityIDs)
    {
        return [entityID, &selectedEntityIDs](EditorCommandTracker& commandTracker)
            {
                AppendEntitySelection(entityID, selectedEntityIDs, commandTracker);
            };
    }


    template<typename T>
    EntityID FindFirstParentEntityWithComponent(const ECS& ecs, const EntityID childEntityID, const bool includeChild = true)
    {
        ASSERT(childEntityID != InvalidEntityID, "Invalid child entity ID");
        EntityID check = includeChild ? childEntityID : GetParentEntity(ecs, childEntityID);
        while (check != InvalidEntityID)
        {
            if (ecs.HasComponent<T>(check))
            {
                return check;
            }
            check = GetParentEntity(ecs, check);
        }
        return InvalidEntityID;
    }

    [[nodiscard]] static std::vector<EditorAction> ShowEntityChildren(ECS& ecs, const EntityID entityID, std::set<EntityID>& selectedEntityIDs,
        std::vector<EntityID>& rootEntities, const std::span<const EntityID> parentEntities, const std::string& imGuiTag, const std::set<EntityID>& uneditableEntities,
        const DataTypeRegistry& dataTypeRegistry, const std::function<bool(EntityID)>& filter, bool& openedEntityOptionsPopup)
    {
        std::vector<EditorAction> editorActions;
        const bool isSelected = selectedEntityIDs.contains(entityID);
        const bool isLeaf = GetEntityChildren(ecs, entityID).empty();
        const bool shouldBeDefaultOpen = std::ranges::find(parentEntities, entityID) != end(parentEntities);

        const bool isUneditable = uneditableEntities.contains(entityID);
        InsertRange(editorActions, ShowEntityDropSpaceTarget(ecs, entityID, false, rootEntities, selectedEntityIDs));
        ImGui::PushID(entityID.id);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{ 0, 3 });
        const bool isInstantiatedEntityComposition = ecs.HasComponent<EntityCompositionInstantiationComponent>(entityID);
        if (isInstantiatedEntityComposition)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImColor(0.5f, 0.5f, 1.0f).Value);
        }
        const ImGuiTreeNodeFlags treeNodeFlags = GetHierarchyTreeNodeFlags(isSelected, isLeaf, shouldBeDefaultOpen);
        const bool isOpen = ImGui::TreeNodeEx((GetEntityName(ecs, entityID) + " (" + std::to_string(entityID.id) + ")").c_str(), treeNodeFlags);
        if (isInstantiatedEntityComposition)
        {
            ImGui::PopStyleColor();
        }
        ImGui::PopStyleVar();
        ImGui::PopID();

        const bool isLeftClicked = ImGui::IsItemHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Left);
        const bool isRightClicked = ImGui::IsItemHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Right);
        const bool isAppendKeyDown = (ImGui::IsKeyDown(ImGuiMod_Ctrl) || ImGui::IsKeyDown(ImGuiMod_Shift));
        const bool shouldAddToSelection = !isSelected && isAppendKeyDown && isLeftClicked;
        const bool shouldSetEntitySelection = (isLeftClicked && !ImGui::IsItemToggledOpen() && !isAppendKeyDown) || (isRightClicked && !isSelected);
        if (shouldSetEntitySelection)
        {
            editorActions.push_back(CreateSetEntitySelectionAction(entityID, selectedEntityIDs));
        }
        else if (shouldAddToSelection)
        {
            editorActions.push_back(CreateAppendEntitySelectionAction(entityID, selectedEntityIDs));
        }

        if (selectedEntityIDs.contains(entityID) || isRightClicked)
        {
            //ImGui::SetItemDefaultFocus();

            const std::string entityOptionsPopUpName = "Entity Settings" + imGuiTag;
            if (isRightClicked && !isUneditable)
            {
                ImGui::OpenPopup(entityOptionsPopUpName.c_str());
                openedEntityOptionsPopup = true;
            }

            InsertRange(editorActions, ShowEntityOptionsPopUp(entityOptionsPopUpName, ecs, entityID, selectedEntityIDs, rootEntities, dataTypeRegistry, imGuiTag));
        }

        InsertRange(editorActions, ShowEntityPayload(ecs, entityID, rootEntities, selectedEntityIDs));

        if (isOpen)
        {
            auto children = GetEntityChildren(ecs, entityID);
            for (const EntityID childEntityID : children)
            {
                ASSERT(childEntityID != InvalidEntityID, "Invalid child entity ID");
                if (!filter(childEntityID))
                {
                    continue;
                }
                InsertRange(editorActions, ShowEntityChildren(ecs, childEntityID, selectedEntityIDs, rootEntities, parentEntities, imGuiTag, uneditableEntities, dataTypeRegistry, filter, openedEntityOptionsPopup));
            }

            if (!children.empty())
            {
                InsertRange(editorActions, ShowEntityDropSpaceTarget(ecs, children.back(), true, rootEntities, selectedEntityIDs));
            }

            ImGui::TreePop();
        }

        return editorActions;
    }

    struct ShowEntityHierarchyParams final
    {
        ECSHandle ecsHandle;
        std::vector<EntityID>& rootEntities;
        EditorCommandTracker& commandTracker;
        const std::string& imGuiTag;
        std::set<EntityID>& selectedEntityIDs;
        const std::set<EntityID>& uneditableEntities;
        std::string& entitySearchBuffer;
        EntityCompositionAssetID compositionAssetID;
        EntityCompositionInstantiationManager& compositionInstantiations;
        const DataTypeRegistry& dataTypeRegistry;
        AssetManager& assetManager;
    };

    void ShowEntityHierarchy(const ShowEntityHierarchyParams& p)
    {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImColor(0.18f, 0.18f, 0.18f, 0.80f).Value);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImColor(0.12f, 0.12f, 0.12f, 0.0f).Value);
        ImGui::PushStyleColor(ImGuiCol_Border, ImColor(0.12f, 0.12f, 0.12f, 0.0f).Value);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);

        ASSERT(p.ecsHandle.IsValid(), "Invalid ECS handle");
        ECS& ecs = *p.ecsHandle.Get();

        auto filter = [&](const EntityID entityID)
            {
                if (p.entitySearchBuffer.empty())
                {
                    return true;
                }
                auto nameSearch = [&](const EntityID childID)
                    {
                        return CaseInsensitiveContains(GetEntityName(ecs, childID), p.entitySearchBuffer);
                    };
                if (nameSearch(entityID))
                {
                    return true;
                }
                auto allEntityChildren = GetEntityDescendants(ecs, entityID);
                return std::ranges::any_of(allEntityChildren, nameSearch);
            };

        const std::string listBoxName = "" + p.imGuiTag;

        const ImVec2 parentSize = ImGui::GetContentRegionAvail();

        std::vector<EditorAction> editorActions;
        if (ImGui::BeginListBox(listBoxName.c_str(), parentSize))
        {
            std::vector<EntityID> parentEntites;
            if (!p.selectedEntityIDs.empty())
            {
                for (const EntityID selectedEntityID : p.selectedEntityIDs)
                {
                    if (selectedEntityID != InvalidEntityID)
                    {
                        InsertRange(parentEntites, GetEntityAncestors(ecs, selectedEntityID));
                    }
                }
            }

            bool openedEntityOptionsPopup = false;
            for (const EntityID rootEntityID : p.rootEntities)
            {
                if (!filter(rootEntityID))
                {
                    continue;
                }
                InsertRange(editorActions, ShowEntityChildren(
                    ecs,
                    rootEntityID,
                    p.selectedEntityIDs,
                    p.rootEntities,
                    parentEntites,
                    p.imGuiTag,
                    p.uneditableEntities,
                    p.dataTypeRegistry,
                    filter,
                    openedEntityOptionsPopup
                ));
            }

            if (!p.rootEntities.empty())
            {
                InsertRange(editorActions, ShowEntityDropSpaceTarget(ecs, p.rootEntities.back(), true, p.rootEntities, p.selectedEntityIDs));
            }

            const ImVec2 min = ImGui::GetWindowContentRegionMin();
            const ImVec2 max = ImGui::GetWindowContentRegionMax();

            const ImVec2 screenMin = ImGui::GetWindowPos() + min;
            const ImVec2 screenMax = ImGui::GetWindowPos() + max;

            ImGui::SetCursorScreenPos(screenMin);
            ImGui::InvisibleButton("##ListBoxDropRegion", screenMax - screenMin);
            const bool openPopup = ImGui::IsItemHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Right) && !openedEntityOptionsPopup;
            if (auto droppedCompositionAssetID = ObjectTarget<EntityCompositionAssetID>())
            {

                if (p.compositionAssetID != InvalidAssetID)
                {
                    auto compositionAssetOpt = p.assetManager.GetAsset(p.compositionAssetID);
                    ASSERT(compositionAssetOpt.has_value(), "Composition asset not found");
                    EntityComposition& composition = compositionAssetOpt.value().get();

                    InstantiateEntityCompositionAndSelectRoot(
                        p.compositionAssetID,
                        droppedCompositionAssetID.value(),
                        composition.GetRootEntity(),
                        p.compositionInstantiations,
                        p.rootEntities,
                        p.selectedEntityIDs,
                        p.dataTypeRegistry,
                        p.assetManager,
                        p.commandTracker
                    );
                }
                else
                {
                    InstantiateEntityCompositionAndSelectRoot(
                        p.ecsHandle,
                        droppedCompositionAssetID.value(),
                        InvalidEntityID,
                        p.compositionInstantiations,
                        p.rootEntities,
                        p.selectedEntityIDs,
                        p.dataTypeRegistry,
                        p.assetManager,
                        p.commandTracker
                    );
                }
            }

            if (openPopup)
            {
                ImGui::OpenPopup("EntityHierarchyContextMenu");
            }

            bool shouldOpenAddEntityCompositionPopup = false;
            if (ImGui::BeginPopup("EntityHierarchyContextMenu"))
            {
                if (ImGui::MenuItem(("Create Entity" + p.imGuiTag).c_str()))
                {
                    p.commandTracker.BeginComposite("Create Entity + Select Entity");
                    const EntityID createdEntityID = CreateEntity(ecs, p.rootEntities, InvalidEntityID, p.commandTracker);
                    SetEntitySelection(createdEntityID, p.selectedEntityIDs, p.commandTracker);
                    p.commandTracker.EndComposite();
                }

                shouldOpenAddEntityCompositionPopup = ImGui::MenuItem("Add Entity Composition");



                ImGui::EndPopup();

            }

            if (shouldOpenAddEntityCompositionPopup)
            {
                ImGui::OpenPopup("AddEntityCompositionPopup");
            }

            if (ImGui::BeginPopup("AddEntityCompositionPopup"))
            {
                for (const auto& [genericAssetID, asset] : p.assetManager.GetAssets<EntityComposition>().View<EntityComposition>())
                {
                    const std::filesystem::path assetPath = p.assetManager.GetPathFromID(genericAssetID).value().GetPath();
                    if (ImGui::MenuItem(assetPath.string().c_str()))
                    {
                        EntityCompositionAssetID a = ToAssetID<EntityComposition>(genericAssetID);
                        InstantiateEntityCompositionAndSelectRoot(
                            p.ecsHandle,
                            a,
                            InvalidEntityID,
                            p.compositionInstantiations,
                            p.rootEntities,
                            p.selectedEntityIDs,
                            p.dataTypeRegistry,
                            p.assetManager,
                            p.commandTracker
                        );
                        break;
                    }
                }
                ImGui::EndPopup();
            }

            ImGui::EndListBox();
        }

        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
        ImGui::PopStyleColor();
        ImGui::PopStyleColor();


        for (auto& action : editorActions)
        {
            action(p.commandTracker);
        }
    }

    static void ShowEntitySearchBar(std::string& entitySearchString)
    {
        char searchBufferArray[256]{};

        CopyString(searchBufferArray, entitySearchString);
        if (ImGui::InputTextWithHint("##EntitySearch", "Search...", &searchBufferArray[0], sizeof(searchBufferArray)))
        {
            entitySearchString = searchBufferArray;
        }
    }

    void ShowEntityHierarchyWithAddButtons(ECSHandle ecsHandle, std::vector<EntityID>& rootEntities,
        EditorCommandTracker& commandTracker, const std::string& imGuiTag, std::set<EntityID>& selectedEntityIDs, const EntityID defaultParent,
        const std::set<EntityID>& uneditableEntities, std::string& entitySearchBuffer, EntityCompositionAssetID compositionHandle,
        EntityCompositionInstantiationManager& compositionInstantiations, const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager)
    {
        ASSERT(ecsHandle.IsValid(), "Invalid ECS handle");
        ShowEntityAddButtons(ShowEntityAddButtonsParams
            {
                .ecs = *ecsHandle.Get(),
                .selectedEntityIDs = selectedEntityIDs,
                .rootEntities = rootEntities,
                .entityCompositionAssetID = compositionHandle,
                .entityCompositionInstantiationManager = compositionInstantiations,
                .commandTracker = commandTracker,
                .imGuiTag = imGuiTag,
                .defaultParent = defaultParent,
                .assetManager = assetManager,
            }
            );
        ImGui::Separator();
        ShowEntitySearchBar(entitySearchBuffer);
        ImGui::Separator();
        ShowEntityHierarchy(ShowEntityHierarchyParams
            {
                ecsHandle,
                rootEntities,
                commandTracker,
                imGuiTag,
                selectedEntityIDs,
                uneditableEntities,
                entitySearchBuffer,
                compositionHandle,
                compositionInstantiations,
                dataTypeRegistry,
                assetManager
            }
        );
    }

    [[nodiscard]] static EditorAction CreateRemoveComponentAction(ECS& ecs, const EntityID entityID, const DataTypeID dataTypeID, const DataTypeRegistry& dataTypeRegistry, const Blackboard& blackboard)
    {
        return [&ecs, entityID, dataTypeID, &dataTypeRegistry, blackboard](EditorCommandTracker& commandTracker)
            {
                RemoveComponent(ecs, entityID, dataTypeID, dataTypeRegistry, blackboard, commandTracker);
            };
    }

    [[nodiscard]] static std::optional<EntityID> FindEntity(const ECS& ecs, auto&& predicate, const EntityID startEntityID)
    {
        if (std::invoke(predicate, startEntityID))
        {
            return startEntityID;
        }
        for (const EntityID entityID : GetEntityChildren(ecs, startEntityID))
        {
            if (const std::optional<EntityID> foundInChildren = FindEntity(ecs, predicate, entityID))
            {
                return foundInChildren;
            }
        }
        return std::nullopt;
    }

    void HandleEntityIDModification(ECS& instantiationECS, const EntityID entityIDToModify, const void* sourcePtr)
    {
        const EntityID newEntityID = *static_cast<const EntityID*>(sourcePtr);

        std::optional<EntityID> f = FindEntity(instantiationECS, [&instantiationECS, newEntityID](const EntityID entityID)
            {
                auto* compositionComponent = instantiationECS.GetComponent<EntityCompositionInstantiationComponent>(entityID);
                ASSERT(compositionComponent != nullptr, "Invalid entity composition instantiation component");
                return compositionComponent->mappedEntityID == newEntityID;
            }, entityIDToModify);

        ASSERT(f.has_value(), "Failed to find corresponding entity ID");
    }

    void HandleEntityIDVectorModification(ECS& instantiationECS, const EntityID rootEntityID, const PropertyPath& propertyPath, const EntityID correspondingEntityID, const void* sourcePtr,
        DataTypeID componentTypeID, VectorEditOperation vectorOperation, const DataTypeRegistry& dataTypeRegistry
    )
    {
        const std::vector<EntityID> newEntityIDs = *static_cast<const std::vector<EntityID>*>(sourcePtr);

        void* componentPtr = instantiationECS.GetComponent(correspondingEntityID, componentTypeID.typeIndex);
        ASSERT(componentPtr != nullptr, "Invalid component pointer");
        void* destinationPtr = dataTypeRegistry.GetPropertyPathDataPtr(componentPtr, propertyPath);
        std::vector<EntityID>& entityIDVector = *static_cast<std::vector<EntityID>*>(destinationPtr);
        entityIDVector;

        std::visit(Visitor{
                [&](const VectorEditOperations::PushBack&)
                {
                    entityIDVector.push_back(InvalidEntityID);
                },
                [&](const VectorEditOperations::Insert& insert)
                {
                    entityIDVector.insert(entityIDVector.begin() + insert.index, InvalidEntityID);
                },
                [&](const VectorEditOperations::EraseElement& remove)
                {
                    entityIDVector.erase(entityIDVector.begin() + remove.index);
                },
                [&](const VectorEditOperations::Clear&)
                {
                    entityIDVector.clear();
                },
                [&](const auto&)
                {
                    ASSERT(newEntityIDs.size() == entityIDVector.size(), "Entity ID vector size mismatch");

                    for (auto [i, newEntityID] : std::views::enumerate(newEntityIDs))
                    {
                        if (newEntityID == InvalidEntityID)
                        {
                            continue;
                        }
                        std::optional<EntityID> foundCorrespondingEntityID = FindEntity(instantiationECS, [&](const EntityID entityID)
                            {
                                auto* compositionComponent = instantiationECS.GetComponent<EntityCompositionInstantiationComponent>(entityID);
                                ASSERT(compositionComponent != nullptr, "Invalid composition component");
                                return compositionComponent->mappedEntityID == newEntityID;
                            }, rootEntityID);

                        ASSERT(foundCorrespondingEntityID.has_value(), "Corresponding entity ID not found");

                        const EntityID correspondingEntityID2 = foundCorrespondingEntityID.value();

                        entityIDVector[i] = correspondingEntityID2;
                    }
                }
            }, vectorOperation);
    }

    struct HandleEntityCompositionModificationInternalData
    {
        EntityID rootEntityID;
        ECS& instantiationECS;
        EntityID modifiedEntityID;
        DataTypeID modifiedDataTypeID;
        const void* sourcePtr;
        DataTypeID componentTypeID;
        PropertyPath propertyPath;
        std::optional<VectorEditOperation> vectorOperation;
        const DataTypeRegistry& dataTypeRegistry;
    };

    void HandleEntityCompositionModificationInternal(const HandleEntityCompositionModificationInternalData& p)
    {
        ASSERT(p.instantiationECS.GetComponent<EntityCompositionInstantiationComponent>(p.rootEntityID) != nullptr, "Invalid entity composition instantiation component");

        std::optional<EntityID> foundEntityID = FindEntity(p.instantiationECS, [&p](const EntityID entityID)
            {
                auto* compositionComponent = p.instantiationECS.GetComponent<EntityCompositionInstantiationComponent>(entityID);
                ASSERT(compositionComponent != nullptr, "Invalid entity composition instantiation component");
                return compositionComponent->mappedEntityID == p.modifiedEntityID;
            }, p.rootEntityID);

        ASSERT(foundEntityID.has_value(), "Failed to find corresponding entity ID");
        const EntityID correspondingEntityID = foundEntityID.value();

        const EntityCompositionInstantiationComponent* correspondingCompositionComponent = p.instantiationECS.GetComponent<EntityCompositionInstantiationComponent>(correspondingEntityID);
        ASSERT(correspondingCompositionComponent != nullptr, "Invalid entity composition instantiation component");
        if (std::ranges::find_if(correspondingCompositionComponent->overrides, [&](const EntityCompositionOverride& ecOverride) { return ecOverride.path == p.propertyPath; }) != correspondingCompositionComponent->overrides.end())
        {
            // This property has been overridden in this instantiation, so we should not apply the modification
            return;
        }


        if (p.modifiedDataTypeID == GetDataTypeID<EntityID>())
        {
            // Special case for modifying entity ids
            HandleEntityIDModification(p.instantiationECS, correspondingEntityID, p.sourcePtr);
        }
        else if (p.modifiedDataTypeID == GetDataTypeID<std::vector<EntityID>>())
        {
            // Special case for modifying entity ids within a vector
            ASSERT(p.vectorOperation.has_value(), "Invalid vector operation");
            HandleEntityIDVectorModification(p.instantiationECS, p.rootEntityID, p.propertyPath, correspondingEntityID, p.sourcePtr, p.componentTypeID, p.vectorOperation.value(), p.dataTypeRegistry);
        }
        else
        {
            // Get the component pointer for the corresponding entity in the instantiation ECS
            void* componentPtr = p.instantiationECS.GetComponent(correspondingEntityID, p.componentTypeID.typeIndex);
            // Get the pointer to the property path data within the component
            void* destinationPtr = p.dataTypeRegistry.GetPropertyPathDataPtr(componentPtr, p.propertyPath);
            // Copy the data from the source pointer to the destination pointer
            p.dataTypeRegistry.CopyAssignData(p.modifiedDataTypeID, destinationPtr, p.sourcePtr);
        }
    }

    struct HandleEntityCompositionModificationData
    {
        EntityCompositionAssetID entityCompopsitionAssetHandle;
        const EntityCompositionInstantiationManager& entityInstantiations;
        EntityID modifiedEntityID;
        const void* sourcePtr;
        DataTypeID modifiedDataTypeID;
        DataTypeID componentTypeID;
        const PropertyPath& propertyPath;
        std::optional<VectorEditOperation> vectorOperation;
        const DataTypeRegistry& dataTypeRegistry;
    };

    void HandleEntityCompositionModification(const HandleEntityCompositionModificationData& p)
    {
        if (p.entityCompopsitionAssetHandle == InvalidAssetID)
        {
            return;
        }

        auto instantiations = p.entityInstantiations.GetInstantiations(p.entityCompopsitionAssetHandle);
        if (instantiations.has_value())
        {
            for (const auto& [rootEntityID, ecsHandle, instantiatedInAssetHandle] : instantiations.value())
            {
                // Find the instantiation that corresponds to the modified entity
                ECS* instantiationECS = ecsHandle.Get();
                if (instantiationECS == nullptr)
                {
                    // TODO: Handle this case (probably by removing the instantiation from the list)
                    continue;
                }

                HandleEntityCompositionModificationInternal(
                    {
                        .rootEntityID = rootEntityID,
                        .instantiationECS = *instantiationECS,
                        .modifiedEntityID = p.modifiedEntityID,
                        .modifiedDataTypeID = p.modifiedDataTypeID,
                        .sourcePtr = p.sourcePtr,
                        .componentTypeID = p.componentTypeID,
                        .propertyPath = p.propertyPath,
                        .vectorOperation = p.vectorOperation,
                        .dataTypeRegistry = p.dataTypeRegistry
                    });
            }
        }
    }

    void HandleOverrideModification(const EntityID entityID, ECS& ecs, const PropertyPath& modifiedValuePropertyPath)
    {
        EntityCompositionInstantiationComponent* compositionComponent = ecs.GetComponent<EntityCompositionInstantiationComponent>(entityID);
        if (compositionComponent == nullptr)
        {
            return;
        }
        // Handle override logic for components that are part of the entity's composition

        EntityCompositionOverride newOverride;
        newOverride.path = modifiedValuePropertyPath;

        std::vector<EntityCompositionOverride>& overrides = compositionComponent->overrides;
        auto it = std::ranges::find_if(overrides, [&](const EntityCompositionOverride& ecOverride) { return ecOverride.path == modifiedValuePropertyPath; });

        if (it == overrides.end())
        {
            // No existing override for this property path, add a new one
            compositionComponent->overrides.push_back(newOverride);
        }
        else
        {
            // Existing override found, update it
            *it = newOverride;
        }
    }

    static bool AreAnyValuesEqual(const DataTypeRegistry& dataTypeRegistry, const DataTypeID componentTypeID,
        const std::any& value1, const std::any& value2)
    {
        DynamicMemoryArena arena(512);

        auto inplaceConstructFunc = dataTypeRegistry.GetInplaceConstructFunction(componentTypeID);
        auto destructFunc = dataTypeRegistry.GetDestroyFunction(componentTypeID);
        auto copyFunc = dataTypeRegistry.GetCopyAssignFunction(componentTypeID);

        DynamicMemoryArenaHandle handle1 = arena.AllocateUnsafe(
            dataTypeRegistry.GetDataTypeSize(componentTypeID),
            inplaceConstructFunc,
            destructFunc,
            copyFunc,
            componentTypeID.typeIndex
        );
        DynamicMemoryArenaHandle handle2 = arena.AllocateUnsafe(
            dataTypeRegistry.GetDataTypeSize(componentTypeID),
            inplaceConstructFunc,
            destructFunc,
            copyFunc,
            componentTypeID.typeIndex
        );

        dataTypeRegistry.FromAny(componentTypeID, arena.MemoryAt(handle1), value1);
        dataTypeRegistry.FromAny(componentTypeID, arena.MemoryAt(handle2), value2);



        return dataTypeRegistry.EqualsData(componentTypeID, arena.MemoryAt(handle1), arena.MemoryAt(handle2));
    }

    static void SetComponentData(ECS& ecs, const EntityID entityID, const DataTypeID componentType, const std::any& newValue, const std::any& oldValue,
        const DataTypeRegistry& dataTypeRegistry, EditorCommandTracker& commandTracker)
    {
        ASSERT(newValue.has_value(), "Invalid new value");
        ASSERT(oldValue.has_value(), "Invalid old value");

        if (AreAnyValuesEqual(dataTypeRegistry, componentType, newValue, oldValue))
        {
            return;
        }

        struct PasteComponentDataCommandData
        {
            ECS& ecs;
            EntityID entityID;
            DataTypeID componentType;
            std::any newData;
            std::any oldData;
            const DataTypeRegistry& dataTypeRegistry;
            Blackboard blackboard;
        };

        PasteComponentDataCommandData data
        {
            .ecs = ecs,
            .entityID = entityID,
            .componentType = componentType,
            .newData = newValue,
            .oldData = oldValue,
            .dataTypeRegistry = dataTypeRegistry
        };

        auto doCommand = [](const PasteComponentDataCommandData& data)
            {
                void* componentPtr = data.ecs.GetComponent(data.entityID, data.componentType.typeIndex);
                data.dataTypeRegistry.FromAny(data.componentType, componentPtr, data.newData);
            };


        auto undoCommand = [](const PasteComponentDataCommandData& data)
            {
                void* componentPtr = data.ecs.GetComponent(data.entityID, data.componentType.typeIndex);
                data.dataTypeRegistry.FromAny(data.componentType, componentPtr, data.oldData);
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Set Component Data"));
    }


    [[nodiscard]] static EditorAction CreateSetComponentDataAction(ECS& ecs, const EntityID entityID, const DataTypeID componentType, const std::any& newValue, const std::any& oldValue,
        const DataTypeRegistry& dataTypeRegistry)
    {
        return [&ecs, entityID, componentType, newValue, oldValue, &dataTypeRegistry](EditorCommandTracker& commandTracker)
            {
                SetComponentData(ecs, entityID, componentType, newValue, oldValue, dataTypeRegistry, commandTracker);
            };
    }

    struct ShowComponentDataData
    {
        ECS& ecs;
        EntityID entityID;
        DataTypeID componentTypeID;
        void* componentPtr;
        bool& isComponentActive;
        std::any& copiedComponent;
        DataTypeID& reflectionDataType;
        EntityCompositionAssetID entityCompositionAsset;
        EntityCompositionInstantiationManager& entityInstantiations;
        const DataTypeRegistry& dataTypeRegistry;
        const Blackboard& blackboard;
    };

    [[nodiscard]] static std::vector<EditorAction> ShowComponentData(const ShowComponentDataData& p)
    {
        PROFILER_FUNCTION(profiler::colors::Lime400);

        ASSERT(p.componentPtr != nullptr, "Invalid component pointer");
        ImGui::AlignTextToFramePadding();

        const DataType* dataType = p.dataTypeRegistry.Find(p.componentTypeID);
        if (dataType == nullptr)
        {
            return {};
        }

        Blackboard newBlackboard = p.blackboard;
        PropertyPath propertyPath;
        propertyPath.dataTypeID = p.componentTypeID;
        newBlackboard.Insert<Key_CurrentPropertyPath>(propertyPath);

        const std::string& componentName = dataType->prettyName + "##Component";

        const bool isOpen = ImGui::TreeNodeEx(componentName.c_str(), ImGuiTreeNodeFlags_AllowItemOverlap | ImGuiTreeNodeFlags_DefaultOpen);

        ImGui::SameLine(ImGui::GetWindowWidth() - 50);

        if (ImGui::Button("..."))
        {
            ImGui::OpenPopup("Component Options");
        }

        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("More Options");
        }

        if (isOpen)
        {
            PROFILER_BEGIN("View Component Data");

            const ViewAndEditResult viewAndEditResult = p.dataTypeRegistry.ViewAndEditData(p.componentTypeID, p.componentPtr, newBlackboard);
            PROFILER_END();

            p.isComponentActive = viewAndEditResult.isActive;

            if (viewAndEditResult.isEdited)
            {
                HandleEntityCompositionModification(
                    {
                        .entityCompopsitionAssetHandle = p.entityCompositionAsset,
                        .entityInstantiations = p.entityInstantiations,
                        .modifiedEntityID = p.entityID,
                        .sourcePtr = viewAndEditResult.dataPtr,
                        .modifiedDataTypeID = viewAndEditResult.dataTypeID,
                        .componentTypeID = p.componentTypeID,
                        .propertyPath = viewAndEditResult.propertyPath,
                        .vectorOperation = viewAndEditResult.vectorEditOperation,
                        .dataTypeRegistry = p.dataTypeRegistry
                    }
                );

                HandleOverrideModification(
                    p.entityID,
                    p.ecs,
                    viewAndEditResult.propertyPath
                );
            }
        }

        std::vector<EditorAction> actions;
        if (ImGui::BeginPopup("Component Options"))
        {
            ImGui::BeginDisabled(clxstd::has_any_flag(p.ecs.GetRegistry().GetComponentType(p.componentTypeID.typeIndex).traits, eECSComponentTrait::Default | eECSComponentTrait::NoManualAdd));
            if (ImGui::MenuItem("Remove"))
            {
                actions.push_back(CreateRemoveComponentAction(p.ecs, p.entityID, p.componentTypeID, p.dataTypeRegistry, p.blackboard));
            }
            ImGui::EndDisabled();

            if (ImGui::MenuItem("Copy"))
            {
                p.copiedComponent = p.dataTypeRegistry.ToAny(p.componentTypeID, p.componentPtr);
            }

            ImGui::BeginDisabled(!p.copiedComponent.has_value());
            if (ImGui::MenuItem("Paste"))
            {
                const std::any oldValue = p.dataTypeRegistry.ToAny(p.componentTypeID, p.componentPtr);
                actions.push_back(CreateSetComponentDataAction(p.ecs, p.entityID, p.componentTypeID, p.copiedComponent, oldValue, p.dataTypeRegistry));
            }
            ImGui::EndDisabled();

            if (ImGui::MenuItem("Open Reflection Inspector"))
            {
                p.reflectionDataType = p.componentTypeID;
            }

            ImGui::EndPopup();
        }

        if (isOpen)
        {
            ImGui::TreePop();
        }

        ImGui::Separator();

        return actions;
    }

    void SetEntityName(ECS& ecs, const EntityID entityID, const std::string& newName, EditorCommandTracker& commandTracker)
    {
        struct SetNameData final
        {
            std::reference_wrapper<ECS> ecs;
            EntityID entityID;
            std::string newName;
            std::string oldName;
        };

        std::string oldName = GetEntityName(ecs, entityID);

        SetNameData data
        {
            .ecs = ecs,
            .entityID = entityID,
            .newName = newName,
            .oldName = std::move(oldName)
        };

        auto doCommand = [](const SetNameData& data)
            {
                SetEntityName(data.ecs, data.entityID, data.newName);
            };

        auto undoCommand = [](const SetNameData& data)
            {
                SetEntityName(data.ecs, data.entityID, data.oldName);
            };

        commandTracker.ExecuteCommand(EditorCommand(data, doCommand, undoCommand, "Set Entity Name"));
    }

    [[nodiscard]] static EditorAction CreateSetEntityNameAction(ECS& ecs, const EntityID entityID, const std::string& newName)
    {
        return [&ecs, entityID, newName](EditorCommandTracker& commandTracker)
            {
                SetEntityName(ecs, entityID, newName, commandTracker);
            };
    }

    [[nodiscard]] std::optional<EditorAction> ShowEntityName(ECS& ecs, const EntityID selectedEntityID, const InputState& input, const bool canChangeName)
    {
        if (selectedEntityID == InvalidEntityID)
        {
            return std::nullopt;
        }
        NameComponent* nameComponent = ecs.GetComponent<NameComponent>(selectedEntityID);
        ASSERT(nameComponent != nullptr, "Invalid name component");
        std::string& selectedEntityName = nameComponent->name;

        char nameBuffer[256]{};
        CopyString(nameBuffer, selectedEntityName);

        ImGui::PushItemWidth(200);

        ImGui::BeginDisabled(!canChangeName);
        std::optional<EditorAction> setNameAction;
        if (ImGui::InputTextWithHint("Name", "Entity Name", nameBuffer, sizeof(nameBuffer)))
        {
            if (input.IsKeyPressed(eInputKey::Enter))
            {
                setNameAction = CreateSetEntityNameAction(ecs, selectedEntityID, nameBuffer);
            }
        }
        ImGui::EndDisabled();

        ImGui::PopItemWidth();

        ImGui::SameLine(ImGui::GetWindowWidth() - 70);
        ImGui::Text(std::string("ID: " + std::to_string(selectedEntityID.id)).c_str());
        ImGui::Separator();

        return setNameAction;
    }


    /*void ChangeComponentValue(ECS& ecs, ECS& ecsBuffer, const EntityID entityID, const EntityID copyEntityID, EditorCommandTracker& commandTracker)
    {

        struct ChangeComponentValueData final
        {
            std::reference_wrapper<ECS> ecs;
            std::reference_wrapper<ECS> ecsBuffer;
            EntityID entityID;
            EntityID copyEntityID;
        };

        ChangeComponentValueData data
        {
            .ecs = ecs,
            .ecsBuffer = ecsBuffer,
            .entityID = entityID,
            .copyEntityID = copyEntityID
        };

        auto command = [](const ChangeComponentValueData& data)
            {
                SwapEntities(data.ecs, data.ecsBuffer, data.entityID, data.copyEntityID);
            };

        commandTracker.RegisterCommand(EditorCommand(data, command, command, "Change Component Value"));
    }

    [[nodiscard]] static EditorAction CreateChangeComponentValueAction(ECS& ecs, ECS& ecsBuffer, const EntityID entityID, const EntityID copyEntityID)
    {
        return [&ecs, &ecsBuffer, entityID, copyEntityID](EditorCommandTracker& commandTracker)
            {
                ChangeComponentValue(ecs, ecsBuffer, entityID, copyEntityID, commandTracker);
            };
    }*/

    [[nodiscard]] bool ShouldHideComponent(const std::type_index type)
    {
        return (type == typeid(NameComponent)
            || type == typeid(TransformHierarchyComponent))
            || type == typeid(EntityCompositionInstantiationComponent);
    }

    static DataTypeID reflectionDataType = InvalidDataTypeID;

    [[nodiscard]] std::vector<EditorAction> ShowEntityComponents(const ShowEntityComponentsData& data)
    {
        PROFILER_FUNCTION(profiler::colors::Brown400);
        ECS& ecs = data.ecs;
        const EntityID selectedEntityID = data.entityID;
        bool& anyItemActiveLastFrame = data.componentBufferData.anyItemActiveLastFrame;
        std::any& storedComponent = data.componentBufferData.storedComponent;
        //EntityID& copyEntityID = data.copyEntityID;
        std::any& copiedComponent = data.copiedComponent;
        EntityCompositionAssetID entityCompositionAssetID = data.entityCompositionAssetID;
        EntityCompositionInstantiationManager& entityInstantiations = data.entityInstantiations;
        const Blackboard& blackboard = data.blackboard;

        bool anyActiveItem = false;
        std::vector<EditorAction> editorActions;

        DataTypeID changedDataTypeID = InvalidDataTypeID;

        static bool showAllComponents = false;
        for (auto [type, componentPtr] : ecs.ViewEntity(selectedEntityID))
        {
            bool isHiddenComponent = ShouldHideComponent(type);
            if (isHiddenComponent)
            {
                if (showAllComponents)
                {
                    ImGui::BeginDisabled(true);
                }
                else
                {
                    continue;
                }
            }

            // Store the old value of the component in case we need to create a change value action later. 
            std::any oldValue = blackboard.Get<Key_DataTypeRegistry>().ToAny(GetDataTypeID(type), componentPtr);
            bool isComponentActive = false;

            auto showComponentDataActions = ShowComponentData(
                ShowComponentDataData
                {
                    .ecs = ecs,
                    .entityID = selectedEntityID,
                    .componentTypeID = GetDataTypeID(type),
                    .componentPtr = componentPtr,
                    .isComponentActive = isComponentActive,
                    .copiedComponent = copiedComponent,
                    .reflectionDataType = reflectionDataType,
                    .entityCompositionAsset = entityCompositionAssetID,
                    .entityInstantiations = entityInstantiations,
                    .dataTypeRegistry = blackboard.Get<Key_DataTypeRegistry>(),
                    .blackboard = blackboard
                }
            );

            InsertRange(editorActions, std::move(showComponentDataActions));

            if (isHiddenComponent && showAllComponents)
            {
                ImGui::EndDisabled();
            }

            if (isComponentActive)
            {
                anyActiveItem = true;
                changedDataTypeID = GetDataTypeID(type);
            }

            if (isComponentActive && !anyItemActiveLastFrame)
            {
                storedComponent = std::move(oldValue);
            }
        }

        if (!anyActiveItem && anyItemActiveLastFrame)
        {
            ASSERT(storedComponent.has_value(), "Invalid stored component");
            DataTypeID changedComponentTypeID = GetDataTypeID(storedComponent.type());
            ASSERT(changedComponentTypeID != InvalidDataTypeID, "Invalid changed component type ID");
            std::any newValue = blackboard.Get<Key_DataTypeRegistry>().ToAny(changedComponentTypeID, ecs.GetComponent(selectedEntityID, changedComponentTypeID.typeIndex));
            auto action = CreateSetComponentDataAction(
                ecs,
                selectedEntityID,
                changedComponentTypeID,
                std::move(newValue),
                storedComponent,
                blackboard.Get<Key_DataTypeRegistry>()
            );
            editorActions.push_back(std::move(action));

            storedComponent = {};
        }

        anyItemActiveLastFrame = anyActiveItem;

        return editorActions;
    }

    [[nodiscard]] std::optional<EditorAction> ShowEntityAddComponentButtons(ECS& ecs, const EntityID entityID, uint32_t& selectedIndex, std::string& searchString, const DataTypeRegistry& dataTypeRegistry)
    {
        const std::string popupID = "Add Component##" + std::to_string(entityID.id);

        if (ImGui::Button("Add Component"))
        {
            ImGui::OpenPopup(popupID.c_str());
        }

        if (ImGui::BeginPopup(popupID.c_str()) == false)
        {
            selectedIndex = 0;
            return std::nullopt;
        }
        else
        {
            searchString = "";
        }

        char searchBuffer[256]{};

        CopyString(searchBuffer, searchString);

        if (ImGui::InputTextWithHint("Search##Component", "Search", searchBuffer, IM_ARRAYSIZE(searchBuffer), ImGuiInputTextFlags_AutoSelectAll))
        {
            selectedIndex = 0;
            searchString = searchBuffer;
        }

        auto nameMatchesInput = [&searchString](const DataType& dataType)
            {
                return searchString.empty() || CaseInsensitiveContains(dataType.prettyName, searchString);
            };

        auto shouldShowComponent = [&ecs, entityID](const DataType& dataType)
            {
                return dataType.isComponent
                    && !clxstd::has_any_flag(ecs.GetRegistry().GetComponentType(dataType.type).traits, eECSComponentTrait::Default | eECSComponentTrait::NoManualAdd)
                    && !ecs.HasComponent(entityID, dataType.type);
            };


        auto componentDataTypes = dataTypeRegistry.GetDataTypesFiltered(shouldShowComponent)
            | std::views::values
            | std::views::filter(nameMatchesInput)
            | std::ranges::to<std::vector>();

        std::ranges::sort(componentDataTypes, [](const auto& a, const auto& b) { return a.prettyName < b.prettyName; });

        std::optional<EditorAction> addComponentAction;
        uint32_t indexCounter = 0;
        for (const auto& dataType : componentDataTypes)
        {
            const std::string componentNameLabel = dataType.prettyName + "##Component";
            if (ImGui::Selectable(componentNameLabel.c_str(), selectedIndex == indexCounter))
            {
                addComponentAction = CreateAddComponentToEntityAction(ecs, entityID, GetDataTypeID(dataType.type), dataType.prettyName);
                selectedIndex = 0;
                ImGui::CloseCurrentPopup();
            }

            indexCounter++;
        }

        if (!addComponentAction)
        {
            if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
            {
                selectedIndex = (selectedIndex == 0) ? static_cast<uint32_t>(componentDataTypes.size() - 1) : selectedIndex - 1;
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
            {
                selectedIndex = (selectedIndex + 1) % static_cast<uint32_t>(componentDataTypes.size());
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_Enter) && !componentDataTypes.empty())
            {
                const auto& dataType = componentDataTypes[selectedIndex];
                addComponentAction = CreateAddComponentToEntityAction(ecs, entityID, GetDataTypeID(dataType.type), dataType.prettyName);
                selectedIndex = 0;
                ImGui::CloseCurrentPopup();
            }
        }

        ImGui::EndPopup();

        return addComponentAction;
    }

    [[nodiscard]] std::vector<EditorAction> ShowEntityInspector(const ShowEntityInspectorData& p)
    {
        PROFILER_FUNCTION(profiler::colors::Pink200);
        ECS& ecs = p.ecs;
        const EntityID entityID = p.entityID;
        EntityID& copyEntityID = p.copyEntityID;
        std::string& componentSearchString = p.componentSearchString;
        uint32_t& selectedComponentPopupIndex = p.selectedComponentPopupIndex;
        ComponentBufferData& componentBufferData = p.componentBufferData;
        std::any& copiedComponent = p.copiedComponent;
        EntityCompositionAssetID entityCompositionAssetID = p.entityCompositionAssetID;
        const Blackboard& blackboard = p.blackboard;
        if (entityID == InvalidEntityID)
        {
            return {};
        }
        std::vector<EditorAction> editorActions;

        auto showEntityComponentsActions = ShowEntityComponents(ShowEntityComponentsData
            {
                .ecs = ecs,
                .entityID = entityID,
                .componentBufferData = componentBufferData,
                .copyEntityID = copyEntityID,
                .copiedComponent = copiedComponent,
                .entityCompositionAssetID = entityCompositionAssetID,
                .entityInstantiations = blackboard.Get<Key_EntityCompositionInstantiationManager>(),
                .blackboard = blackboard
            });

        InsertRange(editorActions, showEntityComponentsActions);
        if (auto action = ShowEntityAddComponentButtons(ecs, entityID, selectedComponentPopupIndex, componentSearchString, blackboard.Get<Key_DataTypeRegistry>()))
        {
            editorActions.push_back(*action);
        }
        return editorActions;
    }

    void UpdateRootEntities(const ECS& ecs, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker)
    {
        SetDataPtrCommand<std::vector<EntityID>> command;
        command.mNewValue = GetRootEntities(ecs);
        command.mOldValue = rootEntities;
        command.mPtr = &rootEntities;

        commandTracker.ExecuteCommand(EditorCommand(command, "Set Root Entities"));
    }

    EntityID InstantiateEntityComposition(const EntityCompositionAssetID compositionAssetID, const ECSHandle targetECSHandle,
        const EntityCompositionAssetID parentComposition, const EntityID parentID,
        EntityCompositionInstantiationManager& entityInstantiations, const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager)
    {
        const EntityID instantiatedRootEntity = InstantiateEntityComposition(
            compositionAssetID,
            *targetECSHandle.Get(),
            parentID,
            dataTypeRegistry,
            assetManager
        );

        entityInstantiations.Add(compositionAssetID, EntityCompositionInstantiation{ instantiatedRootEntity, targetECSHandle, parentComposition });

        auto compositionAssetOpt = assetManager.GetAsset<EntityComposition>(compositionAssetID);
        ASSERT(compositionAssetOpt.has_value(), "Invalid composition asset");
        EntityComposition& compositionAsset = compositionAssetOpt->get();
        compositionAsset.GetECS().ForEach([&](const EntityID entityID)
            {
                auto* compositionComponent = compositionAsset.GetECS().GetComponent<EntityCompositionInstantiationComponent>(entityID);
                if (compositionComponent != nullptr && compositionComponent)
                {
                    entityInstantiations.Add(compositionComponent->asset, EntityCompositionInstantiation{ entityID, targetECSHandle, parentComposition });
                }
            });

        return instantiatedRootEntity;
    }

    void DeinstantiateEntityComp(const ECSHandle targetECSHandle, const EntityCompositionAssetID compositionAssetID, const EntityID parentID,
        EntityCompositionInstantiationManager& entityInstantiations, const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager)
    {
        targetECSHandle;
        compositionAssetID;
        parentID;
        entityInstantiations;
        dataTypeRegistry;
        assetManager;
    }


    EntityID InstantiateEntityComposition(const ECSHandle targetECSHandle, const EntityCompositionAssetID compositionAsset, const EntityCompositionAssetID parentComposition,
        const EntityID parentID, EntityCompositionInstantiationManager& entityInstantiations, const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker)
    {
        ASSERT(compositionAsset != InvalidAssetID, "Invalid composition asset");
        ASSERT(targetECSHandle.Get() != nullptr, "Invalid target ECS handle");
        auto compositionAssetOpt = assetManager.GetAsset<EntityComposition>(compositionAsset);
        ASSERT(targetECSHandle != compositionAssetOpt->get().GetECSHandle(), "Target ECS handle cannot be the same as the composition asset's ECS handle");

        const auto compositionAssetPathOpt = assetManager.GetPathFromID(compositionAsset);
        ASSERT(compositionAssetPathOpt.has_value(), "Invalid composition asset");
        commandTracker.BeginComposite("Instantiate Entity Composition (" + compositionAssetPathOpt->GetPath().string() + ")");

        const EntityID instantiatedRootEntity = InstantiateEntityComposition(
            compositionAsset,
            targetECSHandle,
            parentComposition,
            parentID,
            entityInstantiations,
            dataTypeRegistry,
            assetManager
        );

        struct InstantiateEntityCompositionData final
        {
            ECSHandle targetECSHandle;
            EntityCompositionAssetID compositionAsset;
            EntityCompositionAssetID parentComposition;
            EntityID parentID;
            std::reference_wrapper<EntityCompositionInstantiationManager> entityInstantiations;
            std::reference_wrapper<const DataTypeRegistry> dataTypeRegistry;
            std::reference_wrapper<AssetManager> assetManager;
        };

        InstantiateEntityCompositionData data
        {
            .targetECSHandle = targetECSHandle,
            .compositionAsset = compositionAsset,
            .parentComposition = parentComposition,
            .parentID = parentID,
            .entityInstantiations = std::ref(entityInstantiations),
            .dataTypeRegistry = std::ref(dataTypeRegistry),
            .assetManager = std::ref(assetManager)
        };

        auto doCommand = [](const InstantiateEntityCompositionData& data)
            {
                InstantiateEntityComposition(data.compositionAsset, data.targetECSHandle, data.parentComposition, data.parentID, 
                    data.entityInstantiations.get(), data.dataTypeRegistry.get(), data.assetManager.get());
            };

        auto undoCommand = [](const InstantiateEntityCompositionData& data)
            {
                DeinstantiateEntityComp(data.targetECSHandle, data.compositionAsset, data.parentID, data.entityInstantiations.get(), data.dataTypeRegistry.get(), data.assetManager.get());
            };

        commandTracker.RegisterCommand(EditorCommand(data, doCommand, undoCommand, "Instantiate Entity Composition Internal: " + std::to_string(data.compositionAsset.id)));

        ECS& targetECS = *targetECSHandle.Get();
        if (parentID == InvalidEntityID)
        {
            UpdateRootEntities(targetECS, rootEntities, commandTracker);
        }

        commandTracker.EndComposite();
        return instantiatedRootEntity;
    }

    bool IsRecursiveInstantiation(ECSHandle ecsHandle, EntityCompositionAssetID assetHandle)
    {
        bool found = false;
        ecsHandle.Get()->ForEach([&](const EntityCompositionInstantiationComponent& compositionComponent)
            {
                if (compositionComponent.asset == assetHandle)
                {
                    found = true;
                }
            });
        return found;
    }

    static void InstantiateEntityCompositionAndSelectRoot(const ECSHandle targetECSHandle, EntityCompositionAssetID toInstantiateAsset, EntityCompositionAssetID parentComposition,
        const EntityID parentID, EntityCompositionInstantiationManager& compositionInstantiations, std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs,
        const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager, EditorCommandTracker& commandTracker)
    {
        auto toInstantiateOpt = assetManager.GetAsset<EntityComposition>(toInstantiateAsset);
        ASSERT(toInstantiateOpt.has_value(), "Invalid to instantiate asset");
        if (targetECSHandle == toInstantiateOpt->get().GetECSHandle())
        {
            return;
        }
        commandTracker.BeginComposite("Instantiate Entity Composition + Select Root");

        const EntityID rootEntity = InstantiateEntityComposition(
            targetECSHandle,
            toInstantiateAsset,
            parentComposition,
            parentID,
            compositionInstantiations,
            dataTypeRegistry,
            assetManager,
            rootEntities,
            commandTracker
        );

        SetEntitySelection({ rootEntity }, selectedEntityIDs, commandTracker);

        commandTracker.EndComposite();
    }


    void InstantiateEntityCompositionAndSelectRoot(const EntityCompositionAssetID targetAsset, EntityCompositionAssetID toInstantiateAsset, const EntityID parentID,
        EntityCompositionInstantiationManager& compositionInstantiations, std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs,
        const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager, EditorCommandTracker& commandTracker)
    {
        auto toInstantiateOpt = assetManager.GetAsset<EntityComposition>(toInstantiateAsset);
        ASSERT(toInstantiateOpt.has_value(), "Invalid to instantiate asset");
        if (IsRecursiveInstantiation(toInstantiateOpt->get().GetECSHandle(), targetAsset))
        {
            return;
        }
        auto targetOpt = assetManager.GetAsset<EntityComposition>(targetAsset);
        ASSERT(targetOpt.has_value(), "Invalid target asset");
        const ECSHandle targetECSHandle = targetOpt->get().GetECSHandle();
        InstantiateEntityCompositionAndSelectRoot(
            targetECSHandle,
            toInstantiateAsset,
            targetAsset,
            parentID,
            compositionInstantiations,
            rootEntities,
            selectedEntityIDs,
            dataTypeRegistry,
            assetManager,
            commandTracker
        );
    }

    void InstantiateEntityCompositionAndSelectRoot(const ECSHandle targetECSHandle, EntityCompositionAssetID toInstantiate, const EntityID parentID,
        EntityCompositionInstantiationManager& compositionInstantiations, std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs,
        const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager, EditorCommandTracker& commandTracker)
    {
        InstantiateEntityCompositionAndSelectRoot(
            targetECSHandle,
            toInstantiate,
            InvalidID<EntityCompositionAssetID>(),
            parentID,
            compositionInstantiations,
            rootEntities,
            selectedEntityIDs,
            dataTypeRegistry,
            assetManager,
            commandTracker
        );
    }

    constexpr ImGuizmo::MODE ToImGuizmoMode(eTransformMode transformMode)
    {
        return transformMode == eTransformMode::Local ? ImGuizmo::MODE::LOCAL : ImGuizmo::MODE::WORLD;
    }

    constexpr ImGuizmo::OPERATION ToImGuizmoOperation(eTransformOperation operation)
    {
        switch (operation)
        {
        case eTransformOperation::None:
            return static_cast<ImGuizmo::OPERATION>(0);
        case eTransformOperation::TranslateX:
            return ImGuizmo::OPERATION::TRANSLATE_X;
        case eTransformOperation::TranslateY:
            return ImGuizmo::OPERATION::TRANSLATE_Y;
        case eTransformOperation::TranslateZ:
            return ImGuizmo::OPERATION::TRANSLATE_Z;
        case eTransformOperation::RotateX:
            return ImGuizmo::OPERATION::ROTATE_X;
        case eTransformOperation::RotateY:
            return ImGuizmo::OPERATION::ROTATE_Y;
        case eTransformOperation::RotateZ:
            return ImGuizmo::OPERATION::ROTATE_Z;
        case eTransformOperation::ScaleX:
            return ImGuizmo::OPERATION::SCALE_X;
        case eTransformOperation::ScaleY:
            return ImGuizmo::OPERATION::SCALE_Y;
        case eTransformOperation::ScaleZ:
            return ImGuizmo::OPERATION::SCALE_Z;
        case eTransformOperation::Translate:
            return ImGuizmo::OPERATION::TRANSLATE;
        case eTransformOperation::Rotate:
            return ImGuizmo::OPERATION::ROTATE;
        case eTransformOperation::Scale:
            return ImGuizmo::OPERATION::SCALE;
        case eTransformOperation::All:
            return static_cast<ImGuizmo::OPERATION>(~0);
        default:
            ASSERT(false, "Invalid transform operation.");
            return static_cast<ImGuizmo::OPERATION>(0);
        }
    }

    std::optional<Transform> ShowImGuizmo(const ShowImGuizmoParams& p)
    {
        const Camera& camera = p.camera;
        Transform transform = p.transform;
        const eTransformMode transformMode = p.transformMode;
        const eTransformOperation transformOperation = p.transformOperation;
        const AABB2i renderRect = p.renderRect;
        const int guizmoID = p.guizmoID;
        const bool useSnap = p.useSnap;
        const float snapValue = p.snapValue;

        ImGuizmo::AllowAxisFlip(false);

        ImGuizmo::SetOrthographic(false);
        ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
        //const Point2f topLeft = Point2f(GetTopLeftCorner(renderRect));
        ImGuizmo::SetRect((float)renderRect.GetMin().x, (float)renderRect.GetMin().y, (float)renderRect.GetExtent().x, (float)renderRect.GetExtent().y);

        const Matrix4x4f viewMatrix = camera.GetViewMatrix();
        const Matrix4x4f projMatrix = camera.GetProjectionMatrix();
        const ImGuizmo::OPERATION guizmoOperation = ToImGuizmoOperation(transformOperation);

        const float snapV = useSnap ? snapValue : 0.f;
        const Vector3f gridSnapValues(snapV, snapV, snapV);

        Matrix4x4f matrix = transform.GetMatrix();

        ImGuizmo::SetID(guizmoID);
        const bool isManipulatingEntityTransform = ImGuizmo::Manipulate(
            viewMatrix.GetDataPtr(),
            projMatrix.GetDataPtr(),
            guizmoOperation,
            ToImGuizmoMode(transformMode),
            matrix.GetDataPtr(),
            nullptr,
            &gridSnapValues.x
        );

        return isManipulatingEntityTransform ? std::optional<Transform>(Transform::FromMatrix(matrix)) : std::nullopt;
    }

    void ShowEntityImGuizmo(const ShowEntityImGuizmoParams& p)
    {
        ECS& ecs = p.ecs;
        const Camera& camera = p.camera;
        const EntityID selectedEntityID = p.entityID;
        const eTransformMode transformMode = p.transformMode;
        const eTransformOperation transformOperation = p.transformOperation;
        const AABB2i renderRect = p.renderRect;
        const int guizmoID = p.guizmoID;
        const bool useSnap = p.useSnap;
        const float snapValue = p.snapValue;
        const bool applyTransformation = p.applyTransformation;
        TransformEntityData& transformEntityData = p.transformEntityData;
        EditorCommandTracker& commandTracker = p.commandTracker;
        if (selectedEntityID == InvalidEntityID)
        {
            return;
        }

        auto result = ShowImGuizmo(
            {
                .camera = camera,
                .transform = GetEntityWorldTransform(ecs, selectedEntityID),
                .transformMode = transformMode,
                .transformOperation = transformOperation,
                .renderRect = renderRect,
                .guizmoID = guizmoID,
                .useSnap = useSnap,
                .snapValue = snapValue
            }
        );

        if (!applyTransformation)
        {
            return;
        }

        const bool isManipulatingEntityTransform = result.has_value();

        const bool isDraggingPreviousFrame = transformEntityData.isDraggingEntity;
        const bool isDraggingCurrentFrame = ImGuizmo::IsUsing();

        TransformComponent* transformComponent = ecs.GetComponent<TransformComponent>(selectedEntityID);
        ASSERT(transformComponent != nullptr, "Selected entity does not have a TransformComponent.");

        if (isDraggingCurrentFrame && !isDraggingPreviousFrame)
        {
            // Start dragging the entity and record the initial transform for undo purposes
            transformEntityData.entityID = selectedEntityID;
            transformEntityData.savedTransform = transformComponent->transform;
        }

        if (isManipulatingEntityTransform)
        {
            const Transform newTransform = result.value();
            const Transform localTransform = GetEntityLocalTransform(ecs, selectedEntityID, newTransform);

            if (clxstd::has_any_flag(transformOperation, eTransformOperation::Translate))
            {
                transformComponent->transform.SetPosition(localTransform.GetPosition());
            }
            else if (clxstd::has_any_flag(transformOperation, eTransformOperation::Rotate))
            {
                transformComponent->transform.SetMatrix(localTransform.GetMatrix());
            }
            else if (clxstd::has_any_flag(transformOperation, eTransformOperation::Scale))
            {
                transformComponent->transform.SetScale(localTransform.GetScale());
            }
        }

        if (isDraggingPreviousFrame && !isDraggingCurrentFrame)
        {
            if (transformEntityData.savedTransform != transformComponent->transform)
            {
                SetEntityTransformCommand setEntityTransformCommand
                {
                    .entityID = selectedEntityID,
                    .ecs = &ecs,
                    .oldTransform = transformEntityData.savedTransform,
                    .newTransform = transformComponent->transform,
                };
                commandTracker.ExecuteCommand(EditorCommand(setEntityTransformCommand, "Set Entity Transform"));
                setEntityTransformCommand = {};
            }
        }

        transformEntityData.isDraggingEntity = isDraggingCurrentFrame;
    }

    void TeleportCameraToEntity(const ECS& ecs, const EntityID entityID, Camera& camera, const bool changeRotation, const float offsetDistance)
    {
        if (entityID == InvalidEntityID)
        {
            return;
        }
        const Point3f entityPos = GetEntityWorldTransform(ecs, entityID).GetPosition();
        const Point3f oldCamPos = camera.GetTransform().GetPosition();
        if (entityPos == oldCamPos)
        {
            return;
        }
        if (changeRotation)
        {
            const UnitVector3f camForward = GetUnitVector(oldCamPos, entityPos);
            const UnitVector3f camRight = Cross(UnitVector3f::Up(), camForward);
            const RotationMatrix3f matrix = RotationMatrix3f::FromXZ(camRight, camForward);
            camera.GetTransform().SetRotation(matrix);
            const Point3f newCamPos = entityPos + (-camForward) * offsetDistance;
            camera.SetPosition(newCamPos);
        }
        else
        {
            const Point3f newCamPos = entityPos + (-camera.GetForward()) * offsetDistance;
            camera.SetPosition(newCamPos);
        }
    }


    void ShowComponentReflectionInspector([[maybe_unused]] DataTypeID dataTypeID, const DataTypeRegistry& dataTypeRegistry)
    {
        const DataType* dataType = dataTypeRegistry.Find(reflectionDataType);
        if (dataType == nullptr)
        {
            return;
        }

        if (ImGui::Begin("Component Reflection Inspector"))
        {

            ImGui::Text("Type: %s", dataType->name.c_str());
            ImGui::Text("Size: %zu bytes", dataType->size);
            ImGui::Text("Alignment: %zu bytes", dataType->alignment);

            auto& members = dataType->memberVariables;

            ImGui::BeginTable("ComponentReflectionInspector", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);

            for (const auto& member : members)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%s", member.name.c_str());
                ImGui::TableSetColumnIndex(1);
                const DataType* memberDataType = dataTypeRegistry.Find(member.dataTypeID);
                ImGui::Text("%s", memberDataType->name.c_str());
                ImGui::TableSetColumnIndex(2);
                auto& offset = std::get<clxstd::byte_offset>(member.memberType);
                ImGui::Text("Offset: %zu bytes", offset.value);
            }

            ImGui::EndTable();
        }

        ImGui::End();

    }

    void ShowEntityCompositionInstantiationInspector(const EntityCompositionInstantiationManager& entityInstantiations, AssetManager& assetManager)
    {
        if (ImGui::Begin("Entity Composition Instantiation Inspector"))
        {
            ImGui::Text("Instantiated Compositions:");
            ImGui::Separator();
            const auto& instantiationMap = entityInstantiations.GetAllInstantiations();
            for (const auto& [assetID, instantiations] : instantiationMap)
            {
                if (assetID == InvalidAssetID)
                {
                    continue;
                }
                const auto assetPathOpt = assetManager.GetPathFromID(assetID);
                ASSERT(assetPathOpt.has_value(), "Asset path not found for asset ID");
                ImGui::Text("Asset: %s", assetPathOpt->GetPath().string().c_str());
                for (const auto& instantiation : instantiations)
                {
                    ImGui::Text("Root Entity ID: %u", instantiation.rootEntityID.id);
                    ImGui::Text("Target ECS Handle: %p", static_cast<void*>(instantiation.ecsHandle.Get()));
                    auto parentCompositionPath = assetManager.GetPathFromID(instantiation.parentComposition);
                    std::string parentCompositionPathStr = parentCompositionPath.has_value() ? parentCompositionPath->GetPath().string() : "None";
                    ImGui::Text("Parent Composition: %s", parentCompositionPathStr.c_str());

                    auto parentCompositionAssetOpt = assetManager.GetAsset<EntityComposition>(instantiation.parentComposition);

                    if (parentCompositionAssetOpt.has_value())
                    {
                        ASSERT(parentCompositionAssetOpt->get().GetECSHandle() == instantiation.ecsHandle, "Parent composition ECS handle does not match instantiation ECS handle");
                    }

                    ImGui::Separator();
                }
                ImGui::Separator();
            }
        }
        ImGui::End();
    }
}