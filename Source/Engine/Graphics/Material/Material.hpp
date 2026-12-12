#pragma once
#include "Engine/Asset/AssetIDTypes.hpp"

namespace CLX
{

    class Material final
    {
    public:

        TextureAssetID albedoTexture;
        TextureAssetID normalTexture;
        TextureAssetID metallicTexture;
    };
}