#pragma once
#include <string>
#include <set>
#include <functional>
#include <optional>
#include <any>
#include <cstdint>

#include "Engine/CLXSTL/fixed_string.hpp"
#include "Engine/CLXSTL/index_variant.hpp"

#include "Engine/ECS/EntityID.hpp"
#include "Engine/Utility/Blackboard.hpp"
#include "Engine/ECS/ECSHandle.hpp"
#include "Engine/Math/TransformMode.hpp"
#include "Engine/Math/TransformOperation.hpp"
#include "Editor/Utility/TransformEntityData.hpp"
#include "Editor/Utility/ComponentBufferData.hpp"
#include "Engine/Math/Shapes/AABB2.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"

namespace CLX
{

	class Camera;
	class ECS;
	class InputState;
	class EditorCommandTracker;
	class AssetManager;
    class EntityCompositionInstantiationManager;

	using EditorAction = std::function<void(EditorCommandTracker&)>;

	std::size_t GetEntityIndexInParent(const ECS& ecs, const EntityID entityID, const std::vector<EntityID>& rootEntities);

	EntityID CreateEntity(ECS& ecs, std::vector<EntityID>& rootEntities, const EntityID parentID, EditorCommandTracker& commandTracker);
	void DestroyEntity(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker);
    void DestroyEntities(ECS& ecs, const std::set<EntityID>& entityIDs, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker);
	void DestroyEntityHierarchy(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker);
    void DestroyEntityHierarchies(ECS& ecs, const std::set<EntityID>& entityIDs, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker);

	EntityID PasteEntityHierarchy(ECS& ecs, const ECS& sourceECS, const EntityID entityID, const EntityID targetParentID, std::vector<EntityID>& rootEntities, clxstd::index_variant childIndex, const class DataTypeRegistry& dataTypeRegistry, EditorCommandTracker& commandTracker);
    EntityID DuplicateEntityHierarchy(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, clxstd::index_variant childIndex, const class DataTypeRegistry& dataTypeRegistry, EditorCommandTracker& commandTracker);

	void SetEntitySelection(const std::set<EntityID>& entityID, std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker);
	void SetEntitySelection(EntityID entityID, std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker);
    void ClearEntitySelection(std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker);

	void ReorderEntity(ECS& ecs, const EntityID entityID, std::vector<EntityID>& rootEntities, const std::size_t newIndex, EditorCommandTracker& commandTracker);
	void SetParentEntity(ECS& ecs, const EntityID parentID, const EntityID childID, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker, clxstd::index_variant childIndex);

	void UpdateRootEntities(const ECS& ecs, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker);

	void ShowEntityAddButtons(ECS& ecs, EntityID& selectedEntityID, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker, const std::string& imGuiTag, EntityID defaultParentID);

	void ShowEntityHierarchy(ECS& ecs, std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker, const std::string& imGuiTag,
		EntityID& selectedEntityID, const std::set<EntityID>& uneditableEntities, std::string& entitySearchBuffer);

    struct ShowEntityHierarchyWithAddButtonsParams final
    {
		ECSHandle ecsHandle;
        std::vector<EntityID>& rootEntities;
        EditorCommandTracker& commandTracker;
        const std::string& imGuiTag;
        std::set<EntityID>& selectedEntityIDs;
        EntityID defaultParentID;
        const std::set<EntityID>& uneditableEntities;
        clxstd::fixed_string_64& entitySearchBuffer;
        EntityCompositionAssetID compositionHandle;
        EntityCompositionInstantiationManager& compositionInstantiations;
        const class DataTypeRegistry& dataTypeRegistry;
        AssetManager& assetManager;
    };
	void ShowEntityHierarchyWithAddButtons(const ShowEntityHierarchyWithAddButtonsParams& params);
	
	[[nodiscard]] std::optional<EditorAction> ShowEntityName(ECS& ecs, const EntityID selectedEntityID, const InputState& input, bool canChangeName);

