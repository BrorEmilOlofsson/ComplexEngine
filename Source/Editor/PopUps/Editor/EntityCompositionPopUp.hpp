#pragma once
#include <cstdint>
#include <set>
#include <vector>
#include <string>

#include "Engine/Utility/Blackboard.hpp"
#include "Engine/ECS/EntityID.hpp"
#include "Engine/Utility/Camera.hpp"
#include "Engine/Graphics/RenderState.hpp"
#include "Editor/Utility/ComponentBufferData.hpp"
#include "Engine/Graphics/RenderContext.hpp"

#include "Editor/Utility/TransformEntityData.hpp"

namespace CLX
{
	class EntityCompositionPopUp final
	{
	public:

		explicit EntityCompositionPopUp(EntityCompositionAssetID assetID, class AssetManager& assetManager, RenderContext&& renderContext);
		explicit EntityCompositionPopUp(RenderContext&& renderContext);

		void Update(const Blackboard& blackboard);
		void Render(const Blackboard& blackboard);

		EntityCompositionAssetID GetCompositionAssetID() const
		{
			return mEntityCompositionAssetID;
		}

		void SetCompositionAssetID(EntityCompositionAssetID assetID, class AssetManager& assetManager);

	private:

		EntityCompositionAssetID mEntityCompositionAssetID;
		std::set<EntityID> mSelectedEntityIDs;
		ComponentBufferData mComponentBufferData;
		EntityID mCopyEntityID;
		std::vector<EntityID> mRootEntities;
		Camera mCamera;
		RenderState mRenderState;
		RenderContext mRenderContext;
		TransformEntityData mTransformEntityData;
		bool mIsOpen = false;
		clxstd::fixed_string_64 mEntitySearchBuffer;
        uint32_t mSelectedComponentPopupIndex = 0;
		std::string mComponentSearchBuffer;
        int mGuizmoID = 0;
		bool mIsWindowFocused = false;
		// Refactor
		inline static int sGuizmoIDCounter = 0;
	};
}