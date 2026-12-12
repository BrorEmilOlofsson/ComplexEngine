#pragma once
#include "Engine/Asset/AssetID.hpp"

namespace CLX
{

    using TextureAssetID = AssetID<class Texture>;
    using MeshAssetID = AssetID<class Mesh>;
    using ModelAssetID = AssetID<class Model>;
    using AnimatedModelAssetID = AssetID<class AnimatedModel>;
    using PixelShaderAssetID = AssetID<class PixelShader>;
    using VertexShaderAssetID = AssetID<class VertexShader>;
    using AnimationAssetID = AssetID<class Animation>;
    using EntityCompositionAssetID = AssetID<class EntityComposition>;
    using SceneAssetID = AssetID<class Scene>;
    using AudioAssetID = AssetID<class Audio>;
}