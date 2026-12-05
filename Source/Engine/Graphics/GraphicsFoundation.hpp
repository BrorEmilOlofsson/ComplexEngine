#pragma once
#include <memory>

#include "Engine/Graphics/RenderContext.hpp"
#include "Engine/Math/Vector2.hpp"
#include "Engine/Graphics/GraphicsWindowView.hpp"
#include "Engine/Utility/GraphicsBufferData.hpp"
#include "Engine/OperatingSystem/WindowHandle.hpp"

namespace CLX
{
    class RenderState;
    class AssetManager;
    class GraphicsSettings;
    
    class GraphicsFoundation final
    {
    public:

        template<typename T>
        explicit GraphicsFoundation(T&& object)
            : mConcept(std::make_unique<Model<T>>(std::move(object)))
        {
        }

        GraphicsFoundation(const GraphicsFoundation&) = delete;
        GraphicsFoundation& operator=(const GraphicsFoundation&) = delete;
        GraphicsFoundation(GraphicsFoundation&&) = default;
        GraphicsFoundation& operator=(GraphicsFoundation&&) = default;

        void BeginFrame(const GraphicsBufferData& bufferData);
        void EndFrame();
        void Init();
        void Shutdown();
        void Render(const RenderState& renderState, RenderContext& renderContext);

        [[nodiscard]] RenderContext CreateRenderContext(const Dimension2u& size);
        GraphicsWindowView MakeWindow(WindowHandle windowHandle);

        void SetAssetManager(std::weak_ptr<AssetManager> assetManager);
        void SetGraphicsSettings(std::weak_ptr<GraphicsSettings> graphicsSettings);

    private:

        class Concept
        {
        public:

            virtual ~Concept() = default;

            virtual void BeginFrame(const GraphicsBufferData& bufferData) = 0;
            virtual void EndFrame() = 0;
            virtual void Init() = 0;
            virtual void Shutdown() = 0;
            virtual void Render(const RenderState& renderState, RenderContext& renderContext) = 0;

            [[nodiscard]] virtual RenderContext CreateRenderContext(const Dimension2u& size) = 0;
            virtual GraphicsWindowView MakeWindow(WindowHandle windowHandle) = 0;

            virtual void SetAssetManager(std::weak_ptr<AssetManager> assetManager) = 0;
            virtual void SetGraphicsSettings(std::weak_ptr<GraphicsSettings> graphicsSettings) = 0;
        };

        template<typename T>
        class Model final : public Concept
        {
        public:

            template<typename U>
            explicit Model(U&& object)
                : mObject(std::move(object))
            {
            }

            void BeginFrame(const GraphicsBufferData& bufferData) override
            {
                mObject.BeginFrame(bufferData);
            }

            void EndFrame() override
            {
                mObject.EndFrame();
            }

            void Init() override
            {
                mObject.Init();
            }

            void Shutdown() override
            {
                mObject.Shutdown();
            }

            void Render(const RenderState& renderState, RenderContext& renderContext) override
            {
                mObject.Render(renderState, renderContext);
            }

            [[nodiscard]] RenderContext CreateRenderContext(const Dimension2u& size) override
            {
                return mObject.CreateRenderContext(size);
            }

            GraphicsWindowView MakeWindow(WindowHandle windowHandle) override
            {
                return mObject.MakeWindow(windowHandle);
            }

            void SetAssetManager(std::weak_ptr<AssetManager> assetManager)
            {
                mObject.SetAssetManager(std::move(assetManager));
            }

            void SetGraphicsSettings(std::weak_ptr<GraphicsSettings> graphicsSettings)
            {
                mObject.SetGraphicsSettings(std::move(graphicsSettings));
            }

        private:

            T mObject;
        };

    private:

        std::unique_ptr<Concept> mConcept;
    };
}
