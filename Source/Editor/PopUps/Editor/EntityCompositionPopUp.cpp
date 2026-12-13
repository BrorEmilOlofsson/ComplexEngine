#include "Editor/Precompiled/EditorPch.hpp"
#include "EntityCompositionPopUp.hpp"
#include "Editor/Functions/ECSEditorFunctions.hpp"
#include "Engine/ECS/EntityComposition.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include "Editor/Functions/EditorFunctions.hpp"
#include "Editor/EditorSceneSettings.hpp"
#include "Engine/Utility/DebugShapes.hpp"
#include "Engine/OperatingSystem/OperatingSystem.hpp"
#include "Engine/ECSEngine/Utility/ECSUtilityFunctions.hpp"
#include "Engine/ECS/ECSSerializer.hpp"
#include "Engine/Asset/AssetManager.hpp"

namespace CLX
{

    static std::string GetEntityCompositionName(EntityCompositionAssetID entityCompositionAssetID, AssetManager& assetManager)
    {
        ASSERT(entityCompositionAssetID != InvalidAssetID, "Invalid EntityComposition asset ID");
        auto entityCompositionAssetOpt = assetManager.GetAsset<EntityComposition>(entityCompositionAssetID);
        ASSERT(entityCompositionAssetOpt.has_value(), "Failed to get entity composition asset");
        auto filePathOpt = assetManager.GetPathFromID<EntityComposition>(entityCompositionAssetID);
        ASSERT(filePathOpt.has_value(), "Failed to get file path from entity composition asset handle");
        return filePathOpt->GetPath().stem().string();
    }

    static void ShowInspector(std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker,
        EntityCompositionAssetID entityCompositionAssetID, EntityCompositionInstantiationManager& entityInstantiations,
        ComponentBufferData& componentBufferData, EntityID& copyEntityID, uint32_t& selectedComponentPopupIndex,
        std::string& componentSearchBuffer, std::any& copiedComponent, const InputState& input, Blackboard& newBlackboard, AssetManager& assetManager)
    {
        auto entityCompositionAssetOpt = assetManager.GetAsset<EntityComposition>(entityCompositionAssetID);
        ASSERT(entityCompositionAssetOpt.has_value(), "Entity composition asset not found");
        const std::string assetName = GetEntityCompositionName(entityCompositionAssetID, assetManager);
        EntityComposition& entityComposition = entityCompositionAssetOpt.value().get();
        if (ImGui::Begin((assetName + " Inspector").c_str()))
        {
            const EntityID selectedEntityID = selectedEntityIDs.size() == 1 ? *selectedEntityIDs.begin() : InvalidEntityID;
            if (selectedEntityID != InvalidEntityID)
            {
                const Transform transform = GetEntityWorldTransform(entityComposition.GetECS(), selectedEntityID);
                newBlackboard.Insert<Key_ReferenceTransform>(transform);
            }

            const bool canChangeName = entityComposition.GetRootEntity() != selectedEntityID;
            auto entityNameAction = ShowEntityName(entityComposition.GetECS(), selectedEntityID, input, canChangeName);

            auto editorActions = ShowEntityInspector(ShowEntityInspectorData
                {
                    entityComposition.GetECS(),
                    selectedEntityID,
                    componentBufferData,
                    copyEntityID,
                    selectedComponentPopupIndex,
                    componentSearchBuffer,
                    copiedComponent,
                    entityCompositionAssetID,
                    entityInstantiations,
                    newBlackboard
                }
            );

            if (entityNameAction)
            {
                entityNameAction.value()(commandTracker);
            }
            for (auto& action : editorActions)
            {
                action(commandTracker);
            }
        }
        ImGui::End();
    }

    EntityCompositionPopUp::EntityCompositionPopUp(EntityCompositionAssetID assetID, AssetManager& assetManager, RenderContext&& renderContext)
        : mRenderContext(std::move(renderContext))
    {
        SetCompositionAssetID(assetID, assetManager);
        sGuizmoIDCounter++;
        mGuizmoID = sGuizmoIDCounter;
    }

    EntityCompositionPopUp::EntityCompositionPopUp(RenderContext&& renderContext)
        : mRenderContext(std::move(renderContext))
    {
        sGuizmoIDCounter++;
        mGuizmoID = sGuizmoIDCounter;
    }

