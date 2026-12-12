#pragma once
#include <string_view>
#include <stdexcept>

#include "Engine/Asset/AssetPath.hpp"
#include "Engine/Asset/AssetTypes/VertexShaderAsset.hpp"

namespace CLX
{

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