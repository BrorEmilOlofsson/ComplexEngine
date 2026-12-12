#pragma once
#include <cstdint>
#include <limits>
#include "Engine/Math/Transform3.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"

namespace CLX
{

	struct ModelInstance final
	{
		Transform transform;
		MeshAssetID mesh;
		ModelAssetID model;
		TextureAssetID albedoTexture;
		TextureAssetID normalTexture;
		TextureAssetID materialTexture;
		uint32_t objectID = std::numeric_limits<uint32_t>::max();
	};
}