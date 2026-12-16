#include "Engine/Precompiled/EnginePch.hpp"
#include "DX11Renderer.hpp"
#include "Engine/Math/Math.hpp"
#include "Engine/Utility/Algorithm.hpp"
#include "Engine/Graphics/Model/Factory/ShapeCreator3000.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/Graphics/Mesh/Mesh.hpp"
#include "Engine/Graphics/Model/Model.hpp"
#include "Engine/Graphics/Model/AnimatedModel.hpp"
#include "Engine/Graphics/Texture/Texture.hpp"
#include "Engine/Utility/EngineDirectories.hpp"
#include "Engine/Graphics/DX11/RenderTarget/DX11RenderTarget.hpp"
#include "Engine/Graphics/DX11/DX11GBuffer.hpp"
#include "Engine/Graphics/DX11/DX11RenderContext.hpp"
#include "Engine/Graphics/DX11/Model/DX11Model.hpp"
#include "Engine/Graphics/DX11/Model/DX11AnimatedModel.hpp"
#include "Engine/Graphics/DX11/Shader/DX11PixelShader.hpp"
#include "Engine/Graphics/DX11/Shader/DX11VertexShader.hpp"
#include "Engine/Graphics/DX11/Texture/DX11Texture.hpp"

namespace CLX
{

    static void BindPixelShader(ID3D11DeviceContext& context, DX11PixelShader& pixelShader)
    {
        context.PSSetShader(&pixelShader.GetPixelShader(), nullptr, 0);
    }

    static void BindVertexShader(ID3D11DeviceContext& context, DX11VertexShader& vertexShader)
    {
        context.VSSetShader(&vertexShader.GetVertexShader(), nullptr, 0);
        context.IASetInputLayout(&vertexShader.GetInputLayout());
    }

    static void BindTexture(ID3D11DeviceContext& context, DX11Texture& texture, uint32_t slot)
    {
        ID3D11ShaderResourceView* srv = texture.GetShaderResourceView();
        context.PSSetShaderResources(slot, 1, &srv);
    }

    static void BindTexture(ID3D11DeviceContext& context, DX11Texture& texture)
    {
        BindTexture(context, texture, texture.GetSlot());
    }

    static void RenderMesh(ID3D11DeviceContext& context, DX11VertexBuffer& vertexBuffer,
        Microsoft::WRL::ComPtr<ID3D11Buffer> indexBuffer, const MeshData<Vertex>& meshData)
    {
        UINT stride = sizeof(Vertex);
        UINT offset = 0;

        context.IASetVertexBuffers(0, 1, vertexBuffer.Get().GetAddressOf(), &stride, &offset);
        context.IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
        context.IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context.DrawIndexed(static_cast<UINT>(meshData.indices.size()), 0, 0);
    }


    static void RenderMesh(ID3D11DeviceContext& context, DX11Mesh& mesh)
    {
        RenderMesh(context, mesh.GetVertexBuffer(), mesh.GetIndexBuffer(), mesh.GetMeshData());
    }

