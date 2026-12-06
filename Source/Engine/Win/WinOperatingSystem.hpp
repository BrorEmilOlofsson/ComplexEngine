#pragma once
#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <string>
#include <memory>
#include <unordered_map>
#include <vector>
#include <filesystem>

#include "Engine/Win/WinWindowClass.hpp"
#include "Engine/Win/WinWindow.hpp"
#include "Engine/OperatingSystem/WindowHandle.hpp"
#include "Engine/Graphics/GraphicsFoundation.hpp"
#include "Engine/Utility/Win/WinUtility.hpp"
#include "Engine/Win/WinInputProcessor.hpp"
#include "Engine/Math/Dimension2.hpp"
#include "Engine/Utility/File/FileWatcher.hpp"
#include "Engine/Win/WinFileWatcher.hpp"

#include "Engine/Win/WinDefines.hpp"
#include <Windows.h>

namespace CLX
{

	class Win_OperatingSystem final
	{
	public:

		explicit Win_OperatingSystem(HINSTANCE instanceHandle, std::wstring className);

		Win_OperatingSystem(const Win_OperatingSystem&) = delete;
		Win_OperatingSystem(Win_OperatingSystem&&);
		Win_OperatingSystem& operator=(const Win_OperatingSystem&) = delete;
		Win_OperatingSystem& operator=(Win_OperatingSystem&&) = delete;

		void BeginFrame();
		void EndFrame(RenderContext* renderContext);

		LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

		WindowHandle MakeWindow(Dimension2u size, std::wstring title);
		[[nodiscard]] Win_Window& GetWindow(const WindowHandle windowHandle);
		[[nodiscard]] const Win_Window& GetWindow(const WindowHandle windowHandle) const;
        void SetGraphicsFoundation(GraphicsFoundation* graphicsFoundation) { mGraphicsFoundation = graphicsFoundation; }
        [[nodiscard]] const InputState& GetInputState() const noexcept;

		void LoadCursors(const std::filesystem::path& path);
		void SetCursor(const std::filesystem::path& path);
		void ShowCursor();
		void HideCursor();

		[[nodiscard]] bool IsCursorVisible() const;
        [[nodiscard]] const WindowFrameBuffer& GetFrameBuffer() const { return mFrameBuffer; }

	private:

		HINSTANCE mInstanceHandle = HINSTANCE{};
		std::unique_ptr<Win_WindowClass> mWindowClass;
        Win_InputProcessor mInputProcessor;
		GraphicsFoundation* mGraphicsFoundation = nullptr;
		std::vector<std::unique_ptr<Win_Window>> mWindows;
		WindowFrameBuffer mFrameBuffer;
		std::unordered_map<std::filesystem::path, HCURSOR> mCursors;
		bool mIsCursorVisible = true;
	};

	inline void OSBeginFrame(Win_OperatingSystem& os)
	{
		os.BeginFrame();
	}

	inline void OSEndFrame(Win_OperatingSystem& os, RenderContext* renderContext)
	{
		os.EndFrame(renderContext);
	}

	[[nodiscard]] inline Win_Window& GetOSWindow(Win_OperatingSystem& os, WindowHandle windowHandle)
	{
		return os.GetWindow(windowHandle);
	}

	[[nodiscard]] inline const Win_Window& GetOSWindow(const Win_OperatingSystem& os, WindowHandle windowHandle)
	{
		return os.GetWindow(windowHandle);
	}

	[[nodiscard]] inline WindowHandle OSCreateWindow(Win_OperatingSystem& os, Dimension2u size, std::wstring title)
	{
		return WindowHandle{ os.MakeWindow(size, title) };
	}

    inline void OSSetGraphicsFoundation(Win_OperatingSystem& os, GraphicsFoundation* graphicsFoundation)
    {
        os.SetGraphicsFoundation(graphicsFoundation);
    }

	[[nodiscard]] inline const InputState& OSGetInputState(const Win_OperatingSystem& os)
	{
		return os.GetInputState();
    }

	inline void OSLoadCursors(Win_OperatingSystem& os, const std::filesystem::path& path)
	{
		os.LoadCursors(path);
	}

	inline const WindowFrameBuffer& OSGetFrameBuffer(const Win_OperatingSystem& os)
	{
		return os.GetFrameBuffer();
    }

	inline void OSSetCursor(Win_OperatingSystem& os, const std::filesystem::path& path)
	{
		os.SetCursor(path);
	}

	inline void OSShowCursor(Win_OperatingSystem& os)
	{
		os.ShowCursor();
	}

	inline void OSHideCursor(Win_OperatingSystem& os)
	{
		os.HideCursor();
	}

	[[nodiscard]] inline Point2i OSGetCursorPos(const Win_OperatingSystem&)
	{
		return GetCursorPosition();
	}

	[[nodiscard]] inline bool OSIsCursorVisible(const Win_OperatingSystem& os)
	{
		return os.IsCursorVisible();
	}

	[[nodiscard]] inline void* OSGetForegroundWindow(const Win_OperatingSystem&)
	{
		return GetForegroundWindow();
	}

	inline FileWatcher OSCreateFileWatcher(const Win_OperatingSystem&)
	{
		return FileWatcher::Create<WinFileWatcher>();
	}
}

#endif