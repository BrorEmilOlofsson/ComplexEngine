#pragma once
#include <filesystem>
#include <optional>
#include <string_view>
#include <stdexcept>

#include "Engine/Asset/Asset.hpp"
#include "Engine/Asset/AssetHandle.hpp"
#include "Engine/Asset/AssetPath.hpp"

#include "Engine/Graphics/Texture/Texture.hpp"

namespace CLX
{

	using TextureAsset = Asset<class Texture>;
	using TextureAssetHandle = AssetHandle<class Texture>;

	enum class eTextureType
	{
		Default,
		Default_Albedo,
		Default_Normal,
		Default_Material,
		Simple,
		DirectionalLight
	};

	enum class eIconType
	{
		FBX,
		Folder,
		CubeMap,
		PNG,
		JPG,
		OBJ,
		MP3,
		Scene,
		Cursor,
		FlyScript,
		Unknown
	};

	constexpr std::optional<eIconType> ToIconType(const std::string_view str)
	{
		if (str.empty() || str[0] != '.')
		{
			return eIconType::Folder;
		}
		else if (str == ".fbx")
		{
			return eIconType::FBX;
		}
		else if (str == ".scene")
		{
			return eIconType::Scene;
		}
		else if (str == ".png")
		{
			return eIconType::PNG;
		}
		else if (str == ".jpg")
		{
			return eIconType::JPG;
		}
		else if (str == ".obj")
		{
			return eIconType::OBJ;
		}
		else if (str == ".mp3")
		{
			return eIconType::MP3;
		}
		else if (str == ".cur")
		{
			return eIconType::Cursor;
		}
		else if (str == ".fly")
		{
			return eIconType::FlyScript;
		}

		return std::nullopt;
	}

	enum class eSkyBox
	{
		DayCloud,
		NightStar,
		DayGrassland,
		AutumnForest,
		TGA_Skansen
	};

	[[nodiscard]] inline AssetPath GetAssetPath(const eTextureType type)
	{
		auto getPath = [](const std::filesystem::path& relativePath)
			{
				return AssetPath::FromPath("Textures\\" / relativePath);
			};
		switch (type)
		{
		case eTextureType::Default:
			return getPath("T_SimpleTexture_C.dds");
		case eTextureType::Default_Albedo:
			return getPath("Materials\\T_DefaultMaterial_C.dds");
		case eTextureType::Default_Normal:
			return getPath("Materials\\T_DefaultMaterial_N.dds");
		case eTextureType::Default_Material:
			return getPath("Materials\\T_DefaultMaterial_M.dds");
		case eTextureType::Simple:
			return getPath("T_Hamster_C.dds");
		case eTextureType::DirectionalLight:
			return getPath("T_Sunlight_C.dds");
		}

        throw std::invalid_argument("Invalid argument texture type");
	}

	[[nodiscard]] inline AssetPath GetAssetPath(const eSkyBox skyBox)
	{
		auto getPath = [](const std::filesystem::path& relativePath)
		{
				return AssetPath::FromPath("Textures\\Cubemaps" / relativePath);
		};
		switch (skyBox)
		{
		case eSkyBox::DayCloud:
			return getPath("T_DayCloud_E.dds");
		case eSkyBox::NightStar:
			return getPath("T_NightStars_E.dds");
		case eSkyBox::DayGrassland:
			return getPath("T_CloudAnime_E.dds");
		case eSkyBox::AutumnForest:
			return getPath("T_AutumnForest_E.dds");
		case eSkyBox::TGA_Skansen:
			return getPath("T_Skansen_E.dds");
		}
        throw std::invalid_argument("Invalid argument skybox type");
	}


	[[nodiscard]] inline AssetPath GetAssetPath(const eIconType iconType)
	{
		auto getPath = [](const std::filesystem::path& relativePath)
			{
				return AssetPath::FromPath("Textures\\Icons_Editor" / relativePath);
			};
		switch (iconType)
		{
		case eIconType::FBX:
			return getPath("Icon_FBX.dds");
		case eIconType::Folder:
			return getPath("Icon_Folder.dds");
		case eIconType::CubeMap:
			return getPath("Icon_CubeMap.dds");
		case eIconType::PNG:
			return getPath("Icon_PNG.dds");
		case eIconType::JPG:
			return getPath("Icon_JPG.dds");
		case eIconType::OBJ:
			return getPath("Icon_OBJ.dds");
		case eIconType::MP3:
			return getPath("Icon_MP3.dds");
		case eIconType::Scene:
			return getPath("Icon_Scene.dds");
		case eIconType::Cursor:
			return getPath("Icon_Cursor.dds");
		case eIconType::FlyScript:
			return getPath("Icon_FlyScript.dds");
		case eIconType::Unknown:
			return getPath("Icon_Question.dds");
		}
        throw std::invalid_argument("Invalid argument icon type");
	}
}