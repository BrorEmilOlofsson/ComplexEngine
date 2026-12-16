#pragma once
#include <string>
#include <string_view>
#include <ranges>
#include <algorithm>
#include <cctype>

namespace clxstd
{

	[[nodiscard]] constexpr std::wstring to_wstring(const std::string& string)
	{
		return std::wstring(string.begin(), string.end());
	}

	[[nodiscard]] constexpr std::wstring to_wstring(const std::string_view string)
	{
		return std::wstring(string.begin(), string.end());
	}

	[[nodiscard]] constexpr std::wstring to_wstring(const char* string)
	{
		return to_wstring(std::string(string));
	}

	[[nodiscard]] constexpr void to_lower_inplace(std::string& str)
	{
		std::ranges::transform(str, str.begin(), [](unsigned char c) { return std::tolower(static_cast<int>(c)); });
	}

	[[nodiscard]] constexpr std::string to_lower(const std::string& str)
	{
		std::string result = str;
		to_lower_inplace(result);
		return result;
	}

	[[nodiscard]] constexpr std::string to_lower(std::string&& str)
	{
		to_lower_inplace(str);
		return str;
	}

	[[nodiscard]] constexpr void to_upper_inplace(std::string& str)
	{
		std::ranges::transform(str, str.begin(), [](unsigned char c) { return std::toupper(static_cast<int>(c)); });
	}

	[[nodiscard]] constexpr std::string to_upper(const std::string& str)
	{
		std::string result = str;
		to_upper_inplace(result);
		return result;
	}

	[[nodiscard]] constexpr std::string to_upper(std::string&& str)
	{
		to_upper_inplace(str);
		return str;
	}
}