#pragma once
#include <type_traits>
#include "Engine/Math/Shapes/AABB2.hpp"
#include "Engine/Math/Dimension2.hpp"
#include "Engine/Utility/WindowSizeSettings.hpp"

namespace CLX
{

	struct WindowOperations final
	{
		template<typename T>
		explicit WindowOperations(std::type_identity<T>)
			: showFunc([](void* window) { return ShowWindow(*static_cast<T*>(window)); })
			, hideFunc([](void* window) { return HideWindow(*static_cast<T*>(window)); })
			, captureCursorFunc([](void* window) -> void { return Window_CaptureCursor(*static_cast<T*>(window)); })
			, releaseCursorFunc([](void* window) -> void { return Window_ReleaseCursor(*static_cast<T*>(window)); })
			, setSizeFunc([](void* window, const WindowSizeSettings& sizeSettings) -> void { return Window_SetSize(*static_cast<T*>(window), sizeSettings); })
			, toggleFullScreenFunc([](void* window) -> void { return Window_ToggleFullScreen(*static_cast<T*>(window)); })
            , setTitleFunc([](void* window, const std::wstring& title) -> void { return Window_SetTitle(*static_cast<T*>(window), title); })
		{
		}

		void (*showFunc)(void*) = nullptr;
		void (*hideFunc)(void*) = nullptr;
		void (*captureCursorFunc)(void*) = nullptr;
		void (*releaseCursorFunc)(void*) = nullptr;
		void (*setSizeFunc)(void*, const WindowSizeSettings&) = nullptr;
		void (*toggleFullScreenFunc)(void*) = nullptr;
		void (*setTitleFunc)(void*, const std::wstring&) = nullptr;
	};

	struct WindowConstOperations final
	{
		template<typename T>
		explicit WindowConstOperations(std::type_identity<T>)
			: getBoundsFunc([](const void* window) { return GetWindowBounds(*static_cast<const T*>(window)); })
			, getClientBoundsFunc([](const void* window) { return GetClientWindowBounds(*static_cast<const T*>(window)); })
			, getHandleFunc([](const void* window) { return GetWindowHandle(*static_cast<const T*>(window)); })
		{
		}

		AABB2i(*getBoundsFunc)(const void*) = nullptr;
		AABB2i(*getClientBoundsFunc)(const void*) = nullptr;
		void* (*getHandleFunc)(const void*) = nullptr;
	};

	class WindowView final
	{
	public:

		template<typename T>
		explicit WindowView(T& window)
			: mWindow(std::addressof(window))
			, mOperations(std::type_identity<T>{})
			, mConstOperations(std::type_identity<T>{})
		{
		}

		void Show() const
		{
			mOperations.showFunc(mWindow);
		}

		void Hide() const
		{
			mOperations.hideFunc(mWindow);
		}

		void SetSize(const WindowSizeSettings& sizeSettings) const
		{
			mOperations.setSizeFunc(mWindow, sizeSettings);
		}

		void ToggleFullScreen() const
		{
			mOperations.toggleFullScreenFunc(mWindow);
		}

		void CaptureCursor() const noexcept
		{
			return mOperations.captureCursorFunc(mWindow);
		}

		void ReleaseCursor() const noexcept
		{
			return mOperations.releaseCursorFunc(mWindow);
		}

        void SetTitle(const std::wstring& title) const
        {
            mOperations.setTitleFunc(mWindow, title);
        }

		[[nodiscard]] Dimension2u GetClientSize() const noexcept
		{
			return ToDimension2(GetClientBounds().get_extent());
		}

		[[nodiscard]] float GetAspectRatio() const noexcept
		{
			return ToAspectRatio(GetClientSize());
		}

		[[nodiscard]] AABB2i GetClientBounds() const noexcept
		{
			return mConstOperations.getClientBoundsFunc(mWindow);
		}

		[[nodiscard]] void* GetHandle() const
		{
			return mConstOperations.getHandleFunc(mWindow);
		}

		template<typename T>
		[[nodiscard]] T* Cast() const
        {
            return static_cast<T*>(mWindow);
        }

	private:

		void* mWindow = nullptr;
		WindowOperations mOperations;
		WindowConstOperations mConstOperations;
	};


	class CWindowView final
	{
	public:

		template<typename T>
		explicit CWindowView(const T& window)
			: mWindow(&window)
			, mOperations(std::type_identity<T>{})
		{
		}

		[[nodiscard]] Dimension2u GetClientSize() const noexcept
		{
			return ToDimension2(GetClientBounds().get_extent());
		}

		[[nodiscard]] AABB2i GetBounds() const noexcept
		{
			return mOperations.getBoundsFunc(mWindow);
		}

		[[nodiscard]] AABB2i GetClientBounds() const noexcept
		{
			return mOperations.getClientBoundsFunc(mWindow);
		}

		/*[[nodiscard]] const InputState& GetInputState() const noexcept
		{
			return mOperations.getInputStateFunc(mWindow);
		}*/

		[[nodiscard]] void* GetHandle() const
		{
			return mOperations.getHandleFunc(mWindow);
		}

	private:

		const void* mWindow = nullptr;
		WindowConstOperations mOperations;
	};
}