#include "Engine/Precompiled/EnginePch.hpp"
#include "ModelComponent.hpp"
#include "Engine/Reflection/Reflection.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/Graphics/GraphicsConstants.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"

namespace CLX
{
	static void Initialize(ModelComponent& component, AssetManager& assetManager)
	{
		component.textures[TextureSlots::Albedo] = assetManager.GetAssetID<Texture>(GetAssetPath(eTextureType::Default_Albedo));
		component.textures[TextureSlots::Normal] = assetManager.GetAssetID<Texture>(GetAssetPath(eTextureType::Default_Normal));
		component.textures[TextureSlots::Material] = assetManager.GetAssetID<Texture>(GetAssetPath(eTextureType::Default_Material));

		component.model = assetManager.GetAssetID<Model>(GetAssetPath(ePrimitiveShape::Cube));

		component.pixelShader = assetManager.GetAssetID<PixelShader>(GetAssetPath(ePixelShaderType::LitDefault));
		component.vertexShader = assetManager.GetAssetID<VertexShader>(GetAssetPath(eVertexShaderType::Default));
	}

	void Initialize(ModelComponent& component, const Blackboard& blackboard)
	{
		Initialize(component, blackboard.Get<Key_AssetManager>());
	}

	void RegisterModelComponent()
	{
	}

	REGISTER_COMPONENT(ModelComponent);

	REGISTER_MEMBER(ModelComponent::model);
	REGISTER_MEMBER(ModelComponent::textures);
}