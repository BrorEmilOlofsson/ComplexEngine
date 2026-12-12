#pragma once
#include "Engine/Math/Transform3.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"
#include "Engine/Utility/Blackboard.hpp"

namespace CLX
{

	struct SkyBoxComponent final
	{
		Transform transform;
		MeshAssetID mesh;
		TextureAssetID texture;
		PixelShaderAssetID pixelShader;
		VertexShaderAssetID vertexShader;
		bool useSkyBoxFlooring = false;
		bool useUnityShader = false;
	};

	void Initialize(SkyBoxComponent& skyBoxComponent, const Blackboard& blackboard);

	void RegisterSkyBoxComponent();

}