    static void RenderModel(const ModelInstance& modelInstance, DX11ConstantBuffer<TransformBufferData>& transformCB, DX11ConstantBuffer<ObjectIDBufferData>& objectIDCB, ID3D11DeviceContext& context, AssetManager& assetManager)
    {
        if (modelInstance.mesh != InvalidAssetID)
        {

            if (modelInstance.model == InvalidAssetID)
            {
                return;
            }

            if (modelInstance.albedoTexture != InvalidAssetID)
            {
                auto albedoTextureOpt = assetManager.GetAsset(modelInstance.albedoTexture);
                ASSERT(albedoTextureOpt.has_value(), "Albedo texture not found");
                albedoTextureOpt.value().get().Bind();
            }

            transformCB.UpdateAndBind(TransformBufferData{ modelInstance.transform.GetMatrix() }, context);
            objectIDCB.UpdateAndBind(ObjectIDBufferData{ modelInstance.objectID }, context);

            auto modelOpt = assetManager.GetAsset(modelInstance.model);
            ASSERT(modelOpt.has_value(), "Model not found");
            DX11Model* dx11Model = modelOpt.value().get().Get<DX11Model>();
            ASSERT(dx11Model != nullptr, "ModelInstance has a model that is not a DX11Model");
            for (DX11Mesh& mesh : dx11Model->GetMeshes())
            {
                RenderMesh(context, mesh);
            }

            return;
        }
        if (modelInstance.albedoTexture != InvalidAssetID)
        {
            auto albedoTextureOpt = assetManager.GetAsset(modelInstance.albedoTexture);
            ASSERT(albedoTextureOpt.has_value(), "Albedo texture not found");
            albedoTextureOpt->get().Bind();
        }


        if (modelInstance.mesh != InvalidAssetID)
        {
            transformCB.UpdateAndBind(TransformBufferData{ modelInstance.transform.GetMatrix() }, context);
            objectIDCB.UpdateAndBind(ObjectIDBufferData{ modelInstance.objectID }, context);

            auto meshOpt = assetManager.GetAsset(modelInstance.mesh);
            ASSERT(meshOpt.has_value(), "Mesh not found");
            DX11Mesh* mesh = meshOpt->get().Get<DX11Mesh>();
            ASSERT(mesh != nullptr, "ModelInstance has a mesh that is not a DX11Mesh");
            RenderMesh(context, mesh->GetVertexBuffer(), mesh->GetIndexBuffer(), mesh->GetMeshData());
        }
    }

    static void RenderModels(std::span<const ModelInstance> modelInstances, DX11ConstantBuffer<TransformBufferData>& transformCB,
        DX11ConstantBuffer<ObjectIDBufferData>& objectIDCB, ID3D11DeviceContext& context, AssetManager& assetManager)
    {
        for (auto& modelInstance : modelInstances)
        {
            RenderModel(modelInstance, transformCB, objectIDCB, context, assetManager);
        }
    }

    static void RenderAnimatedModels(std::span<const AnimatedModelInstance> modelInstances, DX11ConstantBuffer<TransformBufferData>& transformCB,
        DX11ConstantBuffer<ObjectIDBufferData>& objectIDCB, DX11ConstantBuffer<BoneBufferData>& boneCB, ID3D11DeviceContext& context, AssetManager& assetManager)
    {
        for (auto& modelInstance : modelInstances)
        {
            if (modelInstance.animatedModel == InvalidAssetID)
            {
                continue;
            }

            if (modelInstance.albedoTexture != InvalidAssetID)
            {
                auto albedoTextureOpt = assetManager.GetAsset(modelInstance.albedoTexture);
                ASSERT(albedoTextureOpt.has_value(), "Albedo texture not found");
                albedoTextureOpt->get().Bind();
            }

            transformCB.UpdateAndBind(TransformBufferData{ modelInstance.transform.GetMatrix() }, context);
            objectIDCB.UpdateAndBind(ObjectIDBufferData{ modelInstance.objectID }, context);

            /*for (std::size_t i = 0; i < modelInstance.boneMatrices.size(); i++)
            {
                modelInstance.boneMatrices[i] = Matrix4x4f::Identity();
            }*/

            boneCB.UpdateAndBind(BoneBufferData{ modelInstance.boneMatrices }, context);

            auto animatedModelOpt = assetManager.GetAsset(modelInstance.animatedModel);
            ASSERT(animatedModelOpt.has_value(), "Animated model not found");
            AnimatedModel& animatedModel = animatedModelOpt->get();
            DX11AnimatedModel* dx11AnimatedModel = animatedModel.Get<DX11AnimatedModel>();
            for (DX11Mesh& mesh : dx11AnimatedModel->GetMeshes())
            {
                RenderMesh(context, mesh);
            }
        }
    }

