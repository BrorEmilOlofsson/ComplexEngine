#include "Editor/Precompiled/EditorPch.hpp"
#include "Editor/PopUps/Editor/SceneWindowPopUp.hpp"
#include "Editor/Functions/ECSEditorFunctions.hpp"
#include "Editor/Editor.hpp"
#include "Editor/Functions/EditorFunctions.hpp"
#include "Engine/Utility/AssetPath.hpp"
#include "Engine/Navmesh/NavmeshLoader.hpp"
#include "Engine/Scene/SceneManager.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include "Engine/OperatingSystem/OperatingSystem.hpp"
#include "Editor/EditorSceneSettings.hpp"
#include "Engine/Utility/DebugShapes.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Editor/Functions/NavmeshEditor.hpp"
#include "Engine/Math/RotationMath.hpp"
#include <External/AwsomeFontIcons/IconFontDefines.h>

namespace CLX
{

    static void ShowSceneData(SceneManager& sceneManager, AssetManager& assetManager)
    {
        if (ImGui::Begin("Scene Data"))
        {
            auto activeSceneOpt = assetManager.GetAsset(sceneManager.GetActiveSceneID());
            ASSERT(activeSceneOpt.has_value(), "Failed to render scene data! No active scene found.");
            Scene& activeScene = activeSceneOpt.value().get();

            Navmesh& navmesh = activeScene.GetNavmesh();

            ImGui::Text("Drag Navmesh Here");
            if (auto objAsset = ObjectTarget<AssetPath_OBJ>())
            {
                const std::filesystem::path navmeshPath = std::filesystem::path(objAsset->Value().View());
                navmesh = Navmesh(NavmeshLoader::LoadMesh(navmeshPath));
                activeScene.SetNavmeshPath(navmeshPath);
            }

            SceneSettings& sceneSettings = sceneManager.GetSceneSettings();
            NavmeshRenderSettings& navmeshRenderSettings = sceneSettings.navmeshRenderSettings;

            if (ImGui::Button("Toggle Navmesh Render"))
            {
                const bool newRenderState = !navmeshRenderSettings.renderLines;
                navmeshRenderSettings.renderLines = newRenderState;
                navmeshRenderSettings.renderNodeIndices = newRenderState;
                navmeshRenderSettings.renderVertexIndices = newRenderState;
                navmeshRenderSettings.renderNodeGrid = newRenderState;
            }
            ImGui::Checkbox("Render Navmesh Lines", &navmeshRenderSettings.renderLines);
            ImGui::Checkbox("Render Navmesh Node Indices", &navmeshRenderSettings.renderNodeIndices);
            ImGui::Checkbox("Render Navmesh Vertex Indices", &navmeshRenderSettings.renderVertexIndices);
            ImGui::Checkbox("Render Node Grid", &navmeshRenderSettings.renderNodeGrid);
        }
        ImGui::End();
    }

    static void RenderOrientationCube(Camera& camera)
    {
        Matrix4x4f view = camera.GetViewMatrix();

        constexpr float cubeSize = 64.0f;

        const ImVec2 windowPos = ImGui::GetWindowPos();
        const ImVec2 windowSize = ImGui::GetWindowSize();

        const ImVec2 cubePos = ImVec2(
            windowPos.x + windowSize.x - cubeSize - 10.0f,
            windowPos.y + windowSize.y - cubeSize - 10.0f
        );

        ImGuizmo::ViewManipulate(view.GetDataPtr(), 16, cubePos, ImVec2(cubeSize, cubeSize), 0);
    }

    void StartOrEndPlay(const bool startPlaying, Editor& editor, SceneManager& sceneManager, AssetManager& assetManager)
    {
        if (startPlaying)
        {
            sceneManager.BeginPlay();
            auto activeSceneOpt = assetManager.GetAsset(sceneManager.GetActiveSceneID());
            ASSERT(activeSceneOpt.has_value(), "Failed to start play mode! No active scene found.");
            Scene& activeScene = activeSceneOpt.value().get();
            editor.OnSceneBeginPlay(activeScene);
        }
        else
        {
            auto activeSceneOpt = assetManager.GetAsset(sceneManager.GetActiveSceneID());
            ASSERT(activeSceneOpt.has_value(), "Failed to start play mode! No active scene found.");
            Scene& activeScene = activeSceneOpt.value().get();
            editor.OnSceneEndPlay(activeScene);
            sceneManager.EndPlay();
        }
    }

