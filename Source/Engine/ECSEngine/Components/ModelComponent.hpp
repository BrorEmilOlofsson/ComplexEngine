#pragma once
#include "Engine/Utility/Blackboard.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"
#include <array>

namespace CLX
{
	struct ModelComponent final
	{
		std::array<TextureAssetID, 3> textures;
		ModelAssetID model;
		PixelShaderAssetID pixelShader;
		VertexShaderAssetID vertexShader;
	};

	void Initialize(ModelComponent& component, const Blackboard& blackboard);
	void RegisterModelComponent();
}