    static void RenderModelToShadowMap(const ModelInstance& modelInstance, const Matrix4x4f& lightViewProjection,
        DX11ConstantBuffer<ShadowBufferData>& shadowCB, ID3D11DeviceContext& context, AssetManager& assetManager)
    {
        if (modelInstance.mesh != InvalidAssetID)
        {
            shadowCB.UpdateAndBind(ShadowBufferData{ modelInstance.transform.GetMatrix(), lightViewProjection }, context);

            auto meshOpt = assetManager.GetAsset(modelInstance.mesh);
            ASSERT(meshOpt.has_value(), "Mesh not found");
            DX11Mesh* mesh = meshOpt->get().Get<DX11Mesh>();
            ASSERT(mesh != nullptr, "ModelInstance has a mesh that is not a DX11Mesh");
            RenderMesh(context, mesh->GetVertexBuffer(), mesh->GetIndexBuffer(), mesh->GetMeshData());
        }
        else if (modelInstance.model != InvalidAssetID)
        {
            shadowCB.UpdateAndBind(ShadowBufferData{ modelInstance.transform.GetMatrix(), lightViewProjection }, context);

            auto modelOpt = assetManager.GetAsset(modelInstance.model);
            ASSERT(modelOpt.has_value(), "Model not found");
            DX11Model* dx11Model = modelOpt->get().Get<DX11Model>();
            ASSERT(dx11Model != nullptr, "ModelInstance has a model that is not a DX11Model");
            for (DX11Mesh& mesh : dx11Model->GetMeshes())
            {
                RenderMesh(context, mesh);
            }
        }
    }

    static void RenderModelsToShadowMap(std::span<const ModelInstance> modelInstances, const Matrix4x4f& lightViewProjection, DX11ConstantBuffer<ShadowBufferData>& shadowCB,
        ID3D11DeviceContext& context, AssetManager& assetManager)
    {
        for (const ModelInstance& modelInstance : modelInstances)
        {
            RenderModelToShadowMap(modelInstance, lightViewProjection, shadowCB, context, assetManager);
        }
    }

    static void RenderAnimatedModelsToShadowMap(std::span<const AnimatedModelInstance> modelInstances, const Matrix4x4f& lightViewProjection,
        DX11ConstantBuffer<ShadowBufferData>& shadowCB, DX11ConstantBuffer<BoneBufferData>& boneCB, ID3D11DeviceContext& context, AssetManager& assetManager)
    {
        for (const AnimatedModelInstance& modelInstance : modelInstances)
        {
            if (modelInstance.animatedModel == InvalidAssetID)
            {
                continue;
            }

            shadowCB.UpdateAndBind(ShadowBufferData{ modelInstance.transform.GetMatrix(), lightViewProjection }, context);
            boneCB.UpdateAndBind(BoneBufferData{ modelInstance.boneMatrices }, context);

            auto  animatedModelOpt = assetManager.GetAsset(modelInstance.animatedModel);
            ASSERT(animatedModelOpt.has_value(), "Animated model not found");
            AnimatedModel& animatedModel = animatedModelOpt->get();
            DX11AnimatedModel* dx11AnimatedModel = animatedModel.Get<DX11AnimatedModel>();
            ASSERT(dx11AnimatedModel != nullptr, "AnimatedModelInstance has a model that is not a DX11AnimatedModel");
            for (DX11Mesh& mesh : dx11AnimatedModel->GetMeshes())
            {
                RenderMesh(context, mesh);
            }
        }
    }

    static Matrix4x4f CalculateDirectionalLightViewProjection(const DirectionalLight& directionalLight, const Camera& camera)
    {
        constexpr float ShadowHalfSize = 100.0f;
        constexpr float ShadowCameraDistance = 100.0f;
        constexpr float ShadowNearPlane = 0.1f;
        constexpr float ShadowFarPlane = 250.0f;

        const Point3f lightPosition = camera.GetPosition() - directionalLight.direction * ShadowCameraDistance;
        const Transform lightTransform = Transform::FromPositionRotationScale(lightPosition, RotationMatrix3f::FromZ(directionalLight.direction), Vector3f::One());
        const Matrix4x4f lightView = Matrix4x4f::ToInverse(lightTransform.GetMatrix());
        const Matrix4x4f lightProjection = Camera::CreateOrthographicProjectionMatrix(ShadowHalfSize, ShadowNearPlane, ShadowFarPlane);
        return lightView * lightProjection;
    }