    void EntityCompositionPopUp::Update(const Blackboard& blackboard)
    {
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
        mIsOpen = ImGui::Begin(GetEntityCompositionName(mEntityCompositionAssetID, assetManager).c_str());
        ImGuiUtility::CheckForWindowFocus();
        mIsWindowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
        const AABB2i renderRect = GetImGuiRenderRect();
        ImGui::End();

        const bool hasValidEntityComposition = mEntityCompositionAssetID != InvalidAssetID;

        Blackboard newBlackboard = blackboard;
        newBlackboard.Insert<Key_CurrentCamera>(mCamera);
        newBlackboard.Insert<Key_CurrentRenderState>(mRenderState);
        const InputState& input = blackboard.Get<Key_InputState>();
        EditorCommandTracker& commandTracker = blackboard.Get<Key_CommandTracker>();
        OperatingSystem& os = blackboard.Get<Key_OperatingSystem>();

        if (hasValidEntityComposition)
        {
            auto entityCompositionAssetOpt = assetManager.GetAsset(mEntityCompositionAssetID);
            ASSERT(entityCompositionAssetOpt.has_value(), "Entity composition asset not found");

            entityCompositionAssetOpt->get().GetECS().EditorUpdate(newBlackboard);
        }

        if (mIsOpen)
        {
            if (mIsWindowFocused)
            {
                FreeFlyCameraSettings& cameraSettings = blackboard.Get<Key_FreeFlyCameraSettings>();
                const float deltaTime = blackboard.Get<Key_DeltaTime>();
                WindowView window = blackboard.Get<Key_WindowView>();
                UpdateEditorCamera(mCamera, cameraSettings, deltaTime, window, input, os);
            }

            constexpr Spheref drawSphere = Spheref::FromCenterAndRadius(Point3f(0, 0, 10), Radiusf(5.f));
            mRenderState.GetRenderList().AddSphere(DrawSphere{ drawSphere, Colors::Salmon }, true);

            if (blackboard.Get<Key_EditorSceneSettings>().showGrid)
            {
                const PrimitiveGrid3 grid
                {
                    .minPos = Point3f::Zero(),
                    .gridSize = Dimension3u(50, 0, 50),
                    .cellSize = Dimension3f(10, 0, 10),
                    .offset = Vector3f(250.f, 0.f, 250.f),
                };
                RenderGrid3(grid, Colors::Gray, mRenderState.GetRenderList());
            }

            mRenderState.SetRenderRect(renderRect);
            if (renderRect.get_extent().y == 0.f)
            {

            }
            else
            {
                mCamera.SetResolution(GetDimension(renderRect));
            }


            if (input.IsKeyReleased(eInputKey::LMB) && !mTransformEntityData.isDraggingEntity)
            {
                const Point2i mouseScreenPosition = os.GetCursorScreenPosition();

                if (IsInsideRenderRect(mouseScreenPosition, renderRect))
                {
                    const Point2i mappedPos = MapToRenderRect(mouseScreenPosition, renderRect);

                    const uint32_t id = mRenderContext.GetObjectIDAt(mappedPos);

                    const EntityID entityID{ id };
                    if (entityID != InvalidEntityID)
                    {
                        SetEntitySelection(entityID, mSelectedEntityIDs, commandTracker);
                    }
                }
            }

            mRenderState.SetCamera(mCamera);
        }
    }

