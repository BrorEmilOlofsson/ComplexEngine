#pragma once
#pragma once

#ifdef _WIN32

#include "Engine/Win/WinDefines.hpp"

#include <wrl/client.h>
#include <d3d11.h>

#include "Engine/Graphics/DX11/Renderer/DX11WireBoxDrawer.hpp"
#include "Engine/Graphics/DX11/Renderer/DX11LineDrawer.hpp"
#include "Engine/Graphics/DX11/Renderer/DX11WireSphereDrawer.hpp"
#include "Engine/Graphics/DX11/Sprite/DX11SpriteDrawer.hpp"
#include "Engine/Graphics/DX11/Renderer/DX11MeshRenderer.hpp"
#include "Engine/Graphics/DX11/Text/DX11TextRenderer.hpp"
#include "Engine/Graphics/ConstantBufferData.hpp"
#include "Engine/Graphics/RenderState.hpp"
#include "Engine/Graphics/DX11/DX11RenderContext.hpp"
#include "Engine/Graphics/Shader/PixelShader.hpp"
#include "Engine/Graphics/Shader/VertexShader.hpp"

namespace CLX
{
    class AssetManager;
    class DX11RenderTargetManager;

    class DX11Renderer final
    {
    public:

        DX11Renderer(Microsoft::WRL::ComPtr<ID3D11Device> device, Microsoft::WRL::ComPtr<ID3D11DeviceContext> context);

        void Init(AssetManager& assetManager);

        void Render(const RenderState& renderState,
            DX11RenderContext& renderContext,
            AssetManager& assetManager,
            PixelShader& pixelShader,
            VertexShader& vertexShader,
            DX11ConstantBuffer<ColorBufferData>& colorCB,
            DX11ConstantBuffer<TransformBufferData>& transformCB,
            DX11ConstantBuffer<ObjectIDBufferData>& objectIDCB,
            DX11ConstantBuffer<BoneBufferData>& boneBuffer,
            DX11SamplerState& samplerState);

    private:

        void RenderDebugLines(const RenderList& renderList,
            AssetManager& assetManager,
            VertexShader& vertexShader,
            DX11ConstantBuffer<ColorBufferData>& colorCB);

        void RenderShadowMap(const RenderState& renderState,
            DX11RenderContext& renderContext,
            AssetManager& assetManager,
            DX11ConstantBuffer<BoneBufferData>& boneBuffer);


    private:

        DX11LineDrawer mLineDrawer;
        DX11WireSphereDrawer mWireSphereDrawer;
        DX11SpriteDrawer mSpriteDrawer;
        DX11WireBoxDrawer mWireBoundingBoxDrawer;

        DX11MeshRenderer mPlaneRenderer;
        DX11MeshRenderer mPyramidRenderer;
        DX11MeshRenderer mCylinderRenderer;
        DX11MeshRenderer mArrowRenderer;
        DX11MeshRenderer mSphereRenderer;
        DX11MeshRenderer mBoxRenderer;
        DX11TextRenderer mTextRenderer;
        DX11ConstantBuffer<ShadowBufferData> mShadowBuffer;
        Microsoft::WRL::ComPtr<ID3D11RasterizerState> mDefaultRasterizerState;
        Microsoft::WRL::ComPtr<ID3D11RasterizerState> mShadowRasterizerState;

        Microsoft::WRL::ComPtr<ID3D11Device> mDevice;
        Microsoft::WRL::ComPtr<ID3D11DeviceContext> mDeviceContext;
    };
}

#endif
