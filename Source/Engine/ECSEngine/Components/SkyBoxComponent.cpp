#include "Engine/Precompiled/EnginePch.hpp"
#include "SkyBoxComponent.hpp"
#include "Engine/Reflection/Reflection.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"

namespace CLX
{
	
	static void Initialize(SkyBoxComponent& component, AssetManager& assetManager)
	{
		component.mesh = assetManager.GetAssetID<Mesh>(GetAssetPath(ePrimitiveShape::SkyBox));
		component.texture = assetManager.GetAssetID<Texture>(GetAssetPath(eSkyBox::AutumnForest));
		component.pixelShader = assetManager.GetAssetID<PixelShader>(GetAssetPath(ePixelShaderType::SkyBox));
		component.vertexShader = assetManager.GetAssetID<VertexShader>(GetAssetPath(eVertexShaderType::Default));
	}

	void Initialize(SkyBoxComponent& component, const Blackboard& blackboard)
	{
		Initialize(component, blackboard.Get<Key_AssetManager>());
	}

	void RegisterSkyBoxComponent()
	{
	}


	REGISTER_COMPONENT(SkyBoxComponent);

	REGISTER_MEMBER(SkyBoxComponent::mesh);
	REGISTER_MEMBER(SkyBoxComponent::texture);
	REGISTER_MEMBER(SkyBoxComponent::useSkyBoxFlooring);
	REGISTER_MEMBER(SkyBoxComponent::useUnityShader);
}