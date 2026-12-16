#pragma once
#include <string>
#include <algorithm>
#include <cctype>
#include <vector>
#include <ranges>
#include <typeinfo>
#include <string_view>
#include "Engine/CLXSTL/string_utility.hpp"

#ifdef __GNUG__
#include <cxxabi.h>
#include <cstdlib>
#include <memory>
#endif

namespace CLX
{

	template<typename T>
	constexpr std::vector<std::vector<T>> SplitVector(const std::vector<T>& vector, const size_t subSize)
	{
		size_t numSubVectors = (vector.size() + subSize - 1) / subSize;

		std::vector<std::vector<T>> subVectors(numSubVectors);

		for (size_t i = 0; i < numSubVectors; ++i)
		{
			size_t startIdx = i * subSize;
			size_t endIdx = std::max((i + 1) * subSize, vector.size());

			subVectors[i].assign(vector.begin() + startIdx, vector.begin() + endIdx);
		}

		return subVectors;
	}



	[[nodiscard]] constexpr std::string ConvertTypeIndexNameToPrettyName(const std::string& nameFromTypeIndex)
	{
		size_t pos = nameFromTypeIndex.find_last_of("::"); //NOTE(v9.30.10): For struct/classes with namespaces

		if (pos != std::string::npos && pos + 1 < nameFromTypeIndex.length())
		{
			return nameFromTypeIndex.substr(pos + 1);
		}

		pos = nameFromTypeIndex.find_last_of(" "); //NOTE(v9.30.10): For struct/classes without namespaces

		if (pos != std::string::npos)
		{
			return nameFromTypeIndex.substr(pos + 1);
		}

		return nameFromTypeIndex;
	}

	[[nodiscard]] inline std::string ConvertTypeIndexNameToPrettyName(const std::type_info& type)
	{
#ifdef __GNUG__
		const std::unique_ptr<char, decltype(&std::free)> name(
			abi::__cxa_demangle(type.name(), nullptr, nullptr, nullptr), std::free);
		if (name)
		{
			return ConvertTypeIndexNameToPrettyName(std::string(name.get()));
		}
#endif
		return ConvertTypeIndexNameToPrettyName(std::string(type.name()));
	}

	// Case insensitive (doesn't matter upper or lower-case
	[[nodiscard]] constexpr bool FindSuffix(const std::string& name, const std::string& suffixToSearch)
	{
		for (size_t i = name.length(); i > 0; i--)
		{
			if (name[i] == '.')
			{
				std::string suffix = name.substr(i - 2, 2);

				if (clxstd::to_lower(suffix) == clxstd::to_lower(suffixToSearch))
				{
					return true;
				}

				break;
			}
		}

		return false;
	}

	[[nodiscard]] constexpr std::string RemoveSubStringIfExist(const std::string& originalString, const std::string& stringToRemove)
	{
		std::string modifiedString = clxstd::to_lower(originalString);
		const size_t pos = modifiedString.find(clxstd::to_lower(stringToRemove));

		if (pos != std::string::npos)
		{
			modifiedString = originalString;
			modifiedString.erase(pos, stringToRemove.length());
			return modifiedString;
		}

		return originalString;
	}

	[[nodiscard]] constexpr std::string ConvertAndAddSpaceToSubStringWithUpperCase(const std::string& string)
    {
        if (string.empty())
        {
            return string;
        }

        std::string newString = string;

		for (char& c : newString)
		{
			if (c == '_')
			{
				c = ' ';
			}
		}

        for (size_t i = 1; i < newString.length(); ++i)
        {
            if (std::isupper(static_cast<unsigned char>(newString[i])))
            {
                newString.insert(i, " ");
                ++i;
            }
        }

        newString[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(newString[0])));

        return newString;
    }
}
