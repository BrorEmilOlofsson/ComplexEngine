#include "Editor/Precompiled/EditorPch.hpp"
#include "Editor/PopUps/Editor/AssetBrowserPopUp.hpp"
#include "Editor/Core/Tabs/MenuTabWindow.hpp"
#include "Editor/EditorWindows/EditorWindowManager.hpp"
#include "Engine/Utility/Win/WinConsole.hpp"
#include "Editor/FlyScript/NodeScriptingWindow.hpp"
#include "Engine/Utility/File/FileUtility.hpp"
#include "Engine/Utility/AssetPath.hpp"
#include "Engine/Scene/SceneManager.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include "Engine/Graphics/Texture/Texture.hpp"
#include "Engine/Utility/Algorithm.hpp"
#include "Engine/ECS/EntityComposition.hpp"
#include "Engine/ECS/ECSSerializer.hpp"
#include "Engine/Graphics/GraphicsConstants.hpp"
#include "Engine/OperatingSystem/OperatingSystem.hpp"
#include "Engine/OperatingSystem/WindowView.hpp"

namespace CLX
{

    static void* GetSRVFromIconType(const eIconType iconType, AssetManager& assetManager)
    {
        auto assetOpt = assetManager.GetAsset<Texture>(GetAssetPath(iconType));
        ASSERT(assetOpt.has_value(), "Failed to get texture asset handle");
        return assetOpt.value().get().GetShaderResourceView();
    }

    static void* GetSRVFromFileExtension(const std::filesystem::path& extension, const std::filesystem::path& path, AssetManager& assetManager)
    {
        const std::optional<eIconType> iconType = ToIconType(extension.string());

        if (iconType)
        {
            return GetSRVFromIconType(*iconType, assetManager);
        }

        if (extension == ".dds")
        {
            auto textureOpt = assetManager.GetAsset<Texture>(AssetPath::FromPath(path));
            ASSERT(textureOpt.has_value(), "Failed to get texture asset handle");
            Texture& texture = textureOpt.value().get();

            if (texture.GetSlot() != TextureSlots::CubeMap)
            {
                return texture.GetShaderResourceView();
            }
            else
            {
                return GetSRVFromIconType(eIconType::CubeMap, assetManager);
            }
        }

        return GetSRVFromIconType(eIconType::Unknown, assetManager);
    }

    static void OnAssetClicked(const std::filesystem::path& path, std::filesystem::path& currentDirectory,
        NodeScriptingWindow& nodeScriptingWindow, MenuTabWindow& nodeScriptParentTab, MenuItemPopUp& nodeScriptButton,
        SceneManager& sceneManager, AssetManager& assetManager, EditorWindowManager& windowManager, GraphicsFoundation& graphics, WindowView mainWindowView, const ImTextureID textureID)
    {
        const std::wstring extension = path.extension().wstring();
        if (std::filesystem::is_directory(path))
        {
            currentDirectory = path;
            return;
        }
        else if (textureID == GetSRVFromIconType(eIconType::Scene, assetManager))
        {
            auto sceneAssetID = assetManager.GetAssetID<Scene>(AssetPath::FromPath(path));
            if (sceneAssetID != InvalidAssetID)
            {
                sceneManager.ChangeScene(sceneAssetID);
            }
        }
        else if (extension == L".fly")
        {
            if (nodeScriptingWindow.OpenClassByName(path.stem().string()))
            {
                nodeScriptParentTab.ActivateWindow(&nodeScriptButton, true);
            }
        }
        else if (extension == AssetExtensions::EntityComposition)
        {
            EntityCompositionAssetID entityCompositionAssetID = assetManager.GetAssetID<EntityComposition>(AssetPath::FromPath(path));
            if (entityCompositionAssetID != InvalidAssetID)
            {
                windowManager.CreateWindow(entityCompositionAssetID, assetManager, graphics.CreateRenderContext(mainWindowView.GetClientSize()));
            }
        }
    }

    static void DeleteAsset(const std::filesystem::path& path, AssetManager& assetManager)
    {
        path;
        assetManager;
        throw std::runtime_error("DeleteAsset function is not implemented yet. Deleting assets is not supported in this version of the engine.");
        //assetManager.RemoveAsset(path);

        //if (std::filesystem::remove(path))
        //{
        //    Console::Print("Removed ", ConsoleTextColor::White, false);
        //    Console::Print(path.string(), ConsoleTextColor::Green, true);
        //}
    }

    static void RenameAsset(const std::filesystem::path& path, const std::string& newName, AssetManager& assetManager)
    {
        if (path.empty())
        {
            return;
        }

        if (newName.empty())
        {
            return;
        }

        assetManager.RenameAsset(AssetPath::FromPath(path), AssetPath::FromPath(newName));
    }

