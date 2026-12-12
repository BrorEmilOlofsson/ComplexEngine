#pragma once
#include <optional>
#include <vector>
#include <filesystem>
#include <span>
#include <External/nlohmann/json.hpp>

namespace CLX
{
	class FileUtility final
	{
	public:
		static void CopyFiles(std::span<const std::filesystem::path> paths, const std::filesystem::path& dropPath);

		// Returns absolute paths
		static std::vector<std::filesystem::path> GetPathsFromDirectory(const std::filesystem::path& absolutePath, const bool includeFolders = false);
		static std::optional<nlohmann::json> GetDataAsJson(const std::filesystem::path& absolutePath);

		
	};

	[[nodiscard]] inline std::filesystem::path GetAbsoluteSettingsPath()
	{
		return std::filesystem::absolute(std::filesystem::path(COMPLEX_DIR_SETTINGS));
	}

	[[nodiscard]] inline std::filesystem::path GetAbsoluteProjectSettingsPath()
	{
		return std::filesystem::absolute(std::filesystem::path(COMPLEX_DIR_SETTINGS) / "project_settings.json");
	}

	[[nodiscard]] inline std::filesystem::path GetAbsoluteGameSettingsPath()
	{
		return std::filesystem::absolute(std::filesystem::path(COMPLEX_DIR_SETTINGS) / "game_settings.json");
	}

	[[nodiscard]] inline std::filesystem::path GetAbsoluteImGuiSettingsPath()
	{
		return std::filesystem::absolute(std::filesystem::path(COMPLEX_DIR_SETTINGS) / "imgui.ini");
	}
}