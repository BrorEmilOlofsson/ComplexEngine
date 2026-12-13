#include "Editor/Precompiled/EditorPch.hpp"
#include "Editor/PopUps/Editor/SceneInspectorPopUp.hpp"
#include "Editor/Command/Core/EditorCommandTracker.hpp"
#include "Engine/ECS/ECS.hpp"
#include "Editor/PopUps/Editor/SceneHierarchyPopUp.hpp"
#include "Editor/Functions/ECSEditorFunctions.hpp"
#include "Engine/ECSEngine/Utility/ECSUtilityFunctions.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include "Engine/Scene/SceneManager.hpp"
#include "Engine/Asset/AssetManager.hpp"

namespace CLX
{

    struct ShowInspectorParams
    {
        SceneManager& sceneManager;
        Camera& camera;
        const InputState& input;
        EditorCommandTracker& commandTracker;
        const Blackboard& blackboard;
        const std::string& imguiName;
        bool& isWindowActive;
        const std::set<EntityID>& selectedEntityIDs;
        ComponentBufferData& componentBufferData;
        EntityID& copyEntityID;
        uint32_t& selectedComponentPopupIndex;
        std::string& componentSearchString;
        std::any& copiedComponent;
        EntityCompositionInstantiationManager& entityCompositionInstantiations;
        std::function<void(EntityID)>& onEntitySelected;
        AssetManager& assetManager;
    };

    static void ShowInspector(const ShowInspectorParams& p)
    {
        if (ImGui::Begin(p.imguiName.c_str(), &p.isWindowActive))
        {
            const EntityID selectedEntityID = p.selectedEntityIDs.size() == 1 ? *p.selectedEntityIDs.begin() : InvalidEntityID;
            if (selectedEntityID == InvalidEntityID)
            {
                ImGui::End();
                return;
            }

            auto activeSceneAssetOpt = p.assetManager.GetAsset(p.sceneManager.GetActiveSceneID());
            ASSERT(activeSceneAssetOpt.has_value(), "Active scene asset not found");
            Scene& activeScene = activeSceneAssetOpt.value().get();
            ECS& ecs = activeScene.GetECS();

            auto entityNameAction = ShowEntityName(ecs, selectedEntityID, p.input, true);

            const Transform worldTransform = GetEntityWorldTransform(ecs, selectedEntityID);

            Blackboard newBlackboard = p.blackboard;
            newBlackboard.Insert<Key_CurrentCamera>(p.camera);
            newBlackboard.Insert<Key_SceneRenderState>(activeScene.GetRenderState());
            newBlackboard.Insert<Key_ReferenceTransform>(worldTransform);
            newBlackboard.Insert<Key_OnEntitySelected>(p.onEntitySelected);
            newBlackboard.Insert<Key_CurrentECS>(ecs);
            auto editorActions = ShowEntityInspector(ShowEntityInspectorData
                {
                    ecs,
                    selectedEntityID,
                    p.componentBufferData,
                    p.copyEntityID,
                    p.selectedComponentPopupIndex,
                    p.componentSearchString,
                    p.copiedComponent,
                    clxstd::invalid_id<EntityCompositionAssetID>(),
                    p.entityCompositionInstantiations,
                    newBlackboard
                }
            );

            if (entityNameAction)
            {
                entityNameAction.value()(p.commandTracker);
            }
            for (auto& action : editorActions)
            {
                action(p.commandTracker);
            }
        }

        ImGui::End();
    }

    SceneInspectorPopUp::SceneInspectorPopUp(const std::string& name, SceneHierarchyPopUp* sceneHierarchyPopUp, Camera* sceneCamera)
        : PopUp(name)
        , mHierarchyPopUp(sceneHierarchyPopUp)
        , mSceneCamera(sceneCamera)
    {}

    void SceneInspectorPopUp::Render(const Blackboard& blackboard)
    {
        PROFILER_FUNCTION(profiler::colors::Wheat);
        EditorCommandTracker& commandTracker = blackboard.Get<Key_CommandTracker>();
        SceneManager& sceneManager = blackboard.Get<Key_SceneManager>();
        const InputState& input = blackboard.Get<Key_InputState>();
        EntityCompositionInstantiationManager& entityCompositionInstantiations = blackboard.Get<Key_EntityCompositionInstantiationManager>();
        std::any& copiedComponent = blackboard.Get<Key_CurrentCopiedComponent>();
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();

        ShowInspector(ShowInspectorParams
            {
                sceneManager,
                *mSceneCamera,
                input,
                commandTracker,
                blackboard,
                mImGuiName,
                mIsActive,
                mHierarchyPopUp->GetSelectedEntityIDs(),
                mComponentBufferData,
                mCopyEntityID,
                mSelectedComponentPopupIndex,
                mComponentSearchBuffer,
                copiedComponent,
                entityCompositionInstantiations,
                mEntitySelectedCallback,
                assetManager
            }
        );
    }
}
