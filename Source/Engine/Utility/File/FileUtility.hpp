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
		[[nodiscard]] static std::vector<std::filesystem::path> GetPathsFromDirectory(const std::filesystem::path& absolutePath, const bool includeFolders = false);
		[[nodiscard]] static std::optional<nlohmann::json> GetDataAsJson(const std::filesystem::path& absolutePath);

		[[nodiscard]] static std::filesystem::path AppendCounterIfAlreadyExist(const std::filesystem::path& fileName)
		{
			const std::string fileNameOG = fileName.string();
			std::string fileNameTest = fileName.string();
			const size_t dotPosition = fileName.string().find_last_of('.');
			const std::string extension = fileName.string().substr(dotPosition);
			int index = 0;

			do
			{
				fileNameTest = fileNameOG.substr(0, dotPosition) + "(" + std::to_string(index++) + ")" + extension;

			} while (std::filesystem::exists(fileNameTest));

			return std::filesystem::path(fileNameTest);
		}

		[[nodiscard]] static std::filesystem::path CheckAndReturnAsAbsolutePath(const std::filesystem::path& filePath)
		{
			bool isAbsolutePath = false;

			for (const char c : filePath.string())
			{
				if (c == ':') //NOTE(v9.36.4): Assuming we found the symbol such as C: or D: as the ':' is special symbol
				{
					isAbsolutePath = true;
					break;
				}
			}

			if (isAbsolutePath == true)
			{
				return filePath;
			}
			else
			{
				return std::filesystem::absolute(filePath);
			}
		}
		

		[[nodiscard]] static constexpr std::string ConvertFilePathToPrettyName(const std::string& filePath, const bool withExtension = true)
		{
			size_t pos = filePath.find_last_of("/"); //NOTE(v9.34.0): I mostly use '/'

			if (pos != std::string::npos && pos + 1 < filePath.length())
			{
				std::string newFilePath = filePath.substr(pos + 1);

				if (withExtension == false)
				{
					pos = newFilePath.find_last_of('.');

					if (pos != std::string::npos)
					{
						newFilePath = newFilePath.substr(0, pos);
					}
				}

				return newFilePath;
			}

			pos = filePath.find_last_of("\\"); //NOTE(v9.35.0): Microsoft sure loves to use '\'

			if (pos != std::string::npos && pos + 1 < filePath.length())
			{
				std::string newFilePath = filePath.substr(pos + 1);

				if (withExtension == false)
				{
					pos = newFilePath.find_last_of('.');

					if (pos != std::string::npos)
					{
						newFilePath = newFilePath.substr(0, pos);
					}
				}

				return newFilePath;
			}

			return filePath;
		}

		[[nodiscard]] static constexpr std::string ConvertFilePathToPrettyName(const std::filesystem::path& filePath, const bool withExtension = true)
		{
			return ConvertFilePathToPrettyName(filePath.string(), withExtension);
		}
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