    EntityComposition CreateEntityComposition(ECSManager& ecsManager, const ECSRegistry& ecsRegistry, EntitySerializationIDGenerator& entityIDGenerator, clxstd::fixed_string_64 name)
    {
        ECSID ecsID = ecsManager.CreateECS(ecsRegistry, entityIDGenerator);
        EntityComposition entityComposition(ECSOwningHandle(ecsManager, ecsID));
        NameComponent* nameComponent = entityComposition.GetECS().GetComponent<NameComponent>(entityComposition.GetRootEntity());
        ASSERT(nameComponent, "Invalid name component");
        nameComponent->name = name;
        return entityComposition;
    }

    static void ShowAssetCreationPopUp(const std::filesystem::path& directoryPath, bool& canOpenPopUp, AssetManager& assetManager,
        const Blackboard& blackboard, const ECSRegistry& ecsRegistry, ECSManager& ecsManager, EntitySerializationIDGenerator& entityIDGenerator)
    {
        static constexpr const char* CreateAssetMenuPopupName = "CreateAssetMenu";
        static constexpr const char* CreateEntityCompositionAssetName = "CreateEntityCompositionAsset";

        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && ImGui::IsWindowHovered() && canOpenPopUp)
        {
            ImGui::OpenPopup(CreateAssetMenuPopupName);
        }

        bool hasOpened = false;

        if (ImGui::BeginPopup(CreateAssetMenuPopupName))
        {

            if (ImGui::BeginMainMenuBar())
            {
                ImGui::Text("Create Asset");
                ImGui::EndMainMenuBar();
            }
            if (ImGui::BeginMenu("Fly##Create"))
            {
                if (ImGui::MenuItem("Struct##CreateFlyStruct"))
                {
                    Fly::CreateStruct("TestStruct", directoryPath);
                }

                ImGui::EndMenu();
            }

            if (ImGui::MenuItem("Entity Composition"))
            {
                hasOpened = true;
            }

            canOpenPopUp = false;

            ImGui::EndPopup();
        }
        else
        {
            canOpenPopUp = true;
        }

        if (hasOpened)
        {
            ImGui::OpenPopup(CreateEntityCompositionAssetName);
        }