    static void RenderSkyBox(const std::optional<SkyBox>& skyBoxOpt, DX11ConstantBuffer<TransformBufferData>& transformCB, ID3D11DeviceContext& context, AssetManager& assetManager)
    {
        if (!skyBoxOpt)
        {
            return;
        }
        const SkyBox& skyBox = *skyBoxOpt;
        if (skyBox.pixelShader == InvalidAssetID)
        {
            return;
        }
        if (skyBox.vertexShader == InvalidAssetID)
        {
            return;
        }
        if (skyBox.texture == InvalidAssetID)
        {
            return;
        }
        if (skyBox.mesh == InvalidAssetID)
        {
            return;
        }
        auto pixelShaderOpt = assetManager.GetAsset(skyBox.pixelShader);
        ASSERT(pixelShaderOpt.has_value(), "SkyBox pixel shader not found");
        auto vertexShaderOpt = assetManager.GetAsset(skyBox.vertexShader);
        ASSERT(vertexShaderOpt.has_value(), "SkyBox vertex shader not found");
        BindVertexShader(context, vertexShaderOpt->get().GetUnsafe<DX11VertexShader>());
        BindPixelShader(context, pixelShaderOpt->get().GetUnsafe<DX11PixelShader>());
        auto textureOpt = assetManager.GetAsset(skyBox.texture);
        ASSERT(textureOpt.has_value(), "SkyBox texture not found");
        BindTexture(context, textureOpt->get().GetUnsafe<DX11Texture>(), TextureSlots::CubeMap);
        transformCB.UpdateAndBind(TransformBufferData{ skyBox.transform.GetMatrix() }, context);
        auto meshOpt = assetManager.GetAsset(skyBox.mesh);
        ASSERT(meshOpt.has_value(), "SkyBox mesh not found");
        DX11Mesh& mesh = meshOpt->get().GetUnsafe<DX11Mesh>();
        RenderMesh(context, mesh);
    }

    DX11Renderer::DX11Renderer(Microsoft::WRL::ComPtr<ID3D11Device> device, Microsoft::WRL::ComPtr<ID3D11DeviceContext> context)
        : mDevice(device)
        , mDeviceContext(context)
    {}

    void DX11Renderer::Init(AssetManager& assetManager)
    {
        TextureAssetID defaultAlbedoTextureID = assetManager.GetAssetID<Texture>(GetAssetPath(eTextureType::Default_Albedo));
        mLineDrawer.Init(*mDevice.Get(), assetManager);
        mWireSphereDrawer.Init(*mDevice.Get(), assetManager);
        mSpriteDrawer.Init(*mDevice.Get(), *mDeviceContext.Get(), defaultAlbedoTextureID);
        mPlaneRenderer.Init(*mDevice.Get(), ShapeCreator3000::CreatePlane());
        mPyramidRenderer.Init(*mDevice.Get(), ShapeCreator3000::CreatePyramidNew());
        mArrowRenderer.Init(*mDevice.Get(), ShapeCreator3000::CreateArrow());
        mCylinderRenderer.Init(*mDevice.Get(), ShapeCreator3000::CreateCylinder());
        mSphereRenderer.Init(*mDevice.Get(), ShapeCreator3000::CreateSphere());
        mBoxRenderer.Init(*mDevice.Get(), ShapeCreator3000::CreateCube());
        mShadowBuffer.Init(*mDevice.Get(), ConstantBufferSlots::Shadow);
        mDefaultRasterizerState = DX11Factory::CreateRasterizerState_BackfaceCulling(*mDevice.Get());

        D3D11_RASTERIZER_DESC shadowRasterizerDesc = DX11Factory::CreateRasterizerDesc_BackfaceCulling();
        shadowRasterizerDesc.CullMode = D3D11_CULL_NONE;
        shadowRasterizerDesc.DepthBias = 1000;
        shadowRasterizerDesc.SlopeScaledDepthBias = 2.0f;
        mShadowRasterizerState = DX11Factory::CreateRasterizerState(*mDevice.Get(), shadowRasterizerDesc);

        mWireBoundingBoxDrawer.Init(*mDevice.Get(), assetManager);
        mTextRenderer.Init(mDeviceContext.Get(), mDevice.Get(), clxstd::to_wstring(Directory::Assets) + std::wstring(L"Fonts/arial.spritefont"));
    }

