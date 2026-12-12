#pragma once
#include <array>
#include "Engine/Graphics/Animation/AnimationPlayer.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"

namespace CLX
{

	struct AnimatedModelComponent
	{
		AnimatedModelAssetID modelHandle;
        AnimationAssetID defaultAnimation;
		std::array<TextureAssetID, 3> textures;
		AnimationPlayer animationPlayer;
	};

	void RegisterAnimatedModelComponent();
}