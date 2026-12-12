#pragma once
#include <limits>
#include <array>
#include <cstdint>
#include "Engine/Math/Transform3.hpp"
#include "Engine/Graphics/GraphicsConstants.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"
#include "Engine/Math/Matrix4x4.hpp"

namespace CLX
{

	struct AnimatedModelInstance final
	{
		Transform transform;
		AnimatedModelAssetID animatedModel;
		TextureAssetID albedoTexture;
		TextureAssetID normalTexture;
		TextureAssetID materialTexture;
		std::array<Matrix4x4f, GlobalMaxBones> boneMatrices;
		uint32_t objectID = std::numeric_limits<uint32_t>::max();
	};
}