    static AssetPath GetShaderPath(std::string_view name)
    {
        return AssetPath::FromPath(std::filesystem::relative(std::filesystem::path(SIMPLE_DIR_SHADERS) / (std::string(name) + ".cso"), SIMPLE_DIR_ASSETS));
    }

    void DX11Renderer::Render(const RenderState& renderState,
        DX11RenderContext& renderContext,
        AssetManager& assetManager,
        PixelShader&,
        VertexShader& vertexShader,
        DX11ConstantBuffer<ColorBufferData>& colorCB,
        DX11ConstantBuffer<TransformBufferData>& transformCB,
        DX11ConstantBuffer<ObjectIDBufferData>& objectIDCB,
        DX11ConstantBuffer<BoneBufferData>& boneBuffer,
        DX11SamplerState& samplerState)
    {
        PROFILER_FUNCTION(profiler::colors::Red);

        //DX11RenderContext* renderContextPtr = renderContext.Cast<DX11RenderContext>();
        //ASSERT(renderContextPtr != nullptr);
        //DX11RenderContext& renderContext = *renderContextPtr;

        const Dimension2u size = GetDimension(*renderState.GetRenderRect());

        auto viewport = DX11Factory::CreateViewport(size);
        mDeviceContext->RSSetViewports(1, &viewport);

        if (renderContext.GetBufferSize() != size)
        {
            renderContext.ResizeBuffers(size);
        }

        renderContext.ClearBuffers();

        RenderShadowMap(renderState, renderContext, assetManager, boneBuffer);
        mDeviceContext->RSSetViewports(1, &viewport);
        mDeviceContext->RSSetState(mDefaultRasterizerState.Get());

        renderContext.SetGBufferRenderTargets();

        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState = DX11Factory::CreateDepthBuffer(*mDevice.Get());

        mDeviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);

        auto gBufferPixelShaderOpt = assetManager.GetAsset<PixelShader>(GetShaderPath("GBufferPS"));
        ASSERT(gBufferPixelShaderOpt.has_value(), "GBuffer pixel shader not found");
        gBufferPixelShaderOpt->get().Bind();
        auto defaultVertexShaderOpt = assetManager.GetAsset<VertexShader>(GetAssetPath(eVertexShaderType::Default));
        ASSERT(defaultVertexShaderOpt.has_value(), "GBuffer vertex shader not found");
        defaultVertexShaderOpt->get().Bind();

        RenderModels(renderState.GetRenderList().GetModelInstances(), transformCB, objectIDCB, *mDeviceContext.Get(), assetManager);

        auto animatedModelVertexShaderOpt = assetManager.GetAsset<VertexShader>(GetShaderPath("AnimatedVS"));
        ASSERT(animatedModelVertexShaderOpt.has_value(), "Animated model vertex shader not found");
        animatedModelVertexShaderOpt->get().Bind();
        RenderAnimatedModels(renderState.GetRenderList().GetAnimatedModelInstances(), transformCB, objectIDCB, boneBuffer, *mDeviceContext.Get(), assetManager);

        objectIDCB.Update(ObjectIDBufferData{}, *mDeviceContext.Get());


        // (Optional safety) Unbind MRTs before using them as SRVs
        ID3D11RenderTargetView* nullRTVs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
        mDeviceContext->OMSetRenderTargets(_countof(nullRTVs), nullRTVs, nullptr);

        renderContext.SetOutputRenderTarget();
        ID3D11ShaderResourceView* dummy[DX11GBuffer::GBufferCount] = {};
        mDeviceContext->PSSetShaderResources(TextureSlots::GBufferStart, static_cast<UINT>(renderContext.GetGBufferSRVs().size()), dummy); // Clear old

        renderContext.SetGBufferShaderResources();
        renderContext.SetShadowMapShaderResource();

        RenderFullScreen(
            *mDeviceContext.Get(),
            renderContext.GetOutputRenderTarget().GetShaderResourceView(),
            samplerState,
            assetManager.GetAsset<VertexShader>(GetShaderPath("FullScreenQuadVS")).value(),
            assetManager.GetAsset<PixelShader>(GetShaderPath("DeferredLightingPS")).value()
        );

