#include "Engine/Precompiled/EnginePch.hpp"
#include "MeshComponent.hpp"
#include "Engine/Reflection/Reflection.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/Graphics/GraphicsConstants.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"

namespace CLX
{

	static void Initialize(MeshComponent& component, AssetManager& assetManager)
	{
		component.textures[TextureSlots::Albedo] = assetManager.GetAssetID<Texture>(GetAssetPath(eTextureType::Default_Albedo));
		component.textures[TextureSlots::Normal] = assetManager.GetAssetID<Texture>(GetAssetPath(eTextureType::Default_Normal));
		component.textures[TextureSlots::Material] = assetManager.GetAssetID<Texture>(GetAssetPath(eTextureType::Default_Material));

		component.mesh = assetManager.GetAssetID<Mesh>(GetAssetPath(ePrimitiveShape::Cube));

		component.pixelShader = assetManager.GetAssetID<PixelShader>(GetAssetPath(ePixelShaderType::LitDefault));
		component.vertexShader = assetManager.GetAssetID<VertexShader>(GetAssetPath(eVertexShaderType::Default));
	}

	void Initialize(MeshComponent& meshComponent, const Blackboard& blackboard)
	{
		Initialize(meshComponent, blackboard.Get<Key_AssetManager>());
	}

	void RegisterMeshComponent()
	{
	}

	REGISTER_COMPONENT(MeshComponent);

	REGISTER_MEMBER(MeshComponent::mesh);
	REGISTER_MEMBER(MeshComponent::textures);
}