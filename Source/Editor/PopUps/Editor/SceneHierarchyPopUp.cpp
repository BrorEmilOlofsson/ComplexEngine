#include "Editor/Precompiled/EditorPch.hpp"
#include "Editor/PopUps/Editor/SceneHierarchyPopUp.hpp"
#include "Editor/Command/Core/EditorCommandTracker.hpp"
#include "Editor/Functions/ECSEditorFunctions.hpp"
#include "Engine/Scene/SceneManager.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include "Engine/ECSEngine/Utility/ECSUtilityFunctions.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Editor/PopUps/Editor/EntityCompositionPopUp.hpp"

namespace CLX
{
    SceneHierarchyPopUp::SceneHierarchyPopUp(const std::string& aName)
        : PopUp(aName)
    {}

    void ShowSceneActive(SceneManager& sceneManager, const std::string& imGuiTag, const InputState& input, AssetManager& assetManager)
    {
        const std::string sceneInputWithTextButton = "Scene" + imGuiTag;

        auto activeSceneOpt = assetManager.GetAsset(sceneManager.GetActiveSceneID());
        ASSERT(activeSceneOpt.has_value(), "Active scene not found");

        auto assetPathOpt = assetManager.GetPathFromID(sceneManager.GetActiveSceneID());
        ASSERT(assetPathOpt.has_value(), "Asset path not found for active scene");
        const std::filesystem::path& scenePath = assetPathOpt->GetPath();
        char sceneName[256]{};
        std::memset(sceneName, '\0', sizeof(sceneName));
        strncpy_s(sceneName, scenePath.stem().string().c_str(), sizeof(sceneName));
        sceneName[sizeof(sceneName) - 1] = '\0';

        if (ImGui::InputTextWithHint(sceneInputWithTextButton.c_str(), "Name", sceneName, sizeof(sceneName)))
        {
            if (ImGui::IsItemFocused() && input.IsKeyPressed(eInputKey::Enter))
            {
                std::string newSceneName(sceneName);
                //sceneManager.ChangeSceneName(newSceneName);
            }
        }
    }

    static void CheckSelectedEntity(std::set<EntityID>& selectedEntityIDs, const ECS& ecs)
    {
        if (selectedEntityIDs.empty())
        {
            auto entityCollection = ecs.ViewEntities();
            if (!entityCollection.IsEmpty())
            {
                const auto entityView = *entityCollection.begin();
                selectedEntityIDs.insert(entityView.GetEntityID());
            }
        }
    }

    static void CheckCopyInputs(const InputState& input, ECS& ecs, std::set<EntityID>& selectedEntityIDs, ECS& ecsBuffer, EntityID& copiedEntityID,
        std::vector<EntityID>& rootEntities, const DataTypeRegistry& dataTypeRegistry, EditorCommandTracker& commandTracker)
    {
        if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
        {
            return;
        }
        if (input.IsKeyPressed(eInputKey::Delete))
        {
            commandTracker.BeginComposite("Remove Entity + Select Entity");
            DestroyEntityHierarchies(ecs, selectedEntityIDs, rootEntities, commandTracker);

            ClearEntitySelection(selectedEntityIDs, commandTracker);
            commandTracker.EndComposite();
        }
        else if (input.IsKeyHeld(eInputKey::Ctrl) && input.IsKeyPressed(eInputKey::C) && selectedEntityIDs.size() == 1)
        {
            // Fix this to support multiple selected entities and copying entity hierarchies
            const EntityID selectedEntityID = *selectedEntityIDs.begin();
            copiedEntityID = ecs.CopyEntity(selectedEntityID, ecsBuffer);
        }
        else if (input.IsKeyHeld(eInputKey::Ctrl) && input.IsKeyPressed(eInputKey::V))
        {
            if (copiedEntityID != InvalidEntityID)
            {
                commandTracker.BeginComposite("Paste Entity + Select Entity");

                EntityID createdEntityID = PasteEntityHierarchy(ecs, ecsBuffer, copiedEntityID, InvalidEntityID, rootEntities, clxstd::last_index{}, dataTypeRegistry, commandTracker);

                SetEntitySelection(createdEntityID, selectedEntityIDs, commandTracker);
                commandTracker.EndComposite();
            }
        }
        else if (input.IsKeyHeld(eInputKey::Ctrl) && input.IsKeyPressed(eInputKey::D))
        {
            if (selectedEntityIDs.size() == 1)
            {
                const EntityID entityID = *selectedEntityIDs.begin();
                commandTracker.BeginComposite("Duplicate Entity + Select Entity");
                const clxstd::index index = clxstd::index{ GetEntityIndexInParent(ecs, entityID, rootEntities) + 1 };
                const EntityID newEntityID = DuplicateEntityHierarchy(ecs, entityID, rootEntities, index, dataTypeRegistry, commandTracker);
                SetEntitySelection(newEntityID, selectedEntityIDs, commandTracker);
                commandTracker.EndComposite();
            }
        }
    }