        // TODO: Remove the creation of this depth stencil state every frame. It can be created once and stored in the renderer.
        D3D11_DEPTH_STENCIL_DESC dsDesc = {};
        dsDesc.DepthEnable = TRUE;
        dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;   // READ-ONLY
        dsDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthReadOnlyState;
        mDevice->CreateDepthStencilState(&dsDesc, &depthReadOnlyState);

        auto rtv = renderContext.GetOutputRenderTarget().GetRenderTargetView();
        // Re-bind the same GBuffer depth buffer used before!
        mDeviceContext->OMSetRenderTargets(1, &rtv, renderContext.GetGBuffer().GetDepthStencilView());
        mDeviceContext->OMSetDepthStencilState(depthReadOnlyState.Get(), 0);

        RenderSkyBox(renderState.GetSkyBox(), transformCB, *mDeviceContext.Get(), assetManager);

        RenderDebugLines(renderState.GetRenderList(), assetManager, vertexShader, colorCB);

        mTextRenderer.Render(renderState.GetRenderList().GetText3Ds(), *renderState.GetCamera(), size);
    }

    void DX11Renderer::RenderShadowMap(const RenderState& renderState,
        DX11RenderContext& renderContext,
        AssetManager& assetManager,
        DX11ConstantBuffer<BoneBufferData>& boneBuffer)
    {
        PROFILER_FUNCTION(profiler::colors::DeepOrange);

        if (!renderState.GetDirectionalLight() || !renderState.GetCamera())
        {
            return;
        }

        ID3D11ShaderResourceView* nullShadowSRV = nullptr;
        mDeviceContext->PSSetShaderResources(TextureSlots::ShadowMap, 1, &nullShadowSRV);

        constexpr Dimension2u ShadowMapDimensions(2048, 2048);
        auto shadowViewport = DX11Factory::CreateViewport(ShadowMapDimensions);
        mDeviceContext->RSSetViewports(1, &shadowViewport);
        mDeviceContext->RSSetState(mShadowRasterizerState.Get());

        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState = DX11Factory::CreateDepthBuffer(*mDevice.Get());
        mDeviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);

        renderContext.ClearShadowMap();
        renderContext.SetShadowMapRenderTarget();

        mDeviceContext->PSSetShader(nullptr, nullptr, 0);

        const Matrix4x4f lightViewProjection = CalculateDirectionalLightViewProjection(*renderState.GetDirectionalLight(), *renderState.GetCamera());

        auto shadowVertexShaderOpt = assetManager.GetAsset<VertexShader>(GetShaderPath("ShadowVS"));
        ASSERT(shadowVertexShaderOpt.has_value(), "Shadow vertex shader not found");
        VertexShader& shadowVertexShader = shadowVertexShaderOpt->get();
        shadowVertexShader.Bind();
        RenderModelsToShadowMap(renderState.GetRenderList().GetModelInstances(), lightViewProjection, mShadowBuffer, *mDeviceContext.Get(), assetManager);

        auto animatedShadowVertexShaderOpt = assetManager.GetAsset<VertexShader>(GetShaderPath("AnimatedShadowVS"));
        ASSERT(animatedShadowVertexShaderOpt.has_value(), "Animated shadow vertex shader not found");
        VertexShader& animatedShadowVertexShader = animatedShadowVertexShaderOpt->get();
        animatedShadowVertexShader.Bind();
        RenderAnimatedModelsToShadowMap(renderState.GetRenderList().GetAnimatedModelInstances(), lightViewProjection, mShadowBuffer, boneBuffer, *mDeviceContext.Get(), assetManager);

        mShadowBuffer.UpdateAndBind(ShadowBufferData{ Matrix4x4f::Identity(), lightViewProjection }, *mDeviceContext.Get());
    }

    void DX11Renderer::RenderDebugLines(const RenderList& renderList, AssetManager& assetManager,
        VertexShader& vertexShader, DX11ConstantBuffer<ColorBufferData>& colorCB)
    {
        PROFILER_FUNCTION(profiler::colors::Gold);

        mLineDrawer.Render(renderList.GetLines(), *mDeviceContext.Get(), assetManager);

        PixelShader& unlitPixelShader = assetManager.GetAsset<PixelShader>(GetAssetPath(ePixelShaderType::UnlitDefault)).value();

        for (const DrawSphere& drawSphere : renderList.GetWireSpheres())
        {
            mWireSphereDrawer.Render(drawSphere, *mDeviceContext.Get(), assetManager);
        }

        for (const DrawBoundingBox& drawBox : renderList.GetWireBoundingBoxes())
        {
            mWireBoundingBoxDrawer.Render(drawBox.boundingBox, drawBox.modelToWorld.GetMatrix(), drawBox.color, *mDeviceContext.Get(), assetManager);
        }

        mPyramidRenderer.Render(*mDeviceContext.Get(), unlitPixelShader, vertexShader, renderList.GetPyramids(), colorCB,
            [](const DrawPyramid& drawPyramid)
            {
                RotationMatrix3f rotation = RotationMatrix3f::FromY(drawPyramid.direction);
                Vector3f scale = Vector3f(drawPyramid.thickness, drawPyramid.thickness, drawPyramid.thickness);

                return Matrix4x4f::CreateTRSMatrix(drawPyramid.startPoint, rotation, scale);
            }
        );

        mCylinderRenderer.Render(*mDeviceContext.Get(), unlitPixelShader, vertexShader, renderList.GetCylinders(), colorCB,
            [](const DrawCylinder& drawCylinder)
            {
                RotationMatrix3f matrix = RotationMatrix3f::FromY(drawCylinder.cylinder.GetAxis());
                Point3f position = drawCylinder.cylinder.GetLowerPoint();
                Vector3f scale = Vector3f(drawCylinder.cylinder.GetRadius().value() * 2, drawCylinder.cylinder.GetHeight(), drawCylinder.cylinder.GetRadius().value() * 2);
                return Matrix4x4f::CreateTRSMatrix(position, matrix, scale);
            }
        );

        mPlaneRenderer.Render(*mDeviceContext.Get(), unlitPixelShader, vertexShader, renderList.GetPlanes(), colorCB,
            [](const DrawPlane& drawPlane)
            {
                RotationMatrix3f matrix = RotationMatrix3f::FromY(drawPlane.plane.GetNormal());
                Vector3f scale = Vector3f(10000, 10000, 10000);
                Point3f position = drawPlane.plane.GetPoint();
                return Matrix4x4f::CreateTRSMatrix(position, matrix, scale);
            }
        );

        mArrowRenderer.Render(*mDeviceContext.Get(), unlitPixelShader, vertexShader, renderList.GetArrows(), colorCB,
            [](const DrawArrow& drawArrow)
            {
                RotationMatrix3f matrix = RotationMatrix3f::FromY(GetUnitVector(drawArrow.arrow.Start(), drawArrow.arrow.End()));
                Point3f position = drawArrow.arrow.Start();
                Vector3f scale = Vector3f(drawArrow.arrow.Thickness().value(), Distance(drawArrow.arrow.Start(), drawArrow.arrow.End()), drawArrow.arrow.Thickness().value());
                return  Matrix4x4f::CreateTRSMatrix(position, matrix, scale);
            }
        );

        mSphereRenderer.Render(*mDeviceContext.Get(), unlitPixelShader, vertexShader, renderList.GetSpheres(), colorCB,
            [](const DrawSphere& sphere)
            {
                Matrix4x4f matrix = Matrix4x4f::Identity();
                const float radius = sphere.sphere.GetRadius().value();
                matrix.SetScale(Vector3f(radius, radius, radius));
                matrix.SetTranslation(sphere.sphere.GetCenter());
                return matrix;
            }
        );

        mBoxRenderer.Render(*mDeviceContext.Get(), unlitPixelShader, vertexShader, renderList.GetBoundingBoxes(), colorCB,
            [](const DrawBoundingBox& boundingBox)
            {
                return boundingBox.modelToWorld.GetMatrix();
            }
        );
    }
}
