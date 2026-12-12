#include "Editor/Precompiled/EditorPch.hpp"
#include "EditorWindowManager.hpp"

namespace CLX
{

    void EditorWindowManager::UpdateWindows(const Blackboard& blackboard)
    {
        for (const auto& window : mEntityCompositionWindows)
        {
            window->Update(blackboard);
        }
    }

    void EditorWindowManager::RenderWindows(const Blackboard& blackboard)
    {
        for (const auto& window : mEntityCompositionWindows)
        {
            window->Render(blackboard);
        }
    }

    void EditorWindowManager::CreateWindow(const EntityCompositionAssetID assetID, AssetManager& assetManager, RenderContext&& renderContext)
    {
        ASSERT(assetID != InvalidAssetID, "Invalid entity composition asset ID");
        if (std::ranges::find_if(mEntityCompositionWindows, [&](const auto& window) { return window->GetCompositionAssetID() == assetID; }) != mEntityCompositionWindows.end())
        {
            return;
        }
        mEntityCompositionWindows.push_back(std::make_unique<EntityCompositionPopUp>(assetID, assetManager, std::move(renderContext)));
    }
}