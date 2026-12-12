#include "Engine/Precompiled/EnginePch.hpp"
#include "AnimationSystem.hpp"
#include "Engine/ECS/ECS.hpp"
#include "Engine/ECSEngine/Components/AnimatedModelComponent.hpp"
#include "Engine/Graphics/Model/AnimatedModel.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/Graphics/Animation/Animation.hpp"
#include "Engine/Graphics/Animation/AnimationUtility.hpp"
#include "Engine/Graphics/RenderState.hpp"
#include <External/imgui/imgui.h>
#include "Engine/Utility/BlackboardKeys.hpp"

namespace CLX
{

	void UpdateAnimations(ECS& ecs, const float deltaTime, AssetManager& assetManager)
	{
		ecs.ForEach([deltaTime, &assetManager](AnimatedModelComponent& animationComponent)
			{
				if (animationComponent.modelHandle == InvalidAssetID)
				{
					return;
				}

				if (animationComponent.animationPlayer.mAnimationAssetID == InvalidAssetID)
				{
					animationComponent.animationPlayer.mAnimationAssetID = animationComponent.defaultAnimation;
				}

                auto modelAssetOpt = assetManager.GetAsset(animationComponent.modelHandle);
				ASSERT(modelAssetOpt.has_value(), "Failed to get model asset");
                AnimatedModel& animatedModel = modelAssetOpt->get();
				animationComponent.animationPlayer.Update(deltaTime, animatedModel.GetSkeleton().GetBones(), assetManager);
			});
	}

	void AnimationSystem::Update(ECS& ecs, const float deltaTime, const Blackboard& blackboard)
	{
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
        UpdateAnimations(ecs, deltaTime, assetManager);
	}

	void AnimationSystem::EditorUpdate(ECS& ecs, const Blackboard& blackboard)
	{
		const float deltaTime = blackboard.Get<Key_DeltaTime>();
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
		UpdateAnimations(ecs, deltaTime, assetManager);
	}

	void AnimationSystem::Render(const ECS&, const Blackboard& blackboard)
	{
		blackboard;
	}
}