#pragma once
#include <functional>
#include <fstream>
#include <string>
#include <memory>
#include <filesystem>
#include "Engine/Utility/Win/WinConsole.hpp"
#include "Engine/Utility/File/FileUtility.hpp"
#include "Engine/Scene/SceneLoader.hpp"
#include "Engine/Scene/SceneManager.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include "Engine/Utility/Blackboard.hpp"

namespace CLX
{
    class SceneFileFunctions
    {
    public:

        static std::function<void()> Save(const SceneManager* sceneManager, std::weak_ptr<Blackboard> blackboard)
        {
            return [sceneManager, blackboard]() -> void
                {
                    auto activeSceneID = sceneManager->GetActiveSceneID();
                    if (activeSceneID == InvalidAssetID)
                    {
                        Console::Print("Failed to save the scene! No active scene found.", ConsoleTextColor::Red, true);
                        return;
                    }

                    AssetManager& assetManager = blackboard.lock()->Get<Key_AssetManager>();
                    auto activeSceneAssetOpt = assetManager.GetAsset(activeSceneID);
                    ASSERT(activeSceneAssetOpt.has_value(), "Failed to save the scene! The active scene asset handle is invalid.");
                    auto activeScenePathOpt = assetManager.GetPathFromID<Scene>(activeSceneID);
                    ASSERT(activeScenePathOpt.has_value(), "Failed to save the scene! The active scene asset handle is invalid.");

                    const Scene& activeScene = activeSceneAssetOpt.value().get();
                    SceneLoader::SaveScene(activeScene, activeScenePathOpt.value().GetPath(), *blackboard.lock());

                    Console::Print("Scene ", ConsoleTextColor::White, false);
                    Console::Print(activeScene.GetName(), ConsoleTextColor::Green, false);
                    Console::Print(" has been saved!", ConsoleTextColor::White, true);
                };
        }

        static std::function<void(const std::string&)> Load(SceneManager* sceneManager, std::weak_ptr<AssetManager> assetManager)
        {
            return [sceneManager, assetManager](const std::string& name) -> void
                {
                    const std::filesystem::path scenePath = std::filesystem::path(SIMPLE_DIR_SCENES) / name;
                    sceneManager->ChangeScene(assetManager.lock()->GetAssetID<Scene>(AssetPath::FromPath(scenePath)));
                    Console::Print("Loaded scene ", ConsoleTextColor::White, false);
                    Console::Print(name, ConsoleTextColor::Green, false);
                    Console::Print("!", ConsoleTextColor::White, true);
                };
        }

        static std::function<void()> CreateNew(SceneManager* sceneManager, std::weak_ptr<AssetManager> assetManager)
        {
            return [sceneManager, assetManager]() -> void
                {
                    //const std::filesystem::path absolutePath = std::filesystem::absolute(AppendCounterIfAlreadyExist(std::filesystem::path(SIMPLE_DIR_SCENES) / "New Scene.clxscene"));

                    //SceneAssetHandle sceneAsset = assetManager.lock()->CreateScene(absolutePath);
                    ////sceneManager->CreateNewScene(absolutePath);
                    //sceneManager->ChangeScene(sceneAsset);

                    //Console::Print("New scene ", ConsoleTextColor::White, false);
                    //Console::Print(sceneManager->GetActiveScene()->GetName(), ConsoleTextColor::Green, false);
                    //Console::Print(" has been created!", ConsoleTextColor::White, true);
                };
        }

        static std::function<void()> CreateCopy(SceneManager* sceneManager, std::weak_ptr<AssetManager> assetManager)
        {
            return [sceneManager, assetManager]() -> void
                {
/*                    const std::filesystem::path absolutePath = std::filesystem::absolute(sceneManager->GetActiveScene().GetRelativePath());
                    const std::filesystem::path newCopyName = absolutePath.parent_path() / std::filesystem::path(absolutePath.stem().string() + "_Copy" + absolutePath.extension().string());
                    const std::filesystem::path newFilePath = AppendCounterIfAlreadyExist(newCopyName);

                    std::filesystem::copy_file(absolutePath, newFilePath, std::filesystem::copy_options::overwrite_existing);
                    assetManager.lock()->LoadAsset(newFilePath);
                    SceneAssetHandle sceneAsset = assetManager.lock()->GetAsset<Scene>(newFilePath);
                    sceneManager->ChangeScene(sceneAsset);

                    Console::Print("New scene ", ConsoleTextColor::White, false);
                    Console::Print(sceneManager->GetActiveScene()->GetName(), ConsoleTextColor::Green, false);
                    Console::Print(" has been created!", ConsoleTextColor::White, true);*/
                };
        }

        static std::function<void()> Reload(SceneManager* sceneManager, std::weak_ptr<AssetManager> assetManager)
        {
            return [sceneManager, assetManager]() -> void
                {
                    //const SceneAssetHandle activeSceneAsset = sceneManager->GetActiveScene();
                    //assetManager.lock()->LoadAsset(activeSceneAsset.GetRelativePath());

                    //Console::Print("Scene ", ConsoleTextColor::White, false);
                    //Console::Print(sceneManager->GetActiveScene()->GetName(), ConsoleTextColor::Green, false);
                    //Console::Print(" has been reloaded!", ConsoleTextColor::White, true);
                };
        }

        static std::function<void()> SetAsActive(SceneManager* sceneManager, std::weak_ptr<AssetManager> assetManager)
        {
            return [sceneManager, assetManager]() -> void
                {
                    auto relativePathOpt = assetManager.lock()->GetPathFromID<Scene>(sceneManager->GetActiveSceneID());
                    ASSERT(relativePathOpt.has_value(), "Failed to set scene as start! The active scene asset handle is invalid.");
                    std::filesystem::path relativePath = relativePathOpt.value().GetPath();
                    std::optional<nlohmann::json> jsonData = FileUtility::GetDataAsJson(GetAbsoluteGameSettingsPath());

                    if (!jsonData.has_value())
                    {
                        return;
                    }

                    jsonData.value()["Start Scene Path"] = relativePath;

                    std::ofstream writeFile(GetAbsoluteGameSettingsPath());
                    assert(writeFile.is_open() && "Failed to open the file");

                    writeFile << jsonData.value();

                    Console::Print("Scene ", ConsoleTextColor::White, false);
                    Console::Print(relativePath.stem().string().c_str(), ConsoleTextColor::Green, false);
                    Console::Print(" has been set as start!", ConsoleTextColor::White, true);
                };
        }
    };
}