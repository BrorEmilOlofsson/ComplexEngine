#pragma once

#ifdef _WIN32

#include <memory>
#include <span>

#include "Engine/Win/WinDefines.hpp"

#include <d3d11.h>
#include <wrl/client.h>

#include <CommonStates.h>
#include <SpriteBatch.h>

#include "Engine/Graphics/Sprite/Sprite2D.hpp"
#include "Engine/Graphics/Sprite/Sprite3D.hpp"
#include "Engine/Graphics/ConstantBufferData.hpp"
#include "Engine/Utility/Camera.hpp"
#include "Engine/Graphics/DX11/ConstantBuffer/DX11ConstantBuffer.hpp"
#include "Engine/Asset/AssetID.hpp"
#include "Engine/Graphics/Texture/Texture.hpp"

namespace CLX
{

	class DX11SpriteDrawer final
	{
	public:

		DX11SpriteDrawer() = default;

		void Init(ID3D11Device& device, ID3D11DeviceContext& context, AssetID<Texture> textureAssetID);

		void SetDefaultTexture(AssetID<Texture> textureAssetID);

		void Render(std::span<const Sprite2D> sprites, ID3D11DeviceContext& context, const Camera& camera, AssetManager& assetManager);
		void Render(const Sprite2D& sprite, ID3D11DeviceContext& context, AssetManager& assetManager);
		void Render(const Sprite3D& sprite, ID3D11DeviceContext& context, const Camera& camera, AssetManager& assetManager);

	private:

		std::unique_ptr<DirectX::CommonStates> mCommonStates;
		std::unique_ptr<DirectX::SpriteBatch> mSpriteBatch;

		AssetID<Texture> mDefaultTextureAssetID;

		DX11ConstantBuffer<TransformBufferData> mTransformBuffer;
	};
}

#endif