    void SceneHierarchyPopUp::UpdateInternal(const Blackboard& blackboard)
    {
        blackboard;
    }

    void SceneHierarchyPopUp::Render(const Blackboard& blackboard)
    {
        PROFILER_FUNCTION(profiler::colors::Olive);
        EditorCommandTracker& commandTracker = blackboard.Get<Key_CommandTracker>();
        SceneManager& sceneManager = blackboard.Get<Key_SceneManager>();
        DataTypeRegistry& dataTypeRegistry = blackboard.Get<Key_DataTypeRegistry>();
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
        auto activeSceneOpt = assetManager.GetAsset(sceneManager.GetActiveSceneID());
        ASSERT(activeSceneOpt.has_value(), "Active scene not found");
        Scene& activeScene = activeSceneOpt.value().get();
        ECSHandle ecsHandle = activeScene.GetECSHandle();
        const InputState& input = blackboard.Get<Key_InputState>();
        ECS& ecsBuffer = blackboard.Get<Key_ECSBuffer>();
        EntityCompositionInstantiationManager& compositionInstantiations = blackboard.Get<Key_EntityCompositionInstantiationManager>();

        CheckSelectedEntity(mSelectedEntityIDs, *ecsHandle.Get());

        if (ImGui::Begin(mImGuiName.c_str(), &IsActive()))
        {
            ShowEntityHierarchyWithAddButtons(
                {
                    ecsHandle,
                    mRootEntities,
                    commandTracker,
                    mImGuiTag,
                    mSelectedEntityIDs,
                    InvalidEntityID,
                    {},
                    mEntitySearchBuffer,
                    clxstd::invalid_id<EntityCompositionAssetID>(),
                    compositionInstantiations,
                    dataTypeRegistry,
                    assetManager
                }
            );
        }

        CheckCopyInputs(
            input,
            *ecsHandle.Get(),
            mSelectedEntityIDs,
            ecsBuffer,
            mCopiedEntityID,
            mRootEntities,
            dataTypeRegistry,
            commandTracker
        );

        ImGui::End();

    }

    void SceneHierarchyPopUp::OnSceneLoaded(Scene& scene)
    {
        mRootEntities = ::CLX::GetRootEntities(scene.GetECS());
        mSelectedEntityIDs.clear();
    }

    void SceneHierarchyPopUp::OnSceneBeginPlay(Scene&)
    {
        mStoredSelectedEntityIDs = mSelectedEntityIDs;
    }

    void SceneHierarchyPopUp::OnSceneEndPlay(Scene&)
    {
        mSelectedEntityIDs = mStoredSelectedEntityIDs;
        mStoredSelectedEntityIDs.clear();
    }

    std::set<EntityID>& SceneHierarchyPopUp::GetSelectedEntityIDs()
    {
        return mSelectedEntityIDs;
    }

    const std::set<EntityID>& SceneHierarchyPopUp::GetSelectedEntityIDs() const
    {
        return mSelectedEntityIDs;
    }

    std::vector<EntityID>& SceneHierarchyPopUp::GetRootEntities()
    {
        return mRootEntities;
    }

    const std::vector<EntityID>& SceneHierarchyPopUp::GetRootEntities() const
    {
        return mRootEntities;
    }
}