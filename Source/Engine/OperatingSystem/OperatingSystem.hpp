#pragma once
#include <utility>
#include <memory>
#include "Engine/OperatingSystem/WindowView.hpp"
#include "Engine/OperatingSystem/WindowHandle.hpp"
#include "Engine/Graphics/GraphicsFoundation.hpp"
#include "Engine/Math/Dimension2.hpp"
#include "Engine/OperatingSystem/WindowFrameBuffer.hpp"
#include "Engine/Input/InputState.hpp"
#include "Engine/Utility/File/FileWatcher.hpp"

namespace CLX
{

	class OperatingSystem final
	{
	public:

		template<typename T>
		OperatingSystem(T&& operatingSystem)
			: mConcept(std::make_unique<OperatingSystemModel<T>>(std::forward<T>(operatingSystem)))
		{
		}

		void BeginFrame();
		void EndFrame(RenderContext* renderContext);

		[[nodiscard]] WindowView GetWindow(WindowHandle windowHandle);
		[[nodiscard]] CWindowView GetWindow(WindowHandle windowHandle) const;
		WindowHandle MakeWindow(Dimension2u size, std::wstring title);

        void SetGraphicsFoundation(GraphicsFoundation* graphicsFoundation) { mConcept->SetGraphicsFoundation(graphicsFoundation); }
        [[nodiscard]] const InputState& GetInputState() const;

		void LoadCursors(const std::filesystem::path& path);
        [[nodiscard]] const WindowFrameBuffer& GetFrameBuffer() const;
		[[nodiscard]] void* GetForegroundWindow() const;
		[[nodiscard]] bool IsCursorVisible() const;
		[[nodiscard]] Point2i GetCursorScreenPosition() const;
        void ShowCursor();
		void HideCursor();
		[[nodiscard]] FileWatcher CreateFileWatcher();

		template<typename T>
		[[nodiscard]] T* Cast()
		{
            if (auto model = dynamic_cast<OperatingSystemModel<T>*>(mConcept.get()))
            {
                return &model->Get();
            }
            return nullptr;
		}

	private:

		class OperatingSystemConcept
		{
		public:

			OperatingSystemConcept() = default;
			virtual ~OperatingSystemConcept() = default;

			virtual void BeginFrame() = 0;
			virtual void EndFrame(RenderContext* renderContext) = 0;
			virtual WindowView GetWindow(WindowHandle windowHandle) = 0;
			virtual CWindowView GetCWindow(WindowHandle windowHandle) const = 0;
			virtual WindowHandle MakeWindow(Dimension2u size, std::wstring title) = 0;
            virtual void SetGraphicsFoundation(GraphicsFoundation* graphicsFoundation) = 0;
            virtual const InputState& GetInputState() const = 0;
			virtual void LoadCursors(const std::filesystem::path& path) = 0;
            virtual const WindowFrameBuffer& GetFrameBuffer() const = 0;
            virtual void* GetForegroundWindow() const = 0;
			virtual bool IsCursorVisible() const = 0;
			virtual Point2i GetCursorScreenPosition() const = 0;
            virtual void ShowCursor() = 0;
            virtual void HideCursor() = 0;
            virtual FileWatcher CreateFileWatcher() = 0;

		};

		template<typename T>
		class OperatingSystemModel final : public OperatingSystemConcept
		{
		public:

			OperatingSystemModel(T&& object)
				: mObject(std::move(object))
			{
			}

			void BeginFrame() override
			{
				OSBeginFrame(mObject);
			}

			void EndFrame(RenderContext* renderContext) override
			{
				OSEndFrame(mObject, renderContext);
			}

			WindowView GetWindow(WindowHandle windowHandle) override
			{
				auto& window = GetOSWindow(mObject, windowHandle);
				return WindowView(window);
			}

			CWindowView GetCWindow(WindowHandle windowHandle) const override
			{
				auto& window = GetOSWindow(mObject, windowHandle);
				return CWindowView(window);
			}

			WindowHandle MakeWindow(Dimension2u size, std::wstring title) override
			{
				return OSCreateWindow(mObject, size, title);
			}

			void SetGraphicsFoundation(GraphicsFoundation* graphicsFoundation) override
			{
                OSSetGraphicsFoundation(mObject, graphicsFoundation);
			}

			const InputState& GetInputState() const override
			{
				return OSGetInputState(mObject);
            }

			void LoadCursors(const std::filesystem::path& path) override
			{
                OSLoadCursors(mObject, path);
			}

			const WindowFrameBuffer& GetFrameBuffer() const override
			{
				return OSGetFrameBuffer(mObject);
            }

			void* GetForegroundWindow() const override
			{
				return OSGetForegroundWindow(mObject);
            }

			bool IsCursorVisible() const override
			{
				return OSIsCursorVisible(mObject);
            }

			Point2i GetCursorScreenPosition() const override
			{
                return OSGetCursorPos(mObject);
			}

			void ShowCursor() override
			{
                OSShowCursor(mObject);
			}

			void HideCursor() override
			{
				OSHideCursor(mObject);
            }

            FileWatcher CreateFileWatcher() override
            {
                return OSCreateFileWatcher(mObject);
            }

			T& Get()
			{
                return mObject;
			}

            const T& Get() const
            {
                return mObject;
            }

		private:

			T mObject;
		};


		std::unique_ptr<OperatingSystemConcept> mConcept;

	};

}