    void EntityCompositionPopUp::Render(const Blackboard& blackboard)
    {
        EditorCommandTracker& commandTracker = blackboard.Get<Key_CommandTracker>();
        const WindowView windowView = blackboard.Get<Key_WindowView>();
        //OperatingSystem& os = blackboard.Get<Key_OperatingSystem>();
        const DataTypeRegistry& dataTypeRegistry = blackboard.Get<Key_DataTypeRegistry>();
        EditorSceneSettings& editorSceneSettings = blackboard.Get<Key_EditorSceneSettings>();
        const InputState& input = blackboard.Get<Key_InputState>();
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
        EntityCompositionInstantiationManager& compositionInstantiations = blackboard.Get<Key_EntityCompositionInstantiationManager>();
        std::any& copiedComponent = blackboard.Get<Key_CurrentCopiedComponent>();

        const bool hasValidEntityComposition = mEntityCompositionAssetID != InvalidAssetID;

        Blackboard newBlackboard = blackboard;
        newBlackboard.Insert<Key_CurrentCamera>(mCamera);
        newBlackboard.Insert<Key_CurrentRenderState>(mRenderState);

        if (hasValidEntityComposition)
        {
            auto entityCompositionAssetOpt = assetManager.GetAsset(mEntityCompositionAssetID);
            ASSERT(entityCompositionAssetOpt.has_value(), "Entity composition asset not found");
            newBlackboard.Insert<Key_CurrentECS>(entityCompositionAssetOpt->get().GetECS());
        }


        if (mIsOpen)
        {
            if (hasValidEntityComposition)
            {
                auto entityCompositionAssetOpt = assetManager.GetAsset(mEntityCompositionAssetID);
                ASSERT(entityCompositionAssetOpt.has_value(), "Entity composition asset not found");
                entityCompositionAssetOpt->get().GetECS().Render(newBlackboard);
                blackboard.Get<Key_GraphicsFoundation>().Render(mRenderState, mRenderContext);
            }
        }

        if (ImGui::Begin((GetEntityCompositionName(mEntityCompositionAssetID, assetManager) + " Hierarchy").c_str()))
        {

            if (hasValidEntityComposition)
            {
                if (ImGui::Button("Save"))
                {
                    SaveEntityCompositionAsset(mEntityCompositionAssetID, assetManager, blackboard);
                }
                auto entityCompositionAssetOpt = assetManager.GetAsset(mEntityCompositionAssetID);
                ASSERT(entityCompositionAssetOpt.has_value(), "Entity composition asset not found");
                ShowEntityHierarchyWithAddButtons(
                    {
                        entityCompositionAssetOpt->get().GetECSHandle(),
                        mRootEntities,
                        commandTracker,
                        std::string("##") + GetEntityCompositionName(mEntityCompositionAssetID, assetManager) + "EntityComposition",
                        mSelectedEntityIDs,
                        entityCompositionAssetOpt->get().GetRootEntity(),
                        { entityCompositionAssetOpt->get().GetRootEntity() },
                        mEntitySearchBuffer,
                        mEntityCompositionAssetID,
                        compositionInstantiations,
                        dataTypeRegistry,
                        assetManager
                    }
                );
            }
        }

        ImGui::End();

        ShowInspector(
            mSelectedEntityIDs,
            commandTracker,
            mEntityCompositionAssetID,
            compositionInstantiations,
            mComponentBufferData,
            mCopyEntityID,
            mSelectedComponentPopupIndex,
            mComponentSearchBuffer,
            copiedComponent,
            input,
            newBlackboard,
            assetManager
        );

        if (ImGui::Begin(GetEntityCompositionName(mEntityCompositionAssetID, assetManager).c_str()))
        {
            if (hasValidEntityComposition)
            {

                const AABB2i renderRect = RenderImage(mRenderContext.GetOutputSRV());

                //mRenderState.SetRenderRect(renderRect);*/

                if (mSelectedEntityIDs.size() == 1)
                {
                    const EntityID selectedEntityID = *mSelectedEntityIDs.begin();
                    auto  entityCompositionAssetOpt = assetManager.GetAsset(mEntityCompositionAssetID);
                    ASSERT(entityCompositionAssetOpt.has_value(), "Entity composition asset not found");
                    ShowEntityImGuizmo(
                        {
                            .ecs = entityCompositionAssetOpt->get().GetECS(),
                            .entityID = selectedEntityID,
                            .transformMode = editorSceneSettings.transformMode,
                            .transformOperation = editorSceneSettings.transformOperation,
                            .camera = mCamera,
                            .renderRect = renderRect,
                            .useSnap = editorSceneSettings.useSnap,
                            .snapValue = editorSceneSettings.snapValue,
                            .guizmoID = mGuizmoID,
                            .applyTransformation = mIsWindowFocused,
                            .transformEntityData = mTransformEntityData,
                            .commandTracker = commandTracker
                        }
                    );
                }

                ShowSceneSettingsPopUp(editorSceneSettings);
            }
        }

        ImGui::End();
        mRenderState.Reset();
    }


    void EntityCompositionPopUp::SetCompositionAssetID(EntityCompositionAssetID assetID, AssetManager& assetManager)
    {
        if (assetID == InvalidAssetID)
        {
            return;
        }
        if (assetID == mEntityCompositionAssetID)
        {
            return;
        }
        auto entityCompositionAssetOpt = assetManager.GetAsset(assetID);
        ASSERT(entityCompositionAssetOpt.has_value(), "Entity composition asset not found");
        mEntityCompositionAssetID = assetID;
        mRootEntities = GetRootEntities(entityCompositionAssetOpt->get().GetECS());
        mSelectedEntityIDs = { mRootEntities.front() };
    }

}