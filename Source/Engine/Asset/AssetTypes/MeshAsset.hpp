#pragma once
#include <string_view>
#include <stdexcept>

#include "Engine/Asset/Asset.hpp"
#include "Engine/Asset/AssetHandle.hpp"
#include "Engine/Asset/AssetPath.hpp"

#include "Engine/Graphics/Mesh/Mesh.hpp"

namespace CLX
{
	using MeshAsset = Asset<class Mesh>;
	using MeshAssetHandle = AssetHandle<class Mesh>;

	enum class ePrimitiveShape
	{
		Cube,
		Pyramid,
		Plane,
		Sphere,
		SkyBox
	};

	[[nodiscard]] constexpr std::string_view ToString(const ePrimitiveShape type)
	{
		switch (type)
		{
		case ePrimitiveShape::Cube:
			return "Primitive Cube";
		case ePrimitiveShape::Pyramid:
			return "Primitive Pyramid";
		case ePrimitiveShape::Plane:
			return "Primitive Plane";
		case ePrimitiveShape::Sphere:
			return "Primitive Sphere";
		case ePrimitiveShape::SkyBox:
			return "Primitive SkyBox";
		default:
			throw std::invalid_argument("Invalid primitive shape type");
			break;
		}
	}

	[[nodiscard]] inline AssetPath GetAssetPath(const ePrimitiveShape type)
	{
		return AssetPath::FromPath(std::string(ToString(type)) + std::string("Mesh"));
	}
}