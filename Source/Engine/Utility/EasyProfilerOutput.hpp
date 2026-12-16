#pragma once
#include "Engine/Utility/File/FileUtility.hpp"
#include <External/profiler.h>
#include <filesystem>

namespace CLX
{
	std::filesystem::path InsertBeforeExtension(const std::filesystem::path& path, const std::filesystem::path& extension, const std::string& text)
	{
		return path.parent_path() / std::filesystem::path(path.stem().string() + text + extension.string());
	}

	void EasyProfilerOutput()
	{
		std::filesystem::path filePath = std::filesystem::path(SIMPLE_FILENAME_PROFILER);
		const std::filesystem::path extension = filePath.extension();

#ifdef _DEBUG_EDITOR
		filePath = InsertBeforeExtension(filePath, extension, "_Debug_Editor");
#elif _RELEASE_EDITOR
		filePath = InsertBeforeExtension(filePath, extension, "_Release_Editor");
#elif _DEBUG_GAME
		filePath = InsertBeforeExtension(filePath, extension, "_Debug_Game");
#elif _RELEASE_GAME
		filePath = InsertBeforeExtension(filePath, extension, "_Release_Game");
#endif

		const std::filesystem::path fileNameWithCounter = FileUtility::AppendCounterIfAlreadyExist(filePath);

        const std::filesystem::path absolutePath = std::filesystem::absolute(fileNameWithCounter);

		PROFILER_DUMP_FILE(absolutePath.string().c_str());
	}
}