	struct ShowEntityComponentsData final
	{
		ECS& ecs;
		EntityID entityID;
		ComponentBufferData& componentBufferData;
		EntityID& copyEntityID;
		std::any& copiedComponent;
		EntityCompositionAssetID entityCompositionAssetID;
		EntityCompositionInstantiationManager& entityInstantiations;
        const Blackboard& blackboard;
	};

	[[nodiscard]] std::vector<EditorAction> ShowEntityComponents(const ShowEntityComponentsData& data);
	[[nodiscard]] std::optional<EditorAction> ShowEntityAddComponentButtons(ECS& ecs, EntityID entityID, uint32_t& selectedIndex, std::string& searchBuffer, 
		const class DataTypeRegistry& dataTypeRegistry);


	struct ShowEntityInspectorData final
	{
		ECS& ecs;
		EntityID entityID;
		ComponentBufferData& componentBufferData;
		EntityID& copyEntityID;
        uint32_t& selectedComponentPopupIndex;
        std::string& componentSearchString;
        std::any& copiedComponent;
		EntityCompositionAssetID entityCompositionAssetID;
        EntityCompositionInstantiationManager& entityInstantiations;
        const Blackboard& blackboard;
	};

	[[nodiscard]] std::vector<EditorAction> ShowEntityInspector(const ShowEntityInspectorData& data);
	// Returns root entity of instantiated entity composition
	EntityID InstantiateEntityComposition(ECSHandle targetECSHandle, EntityCompositionAssetID compositionAsset, EntityCompositionAssetID parentComposition,
		EntityID parentID, EntityCompositionInstantiationManager& entityInstantiations, const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager,
		std::vector<EntityID>& rootEntities, EditorCommandTracker& commandTracker);

	void InstantiateEntityCompositionAndSelectRoot(EntityCompositionAssetID target, EntityCompositionAssetID toInstantiate, EntityID parentID,
		EntityCompositionInstantiationManager& entityInstantiations, std::vector<EntityID>& rootEntities,
		std::set<EntityID>& selectedEntityIDs, const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager, EditorCommandTracker& commandTracker);


	void InstantiateEntityCompositionAndSelectRoot(ECSHandle ecsHandle, EntityCompositionAssetID toInstantiate, EntityID parentID,
		EntityCompositionInstantiationManager& entityInstantiations, std::vector<EntityID>& rootEntities,
		std::set<EntityID>& selectedEntityIDs, const DataTypeRegistry& dataTypeRegistry, AssetManager& assetManager, EditorCommandTracker& commandTracker);

	struct ShowImGuizmoParams final
	{
        const Camera& camera;
        Transform transform;
        eTransformMode transformMode;
        eTransformOperation transformOperation;
        AABB2i renderRect;
        int guizmoID;
        bool useSnap;
        float snapValue;
	};
	[[nodiscard]] std::optional<Transform> ShowImGuizmo(const ShowImGuizmoParams& p);

    struct ShowEntityImGuizmoParams final
    {
        ECS& ecs;
        EntityID entityID;
        eTransformMode transformMode;
        eTransformOperation transformOperation;
        const Camera& camera;
        AABB2i renderRect;
        bool useSnap;
        float snapValue;
        int guizmoID;
        bool applyTransformation;
        TransformEntityData& transformEntityData;
        EditorCommandTracker& commandTracker;
    };
	void ShowEntityImGuizmo(const ShowEntityImGuizmoParams& p);

	void TeleportCameraToEntity(const ECS& ecs, EntityID entityID, Camera& camera, bool changeRotation = true, const float offsetDistance = 5.f);

	void ShowComponentReflectionInspector(DataTypeID dataTypeID, const DataTypeRegistry& dataTypeRegistry);

	void ShowEntityCompositionInstantiationInspector(const EntityCompositionInstantiationManager& entityInstantiations, AssetManager& assetManager);
}