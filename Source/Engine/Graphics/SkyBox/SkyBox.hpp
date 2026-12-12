#pragma once
#include "Engine/Math/Transform3.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"

namespace CLX
{
	
	class SkyBox final
	{
	public:
		Transform transform;
		MeshAssetID mesh;
		TextureAssetID texture;
		PixelShaderAssetID pixelShader;
		VertexShaderAssetID vertexShader;
		bool useSkyBoxFlooring = false;
		bool useUnityShader = false;
	};
}