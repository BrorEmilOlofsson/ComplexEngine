#include "Engine/Precompiled/EnginePch.hpp"
#include "SceneManager.hpp"
#include "Engine/Asset/AssetManager.hpp"

namespace CLX
{

    void SetActiveSceneAndRunSceneEvents(SceneAssetID& outScene, SceneAssetID newScene, AssetManager& assetManager, auto&& postChangeEvents)
    {
        ASSERT(newScene != InvalidAssetID, "Failed to set active scene! The provided scene asset handle is invalid.");
        Scene& sceneRef = assetManager.GetAsset<Scene>(newScene).value().get();
        outScene = newScene;
        for (const auto& function : postChangeEvents)
        {
            function(sceneRef);
        }
    }

    SceneManager::SceneManager(std::weak_ptr<AssetManager> assetManager)
        : mAssetManager(std::move(assetManager))
    {
    }

    void SceneManager::BeginPlay()
    {
        auto sceneAssetOpt = mAssetManager.lock()->GetAsset<Scene>(mActiveScene);
        if (!sceneAssetOpt.has_value())
        {
            return;
        }
        Scene& activeScene = sceneAssetOpt.value().get();
        mIsPlaying = true;
        activeScene.BeginPlay();
    }

    void SceneManager::EndPlay()
    {
        auto sceneAssetOpt = mAssetManager.lock()->GetAsset<Scene>(mActiveScene);
        if (!sceneAssetOpt.has_value())
        {
            return;
        }
        Scene& activeScene = sceneAssetOpt.value().get();
        activeScene.EndPlay();
        mIsPlaying = false;
    }

    void SceneManager::Update(float deltaTime)
    {
        auto sceneAssetOpt = mAssetManager.lock()->GetAsset<Scene>(mActiveScene);
        if (!sceneAssetOpt.has_value())
        {
            return;
        }
        Scene& activeScene = sceneAssetOpt.value().get();
        if (mIsPlaying)
        {
            activeScene.Update(deltaTime);
        }
        else
        {
            activeScene.EditorUpdate();
        }
    }

    void SceneManager::BeginFrame(const Dimension2u windowSize, const Point2i mouseScreenPos)
    {
        auto sceneAssetOpt = mAssetManager.lock()->GetAsset<Scene>(mActiveScene);
        if (!sceneAssetOpt.has_value())
        {
            return;
        }
        Scene& activeScene = sceneAssetOpt.value().get();

        if (mSceneToLoadNextFrame != InvalidAssetID)
        {
            SetActiveSceneAndRunSceneEvents(mActiveScene, mSceneToLoadNextFrame, *mAssetManager.lock(), mOnSceneLoadedFunctions);
            mSceneToLoadNextFrame = clxstd::invalid_id<SceneAssetID>();
        }
        activeScene.BeginFrame(windowSize, mouseScreenPos);
    }

    void SceneManager::ChangeScene(const SceneAssetID sceneAsset)
    {
        mSceneToLoadNextFrame = sceneAsset;
    }

    void SceneManager::ChangeSceneDirectly(const SceneAssetID sceneAsset)
    {
        if (sceneAsset == InvalidAssetID)
        {
            throw std::invalid_argument("Failed to change scene! The provided scene asset handle is invalid.");
        }

        SetActiveSceneAndRunSceneEvents(mActiveScene, sceneAsset, *mAssetManager.lock(), mOnSceneLoadedFunctions);
    }

}