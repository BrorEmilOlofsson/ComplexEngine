#pragma once
#include <filesystem>
#include <string_view>
#include <stdexcept>
#include "Engine/Asset/Asset.hpp"
#include "Engine/Asset/AssetHandle.hpp"
#include "Engine/Asset/AssetPath.hpp"

#include "Engine/Graphics/Shader/VertexShader.hpp"

namespace CLX
{
	using VertexShaderAsset = Asset<class VertexShader>;
	using VertexShaderAssetHandle = AssetHandle<class VertexShader>;

	enum class eVertexShaderType
	{
		Default,
		InstancedDefault,
		AnimatedModel,
		FullScreen
	};

	constexpr std::string_view ToString(eVertexShaderType type)
	{
		switch (type)
		{
		case eVertexShaderType::Default:
			return "Default";
		case eVertexShaderType::FullScreen:
			return "FullScreen";
		default:
			throw std::invalid_argument("Invalid argument vertex shader type");
		}
	}

	[[nodiscard]] inline AssetPath GetShaderAssetPath(std::string name)
	{
		return AssetPath::FromPath(std::filesystem::relative(std::filesystem::path("Shaders") / std::filesystem::path(name), SIMPLE_DIR_ASSETS));
	}

	[[nodiscard]] inline AssetPath GetAssetPath(const eVertexShaderType type)
	{
		return GetShaderAssetPath(std::string(ToString(type)) + "VS.cso");
	}
}