        if (ImGui::BeginPopup(CreateEntityCompositionAssetName))
        {
            if (ImGui::BeginMainMenuBar())
            {
                ImGui::Text("Create Entity Composition");
                ImGui::EndMainMenuBar();
            }

            static char name[64]{};
            ImGui::InputTextWithHint("##", "Name", name, 64);

            ImGui::BeginDisabled(std::strlen(name) == 0);
            if (ImGui::Button("Create"))
            {
                const std::filesystem::path path = directoryPath / (clxstd::to_wstring(name) + std::wstring(AssetExtensions::EntityComposition));
                EntityComposition comp = CreateEntityComposition(ecsManager, ecsRegistry, entityIDGenerator, clxstd::fixed_string_64::from_c_string(name, 64));
                assetManager.StoreAsset<EntityComposition>(AssetPath::FromPath(path), std::move(comp));
                auto assetHandle = assetManager.GetAssetID<EntityComposition>(AssetPath::FromPath(path));
                SaveEntityCompositionAsset(assetHandle, assetManager, blackboard);

                ImGui::CloseCurrentPopup();
            }
            ImGui::EndDisabled();

            ImGui::EndPopup();
        }
    }

    void RenamePopup(const char* renamePopupID, const std::filesystem::path& filePath, std::string& renameBuffer, AssetManager& assetManager)
    {

        if (ImGui::BeginPopup(renamePopupID))
        {
            ImGui::Text("Rename Asset");
            // Never come in here
            const std::string currentName = filePath.stem().string();

            char buffer[256]{};
            CopyString(buffer, currentName);

            if (ImGui::InputText("##Name", buffer, 256))
            {
                renameBuffer = buffer;
            }

            if (ImGui::Button("Save Name"))
            {
                RenameAsset(filePath, renameBuffer, assetManager);
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (ImGui::Button("Cancel"))
            {
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
        else
        {
            renameBuffer.clear();
        }
    }

    struct DrawFilesInFolderData
    {
        SceneManager& sceneManager;
        AssetManager& assetManager;
        DataTypeRegistry& dataTypeRegistry;
        const ECSRegistry& ecsRegistry;
        ECSManager& ecsManager;
        const Blackboard& blackboard;
        EntitySerializationIDGenerator& entityIDGenerator;
        NodeScriptingWindow& nodeScriptingWindow;
        MenuTabWindow& nodeScriptParentTab;
        MenuItemPopUp& nodeScriptButton;
        EditorWindowManager& windowManager;
        OperatingSystem& os;
        GraphicsFoundation& graphicsFoundation;
        WindowView mainWindowView;
        bool& canOpenPopup;
        std::string& filePopUpID;
        std::filesystem::path& selectedFilePath;
        std::filesystem::path& currentDirectory;
        std::string& renameBuffer;
    };

    static void DrawFilesInFolder(const std::filesystem::path& directory, const DrawFilesInFolderData& data)
    {
        PROFILER_FUNCTION(profiler::colors::Blue300);

        static constexpr float padding = 16.0f;
        static constexpr float thumbnailSize = 64.0f;
        static constexpr float cellSize = thumbnailSize + padding;
        const float panelWidth = ImGui::GetContentRegionAvail().x;

        int columnCount = (int)(panelWidth / cellSize);

        if (columnCount < 1)
        {
            columnCount = 1;
        }

        ImGui::Columns(columnCount, 0, false);

        ImGui::PushStyleColor(ImGuiCol_Button, ImColor(0.12f, 0.12f, 0.12f, 0.0f).Value);

        std::filesystem::path renamePath;

        const std::vector<std::filesystem::path> paths = FileUtility::GetPathsFromDirectory(directory, true);
        for (const std::filesystem::path& path : paths)
        {
            const std::filesystem::path extension = path.extension();

            const ImTextureID textureID = GetSRVFromFileExtension(extension, path, data.assetManager);

            const std::string stem = path.stem().string();
            ImGui::ImageButton(stem.c_str(), textureID, { thumbnailSize, thumbnailSize });
            if (extension == ".obj")
            {
                static AssetPath_OBJ assetPath;
                std::string pathStr = path.string();
                assetPath = AssetPath_OBJ(FixedString<256>::FromString(pathStr));
                ObjectSource(assetPath, std::string("OBJ"));
            }
            else if (!std::filesystem::is_directory(path))
            {
                auto showDropImage = [textureID]()
                    {
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
                        ImGui::BeginTooltip();
                        ImGui::ImageButton(textureID, ImVec2(64.0f, 64.0f));
                        ImGui::EndTooltip();
                        ImGui::PopStyleVar();
                    };

                auto showObjectSource = [&showDropImage]<typename T>(AssetID<T> assetID)
                {
                    ASSERT(assetID != InvalidAssetID, "Invalid EntityComposition asset ID");
                    ObjectSource(assetID, showDropImage);
                };

                if (extension == ".clxec")
                {
                    EntityCompositionAssetID id = data.assetManager.GetAssetID<EntityComposition>(AssetPath::FromPath(path));
                    showObjectSource(id);
                }
                else if (extension == ".dds")
                {
                    TextureAssetID id = data.assetManager.GetAssetID<Texture>(AssetPath::FromPath(path));
                    showObjectSource(id);
                }
            }

            if (ImGui::IsItemHovered())
            {
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                {
                    OnAssetClicked(
                        path,
                        data.currentDirectory,
                        data.nodeScriptingWindow,
                        data.nodeScriptParentTab,
                        data.nodeScriptButton,
                        data.sceneManager,
                        data.assetManager,
                        data.windowManager,
                        data.graphicsFoundation,
                        data.mainWindowView,
                        textureID
                    );
                }
                else if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && !std::filesystem::is_directory(path))
                {
                    data.filePopUpID = "Delete##" + path.string();
                    data.selectedFilePath = directory / path;
                    ImGui::OpenPopup(data.filePopUpID.c_str());
                }
            }

            ImGui::TextWrapped(path.stem().string().c_str());
            ImGui::NextColumn();
        }

        ImGui::Columns();

        ImGui::PopStyleColor();

        bool openRenamePopup = false;

        if (ImGui::BeginPopup(data.filePopUpID.c_str()))
        {
            if (ImGui::MenuItem("Delete##FileUtilityPopUp"))
            {
                DeleteAsset(data.selectedFilePath, data.assetManager);
            }
            if (ImGui::MenuItem("Rename##FileUtilityPopUp"))
            {
                openRenamePopup = true;
            }

            data.canOpenPopup = false;

            ImGui::EndPopup();
        }
        else
        {
            data.canOpenPopup = true;
        }

        static constexpr const char* RenamePopupID = "RenameAssetPopup##FileUtilityPopUp";

        if (openRenamePopup)
        {
            ImGui::OpenPopup(RenamePopupID);
        }

        RenamePopup(RenamePopupID, data.selectedFilePath, data.renameBuffer, data.assetManager);

        ShowAssetCreationPopUp(directory, data.canOpenPopup, data.assetManager, data.blackboard, data.ecsRegistry, data.ecsManager, data.entityIDGenerator);
    }


    void ViewFolders(const std::filesystem::path& directory, const std::string& treeNodeName, std::filesystem::path& currentDirectory)
    {
        PROFILER_FUNCTION(profiler::colors::Yellow300);

        if (ImGui::TreeNode(treeNodeName.c_str()))
        {
            const std::vector<std::filesystem::path> fileNames = FileUtility::GetPathsFromDirectory(directory, true);

            for (const auto& name : fileNames)
            {
                if (std::filesystem::is_directory(name))
                {
                    ViewFolders(directory / name, name.stem().string(), currentDirectory);
                }
                else
                {
                    if (ImGui::Selectable(name.filename().string().c_str()))
                    {
                    }
                }
            }

            ImGui::TreePop();
        }
        else
        {
            if (ImGui::IsItemClicked())
            {
                currentDirectory = directory;
            }
        }
    }

    static void RenderAssetBrowserPopup(const DrawFilesInFolderData& data, const std::string& imGuiName)
    {
        if (ImGui::Begin(imGuiName.c_str()))
        {
            ImVec2 parentSize = ImGui::GetContentRegionAvail();
            parentSize.x *= 0.2f;

            if (ImGui::BeginChild("AssetPaths#", parentSize, ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeX))
            {
                ImGui::SetNextItemOpen(true);
                ViewFolders(std::filesystem::absolute(SIMPLE_DIR_ASSETS), SIMPLE_DIR_ASSETS, data.currentDirectory);
                ImGui::EndChild();
            }

            ImGui::SameLine();

            parentSize = ImGui::GetContentRegionAvail();

            if (ImGui::BeginChild("Test", parentSize, ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeX | ImGuiChildFlags_AutoResizeY))
            {
                ImGui::AlignTextToFramePadding();

                if (ImGui::ArrowButton("##Arrow_back", ImGuiDir_Left))
                {
                    const std::string currentDirectoryStr = data.currentDirectory.string();
                    const size_t lastBackSlashPos = currentDirectoryStr.find_last_of('\\');

                    if (lastBackSlashPos != std::string::npos)
                    {
                        const std::string previousDirectory = currentDirectoryStr.substr(0, lastBackSlashPos);

                        if (previousDirectory.find("Assets") != std::string::npos)
                        {
                            data.currentDirectory = previousDirectory;
                        }
                    }
                }

                ImGui::SameLine();
                ImGui::Text(data.currentDirectory.string().c_str());
                ImGui::Separator();


                DrawFilesInFolder(data.currentDirectory, data);

                ImGui::EndChild();
            }
        }

        ImGui::End();
    }

    AssetBrowserPopUp::AssetBrowserPopUp()
        : PopUp("Asset Browser")
        , mCanOpenPopup(false)
    {}

    void AssetBrowserPopUp::Render(const Blackboard& blackboard)
    {
        SceneManager& sceneManager = blackboard.Get<Key_SceneManager>();
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
        DataTypeRegistry& dataTypeRegistry = blackboard.Get<Key_DataTypeRegistry>();
        const ECSRegistry& ecsRegistry = blackboard.Get<Key_ECSRegistry>();
        ECSManager& ecsManager = blackboard.Get<Key_ECSManager>();
        EntitySerializationIDGenerator& entityIDGenerator = blackboard.Get<Key_EntityIDGenerator>();
        EditorWindowManager& windowManager = blackboard.Get<Key_EditorWindowManager>();
        NodeScriptingWindow& nodeScriptingWindow = blackboard.Get<Key_NodeScriptingWindow>();
        OperatingSystem& os = blackboard.Get<Key_OperatingSystem>();
        GraphicsFoundation& graphicsFoundation = blackboard.Get<Key_GraphicsFoundation>();
        WindowView windowView = blackboard.Get<Key_WindowView>();

        const DrawFilesInFolderData data
        {
            .sceneManager = sceneManager,
            .assetManager = assetManager,
            .dataTypeRegistry = dataTypeRegistry,
            .ecsRegistry = ecsRegistry,
            .ecsManager = ecsManager,
            .blackboard = blackboard,
            .entityIDGenerator = entityIDGenerator,
            .nodeScriptingWindow = nodeScriptingWindow,
            .nodeScriptParentTab = *mNodeScriptParentTab,
            .nodeScriptButton = *mNodeScriptButton,
            .windowManager = windowManager,
            .os = os,
            .graphicsFoundation = graphicsFoundation,
            .mainWindowView = windowView,
            .canOpenPopup = mCanOpenPopup,
            .filePopUpID = mFilePopUpID,
            .selectedFilePath = mFileToRemove,
            .currentDirectory = mCurrentDirectory,
            .renameBuffer = mRenameBuffer
        };
        RenderAssetBrowserPopup(data, GetImGuiName());
    }

}
