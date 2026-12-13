#pragma once
#include "Engine/Math/Transform3.hpp"
#include "Engine/Math/Angle.hpp"
#include "Engine/Utility/Color.hpp"
#include "Engine/Math/Shapes/AABB2.hpp"
#include "Engine/Asset/AssetID.hpp"
#include "Engine/Graphics/Texture/Texture.hpp"
//#include <External/DirectXTK/SpriteBatch.h>

namespace CLX
{

	class Sprite3D final
	{
	public:

		Sprite3D() = default;

	public:

		Transform mTransform;
		Vector2f mScale = Vector2f::One();
		AABB2i mUVAABB = AABB2i::from_default_and_extent(Vector2u(512, 512));
		Color mColor = Colors::White;
		Vector2f mPivot;
		AssetID<Texture> mTextureAssetID;
		Radiansf mRotation = Radiansf(0.0f);
		//DirectX::SpriteEffects mEffect = DirectX::SpriteEffects_None;
		float mLayerDepth = 0.0f;
	};
}