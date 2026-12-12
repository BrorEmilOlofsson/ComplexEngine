#pragma once
#include <filesystem>
#include <string_view>
#include <stdexcept>

#include "Engine/Asset/Asset.hpp"
#include "Engine/Asset/AssetHandle.hpp"
#include "Engine/Asset/AssetPath.hpp"
#include "Engine/Asset/AssetTypes/VertexShaderAsset.hpp"

#include "Engine/Graphics/Shader/PixelShader.hpp"

namespace CLX
{
	using PixelShaderAsset = Asset<class PixelShader>;
	using PixelShaderAssetHandle = AssetHandle<class PixelShader>;

	enum class ePixelShaderType
	{
		UnlitDefault,
		LitDefault,
		ObjectID,
		FullScreen,
		Line,
		SkyBox
	};

	[[nodiscard]] constexpr std::string_view ToString(ePixelShaderType pixelShaderType)
	{
		switch (pixelShaderType)
		{
		case ePixelShaderType::UnlitDefault:
			return "UnlitDefault";
		case ePixelShaderType::LitDefault:
			return "LitDefault";
		case ePixelShaderType::ObjectID:
			return "ObjectID";
		case ePixelShaderType::FullScreen:
			return "FullScreen";
		case ePixelShaderType::Line:
			return "Line";
		case ePixelShaderType::SkyBox:
			return "SkyBox";
		default:
			throw std::invalid_argument("Invalid argument pixel shader type");
		}
	}

	[[nodiscard]] inline AssetPath GetAssetPath(const ePixelShaderType type)
	{
        return GetShaderAssetPath(std::string(ToString(type)) + std::string("PS.cso"));
	}
}