    static void RenderPlayButton(Editor& editor, SceneManager& sceneManager, AssetManager& assetManager)
    {
        ImGuiStyleManager& imguiStyleManager = editor.GetImGuiStyleManager();
        if (ImGui::BeginMainMenuBar())
        {
            const float distanceFromStart = ImGui::GetWindowWidth() - ImGui::GetContentRegionAvail().x;

            ImGui::Dummy(ImVec2(-distanceFromStart + ImGui::GetWindowWidth() * 0.5f - 38.0f, 0));

            const bool isPlaying = sceneManager.IsPlaying();
            const char* playIcon = isPlaying ? ICON_FA_PAUSE : ICON_FA_PLAY;

            if (isPlaying)
            {
                imguiStyleManager.SetEditorMode(eImGuiEditorMode::Playing);
            }
            else
            {
                imguiStyleManager.SetEditorMode(eImGuiEditorMode::Default);
            }

            if (isPlaying)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImColor(1.0f, 0.0f, 0.0f, 1.0f).Value);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImColor(0.6f, 0.0f, 0.0f, 1.0f).Value);
            }

            if (ImGui::Button(playIcon))
            {
                const bool startPlaying = !isPlaying;

                StartOrEndPlay(startPlaying, editor, sceneManager, assetManager);
            }

            if (isPlaying)
            {
                ImGui::PopStyleColor(2);
            }

            ImGui::EndMainMenuBar();
        }
    }

    static void CheckForEntityCompositionDrops(ECSHandle ecsHandle, AssetManager& assetManager, EntityCompositionInstantiationManager& entityInstantiations,
        std::vector<EntityID>& rootEntities, std::set<EntityID>& selectedEntityIDs,
        const DataTypeRegistry& dataTypeRegistry, EditorCommandTracker& commandTracker)
    {
        if (auto entityCompositionAssetIDOpt = ObjectTarget<EntityCompositionAssetID>())
        {
            EntityCompositionAssetID entityCompositionAssetID = entityCompositionAssetIDOpt.value();
            ASSERT(entityCompositionAssetID != InvalidAssetID, "Invalid EntityComposition asset ID");

            InstantiateEntityCompositionAndSelectRoot(
                ecsHandle,
                entityCompositionAssetID,
                InvalidEntityID,
                entityInstantiations,
                rootEntities,
                selectedEntityIDs,
                dataTypeRegistry,
                assetManager,
                commandTracker
            );
        }
    }

    static void UpdateTransformOperation(const bool isCursorVisible, const InputState& input, eTransformOperation& transformOperation)
    {
        if (isCursorVisible && !input.IsKeyHeld(eInputKey::Ctrl))
        {
            if (input.IsKeyPressed(eInputKey::E))
            {
                transformOperation = eTransformOperation::Translate;
            }
            else if (input.IsKeyPressed(eInputKey::R))
            {
                transformOperation = eTransformOperation::Rotate;
            }
            else if (input.IsKeyPressed(eInputKey::T))
            {
                transformOperation = eTransformOperation::Scale;
            }
        }
    }

    static void UpdateEntitySceneClickSelection(const InputState& input, const OperatingSystem& os, const AABB2i& renderRect, RenderContext& renderContext, std::set<EntityID>& selectedEntityIDs, EditorCommandTracker& commandTracker, const TransformEntityData& transformEntityData)
    {
        if (input.IsKeyReleased(eInputKey::LMB) && !transformEntityData.isDraggingEntity)
        {
            const Point2i mouseScreenPos = os.GetCursorScreenPosition();

            if (IsInsideRenderRect(mouseScreenPos, renderRect))
            {
                const Point2i mappedPos = MapToRenderRect(mouseScreenPos, renderRect);

                const uint32_t id = renderContext.GetObjectIDAt(mappedPos);

                const EntityID entityID{ id };
                if (entityID != InvalidEntityID)
                {
                    SetEntitySelection(entityID, selectedEntityIDs, commandTracker);
                }
            }
        }
    }

    SceneWindowPopUp::SceneWindowPopUp()
        : mHierarchyPopUp("Hierarchy")
        , mInspectorPopUp("Inspector", &mHierarchyPopUp, &mEditorCamera)
    {
        mEditorCamera.SetRotation(ToRotationMatrix(Rotatorf(Degreesf(25), Degreesf(0), Degreesf(0))));
        mEditorCamera.SetPosition(Point3f(1, 9, -12));
    }

    void SceneWindowPopUp::UpdateInternal(const Blackboard& blackboard)
    {
        const bool isOpen = ImGui::Begin(WindowName, nullptr, ImGuiWindowFlags_NoScrollbar);

        ImGuiUtility::CheckForWindowFocus();

        const bool isFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
        AABB2i renderRect = GetImGuiRenderRect();
        if (renderRect.get_extent().x == 0 || renderRect.get_extent().y == 0)
        {
            renderRect = AABB2i::from_default_and_extent(Vector2u(100, 100));
        }


        SceneManager& sceneManager = blackboard.Get<Key_SceneManager>();
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
        auto activeSceneOpt = assetManager.GetAsset(sceneManager.GetActiveSceneID());
        ASSERT(activeSceneOpt.has_value(), "Active scene not found");
        Scene& activeScene = activeSceneOpt->get();
        RenderState& sceneRenderState = activeScene.GetRenderState();
        RenderContext& sceneRenderContext = activeScene.GetRenderContext();

        EditorSceneSettings& editorSceneSettings = blackboard.Get<Key_EditorSceneSettings>();
        const bool isPlaying = blackboard.Get<Key_IsPlaying>();

        EditorCommandTracker& commandTracker = blackboard.Get<Key_CommandTracker>();

        ImGui::End();

        const WindowView windowView = blackboard.Get<Key_WindowView>();
        FreeFlyCameraSettings& cameraSettings = blackboard.Get<Key_FreeFlyCameraSettings>();
        const float deltaTime = blackboard.Get<Key_DeltaTime>();
        const InputState& input = blackboard.Get<Key_InputState>();
        OperatingSystem& os = blackboard.Get<Key_OperatingSystem>();
        Editor& editor = blackboard.Get<Key_Editor>();


        if (isPlaying)
        {
            if (isOpen && isFocused)
            {
                if (input.IsKeyPressed(eInputKey::C))
                {
                    if (!mUseEditorCameraWhenPlaying)
                    {
                        if (sceneRenderState.GetCamera().has_value())
                        {
                            mInGameCamera = sceneRenderState.GetCamera().value();
                        }
                        else
                        {
                            mInGameCamera = mEditorCamera;
                        }
                    }

                    mUseEditorCameraWhenPlaying = !mUseEditorCameraWhenPlaying;
                }

                if (input.IsKeyPressed(eInputKey::Esc))
                {
                    StartOrEndPlay(false, editor, sceneManager, assetManager);
                }
            }

            if (mUseEditorCameraWhenPlaying)
            {
                if (isOpen && isFocused)
                {
                    UpdateEditorCamera(mInGameCamera, cameraSettings, deltaTime, windowView, input, os);
                }
                sceneRenderState.SetCamera(mInGameCamera);
            }

            return;
        }
        else
        {
            mUseEditorCameraWhenPlaying = false;
        }

        UpdateTransformOperation(os.IsCursorVisible(), input, editorSceneSettings.transformOperation);

        if (isOpen)
        {
            if (isFocused)
            {
                UpdateEditorCamera(mEditorCamera, cameraSettings, deltaTime, windowView, input, os);
            }

            if (editorSceneSettings.showGrid)
            {
                const PrimitiveGrid3 grid
                {
                    .minPos = Point3f::Zero(),
                    .gridSize = Dimension3u(100, 0, 100),
                    .cellSize = Dimension3f(10, 0, 10),
                    .offset = Vector3f(250.f, 0.f, 250.f),
                };
                RenderGrid3(grid, Colors::Gray, sceneRenderState.GetRenderList());
            }

            sceneRenderState.SetRenderRect(renderRect);
            mEditorCamera.SetResolution(GetDimension(renderRect));

            UpdateEntitySceneClickSelection(input, os, renderRect, sceneRenderContext, mHierarchyPopUp.GetSelectedEntityIDs(), commandTracker, mTransformEntityData);

            if (input.IsKeyPressed(eInputKey::F) && isFocused && !isPlaying)
            {
                if (mHierarchyPopUp.GetSelectedEntityIDs().size() == 1)
                {
                    const EntityID entityID = *mHierarchyPopUp.GetSelectedEntityIDs().begin();

                    auto activeSceneOpt2 = assetManager.GetAsset(sceneManager.GetActiveSceneID());
                    ASSERT(activeSceneOpt2.has_value(), "Active scene not found");
                    TeleportCameraToEntity(activeSceneOpt2->get().GetECS(), entityID, mEditorCamera, false);
                }
            }
        }

        sceneRenderState.SetCamera(mEditorCamera);

        ShowComponentReflectionInspector(InvalidDataTypeID, blackboard.Get<Key_DataTypeRegistry>());
        ShowEntityCompositionInstantiationInspector(blackboard.Get<Key_EntityCompositionInstantiationManager>(), blackboard.Get<Key_AssetManager>());
    }

    RenderState testRenderState;
    std::unique_ptr<RenderContext> testRenderContext = nullptr;

    void TestOrthographicCamera(GraphicsFoundation& gfx, RenderState& sceneRenderState, Camera& testCamera)
    {
        if (testRenderContext == nullptr)
        {
            RenderContext ctx = gfx.CreateRenderContext(ToDimension2(sceneRenderState.GetRenderRect()->get_extent()));
            testRenderContext = std::make_unique<RenderContext>(std::move(ctx));
        }

        testRenderState.Reset();
        testRenderState.SetRenderList(sceneRenderState.GetRenderList());
        static float halfSize = 10.f;
        static float nearPlane = 0.1f;
        static float farPlane = 100.f;
        testCamera.SetOrthographicProjection(halfSize, nearPlane, farPlane);
        testRenderState.SetCamera(testCamera);
        testCamera.SetPosition(Point3f(0, 10, -20));

        if (ImGui::Begin("Test Render State"))
        {
            ImGui::SliderFloat("Half Size", &halfSize, 1.f, 100.f);
            ImGui::SliderFloat("Near Plane", &nearPlane, 0.1f, 10.f);
            ImGui::SliderFloat("Far Plane", &farPlane, 10.f, 200.f);
            AABB2i r = RenderImage(testRenderContext->GetOutputSRV());

            testRenderState.SetRenderRect(r);

            if (r.get_extent() != Vector2u::Zero())
            {
                gfx.Render(testRenderState, *testRenderContext);
            }
        }

        ImGui::End();

    }

    void SceneWindowPopUp::Render(const Blackboard& blackboard)
    {
        PROFILER_FUNCTION(profiler::colors::Yellow900);

        SceneManager& sceneManager = blackboard.Get<Key_SceneManager>();
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
        auto activeSceneOpt = assetManager.GetAsset(sceneManager.GetActiveSceneID());
        ASSERT(activeSceneOpt.has_value(), "Failed to render scene window! No active scene found.");
        Scene& activeScene = activeSceneOpt.value().get();
        Blackboard newBlackboard = blackboard;
        newBlackboard.Insert<Key_CurrentRenderState>(activeScene.GetRenderState());
        EditorCommandTracker& commandTracker = blackboard.Get<Key_CommandTracker>();
        EditorSceneSettings& editorSceneSettings = blackboard.Get<Key_EditorSceneSettings>();
        const DataTypeRegistry& dataTypeRegistry = blackboard.Get<Key_DataTypeRegistry>();
        EntityCompositionInstantiationManager& compositionInstantiations = blackboard.Get<Key_EntityCompositionInstantiationManager>();

        const WindowView windowView = blackboard.Get<Key_WindowView>();
        void* const sceneTextureID = activeScene.GetRenderContext().GetOutputSRV();
        RenderState& sceneRenderState = activeScene.GetRenderState();
        RenderContext& sceneRenderContext = activeScene.GetRenderContext();
        mHierarchyPopUp.Render(newBlackboard);
        mInspectorPopUp.Render(newBlackboard);

        TestOrthographicCamera(blackboard.Get<Key_GraphicsFoundation>(), sceneRenderState, mTestCamera);

        const bool isPlaying = blackboard.Get<Key_IsPlaying>();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 3));

        if (ImGui::Begin(WindowName, nullptr, ImGuiWindowFlags_NoScrollbar))
        {
            const bool isWindowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

            RenderOrientationCube(mEditorCamera);

            const AABB2i renderRect = RenderImage(sceneTextureID);
            //assert(renderRect == sceneRenderState.GetRenderRect().value());

            CheckForEntityCompositionDrops(
                activeScene.GetECSHandle(),
                assetManager,
                compositionInstantiations,
                mHierarchyPopUp.GetRootEntities(),
                mHierarchyPopUp.GetSelectedEntityIDs(),
                dataTypeRegistry,
                commandTracker
            );

            const bool showNavmeshEditor = editorSceneSettings.showNavmeshEditor;
            if (mHierarchyPopUp.GetSelectedEntityIDs().size() == 1 && !isPlaying && !showNavmeshEditor)
            {
                ShowEntityImGuizmo(
                    {
                        .ecs = activeScene.GetECS(),
                        .entityID = *mHierarchyPopUp.GetSelectedEntityIDs().begin(),
                        .transformMode = editorSceneSettings.transformMode,
                        .transformOperation = editorSceneSettings.transformOperation,
                        .camera = mEditorCamera,
                        .renderRect = sceneRenderState.GetRenderRect().value(),
                        .useSnap = editorSceneSettings.useSnap,
                        .snapValue = editorSceneSettings.snapValue,
                        .guizmoID = mGuizmoID,
                        .applyTransformation = isWindowFocused,
                        .transformEntityData = mTransformEntityData,
                        .commandTracker = commandTracker
                    }
                );
            }

            //const bool showNavmeshEditor = editorSceneSettings.showNavmeshEditor;
            if (!isPlaying && showNavmeshEditor)
            {
                //ImGui::Begin(WindowName);
                static NavmeshEditorData navmeshEditorData;
                ShowNavmeshEditor(activeScene, mEditorCamera, sceneRenderState.GetRenderRect().value(), blackboard.Get<Key_InputState>(), navmeshEditorData, commandTracker);
                //ImGui::End();
            }

            ImGui::PopStyleVar();
            ImGui::PopStyleVar();
            ShowSceneSettingsPopUp(editorSceneSettings);

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 3));
        }

        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::PopStyleVar();

        if (ImGui::Begin("Deferred Render Targets"))
        {

            // Actual size of render target
            ImVec2 size = ToImVec2(sceneRenderState.GetRenderRect()->get_extent());
            const ImVec2 available = ImGui::GetContentRegionAvail();
            constexpr int columns = 3;
            float m = (available.x / columns) / size.x;
            size *= m;
            auto srvs = sceneRenderContext.GetGBufferSRVs();

            assert(srvs.size() == 5);

            constexpr const char* srvNames[5] = { "Albedo", "Normal", "Material", "Position", "ObjectID" };

            ImGui::Columns(columns);
            for (std::size_t i = 0; i < srvs.size(); i++)
            {
                ImGui::Text("RT: %s", srvNames[i]);
                ImGui::Image(srvs[i], size);
                ImGui::NextColumn();
            }

            ImGui::Columns(1);

        }

        ImGui::End();


        if (ImGui::Begin("Scene", nullptr, ImGuiWindowFlags_NoScrollbar))
        {
            RenderPlayButton(blackboard.Get<Key_Editor>(), sceneManager, assetManager);
        }

        ImGui::End();

        ShowSceneData(sceneManager, assetManager);
    }

    void SceneWindowPopUp::OnSceneLoaded(Scene& scene)
    {
        mHierarchyPopUp.OnSceneLoaded(scene);
    }

    void SceneWindowPopUp::OnSceneBeginPlay(Scene& scene)
    {
        mHierarchyPopUp.OnSceneBeginPlay(scene);
    }

    void SceneWindowPopUp::OnSceneEndPlay(Scene& scene)
    {
        mHierarchyPopUp.OnSceneEndPlay(scene);
    }
}
