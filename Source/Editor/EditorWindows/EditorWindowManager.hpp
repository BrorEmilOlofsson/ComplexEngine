#pragma once
#include <vector>
#include <memory>
#include "Editor/PopUps/Editor/EntityCompositionPopUp.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"
#include "Engine/Utility/Blackboard.hpp"
#include "Engine/Graphics/RenderContext.hpp"

namespace CLX
{
    
    class EditorWindowManager final
    {
    public:

        EditorWindowManager() = default;

        void UpdateWindows(const Blackboard& blackboard);
        void RenderWindows(const Blackboard& blackboard);

        void CreateWindow(EntityCompositionAssetID assetID, class AssetManager& assetManager, RenderContext&& renderContext);


    private:

        std::vector<std::unique_ptr<EntityCompositionPopUp>> mEntityCompositionWindows;
    };
}