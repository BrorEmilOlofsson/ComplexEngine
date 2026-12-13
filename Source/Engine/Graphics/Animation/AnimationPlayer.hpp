#pragma once
#include <array>
#include <span>
#include "Engine/Math/Matrix4x4.hpp"
#include "Engine/Graphics/GraphicsConstants.hpp"
#include "Engine/Graphics/Model/Bone.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"

namespace CLX
{

	class AnimationPlayer final
	{
	public:

		void UpdateTime(const float deltaTime, AssetManager& assetManager);
		void UpdateAnimation(std::span<const Bone> skeletonBones, AssetManager& assetManager);
		void UpdateAnimation(const float currentTime, std::span<const Bone> skeletonBones, AssetManager& assetManager);
		void Update(const float deltaTime, std::span<const Bone> skeletonBones, AssetManager& assetManager);

		std::array<Matrix4x4f, GlobalMaxBones> localBoneMatrices;


		void SetAnimation(const AnimationAssetID& animationAssetID)
		{
			mAnimationAssetID = animationAssetID;
			mCurrentTime = 0.f;
		}
		
		AnimationAssetID mAnimationAssetID = clxstd::invalid_id<AnimationAssetID>();
		float mCurrentTime = 0.f;

	private:



	};
}