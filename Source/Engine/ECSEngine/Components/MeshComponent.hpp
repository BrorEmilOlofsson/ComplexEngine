#pragma once
#include "Engine/Asset/AssetIDTypes.hpp"
#include "Engine/Utility/Blackboard.hpp"
#include <array>

namespace CLX
{

	struct MeshComponent final
	{
		std::array<TextureAssetID, 3> textures;
		MeshAssetID mesh;
		PixelShaderAssetID pixelShader;
		VertexShaderAssetID vertexShader;

		MeshComponent() = default;

		MeshComponent(const MeshComponent& other)
			: textures(other.textures)
			, mesh(other.mesh)
			, pixelShader(other.pixelShader)
			, vertexShader(other.vertexShader)
		{
		}

		MeshComponent& operator=(const MeshComponent& other)
		{
			if (this != &other)
			{
				textures = other.textures;
				mesh = other.mesh;
				pixelShader = other.pixelShader;
				vertexShader = other.vertexShader;
			}
			return *this;
		}
	};

	void Initialize(MeshComponent& meshComponent, const Blackboard& blackboard);
	void RegisterMeshComponent();
}