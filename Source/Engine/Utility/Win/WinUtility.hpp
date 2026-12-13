#pragma once

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "Engine/Math/Vector2.hpp"
#include "Engine/Math/Dimension2.hpp"
#include "Engine/Math/Point2.hpp"
#include "Engine/Math/Shapes/AABB2.hpp"

#include <Windows.h>
#include "Engine/Utility/Win/WinAdapterFunctions.hpp"

namespace CLX
{

	[[nodiscard]] inline AABB2i GetDefaultClientRect(const Dimension2u windowSize)
	{
        return AABB2i::from_min_and_extent(Point2i(100, 100), ToVector2(windowSize));
	}

	[[nodiscard]] inline AABB2i GetAdjustedWindowRect(const AABB2i& rect, DWORD style)
	{
		RECT winRect = ToRECT(rect);
		AdjustWindowRect(&winRect, style, false);
		return ToAABB<int>(winRect);
	}

	[[nodiscard]] inline AABB2i GetWindowRect(HWND hWND)
	{
		RECT rect{};
		GetWindowRect(hWND, &rect);

		return ToAABB<int>(rect);
	}

	[[nodiscard]] inline Vector2u GetWindowSize(HWND hWND)
	{
		return GetWindowRect(hWND).get_extent();
	}

	[[nodiscard]] inline AABB2i GetClientRect(HWND hWND)
	{
		RECT rect{};
		GetClientRect(hWND, &rect);

		return ToAABB<int>(rect);
	}

	[[nodiscard]] inline Dimension2u GetClientWindowSize(HWND hWND)
	{
		return GetDimension(GetClientRect(hWND));
	}

	[[nodiscard]] inline Point2i GetClientToScreenPos(HWND hWND, Point2i aClientPos)
	{
		POINT p = ToPOINT(aClientPos);
		ClientToScreen(hWND, &p);
		return ToPoint(p);
	}

	[[nodiscard]] inline AABB2i GetClientRectInScreenSpace(HWND hWND)
	{
		const AABB2i aabb = GetClientRect(hWND);

		const Point2i min = GetClientToScreenPos(hWND, aabb.get_min());
		const Point2i max = GetClientToScreenPos(hWND, aabb.get_max());

		return AABB2i::from_min_and_max(min, max);
	}

	[[nodiscard]] inline DWORD GetWindowStyleCustom(HWND hWND)
	{
		return static_cast<DWORD>(GetWindowLongPtr(hWND, GWL_STYLE));
	}

	inline void SetWindowStyle(HWND hWND, DWORD style)
	{
		SetWindowLongPtr(hWND, GWL_STYLE, static_cast<LONG_PTR>(style));
	}

	inline void SetWindowRect(HWND hWND, const AABB2i& rect, unsigned int flags)
	{
		const int x = rect.get_min().x;
		const int y = rect.get_min().y;
		const unsigned int width = rect.get_extent().x;
		const unsigned int height = rect.get_extent().y;
		SetWindowPos(hWND, nullptr, x, y, width, height, flags);
	}

	inline void SetCursorPosition(Point2i position)
	{
		SetCursorPos(position.x, position.y);
	}

	[[nodiscard]] inline Point2i GetCursorPosition()
	{
		POINT p;
		GetCursorPos(&p);
		return ToPoint(p);
	}

	[[nodiscard]] inline AABB2i GetMonitorRect(HWND hWND)
	{
		HMONITOR hMonitor = MonitorFromWindow(hWND, MONITOR_DEFAULTTONEAREST);

		MONITORINFOEX monitorInfo = { sizeof(MONITORINFOEX) };
		GetMonitorInfo(hMonitor, &monitorInfo);

		return ToAABB<int>(monitorInfo.rcMonitor);
	}

	[[nodiscard]] inline AABB2i GetMonitorRect()
	{
		return GetMonitorRect(GetDesktopWindow());
	}

	inline void SetWindowFullscreen(HWND hWND)
	{
		AABB2i rect = GetMonitorRect(hWND);
		DWORD style = GetWindowStyleCustom(hWND);
		style &= ~WS_OVERLAPPEDWINDOW;
		style |= WS_POPUP;

		SetWindowStyle(hWND, style);
		SetWindowRect(hWND, rect, SWP_NOZORDER | SWP_FRAMECHANGED);
	}

}

#endif
