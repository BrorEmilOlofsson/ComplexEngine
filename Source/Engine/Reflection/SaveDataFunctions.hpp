#pragma once
#include <string>
#include <array>
#include <vector>
#include <type_traits>
#include <concepts>
#include <utility>

#include <External/nlohmann/json.hpp>

#include "Engine/CLXSTL/fixed_string.hpp"

#include "Engine/Math/Angle.hpp"
#include "Engine/Math/Vector2.hpp"
#include "Engine/Math/Vector3.hpp"
#include "Engine/Math/Vector4.hpp"
#include "Engine/Math/UnitVector2.hpp"
#include "Engine/Math/UnitVector3.hpp"
#include "Engine/Math/Point2.hpp"
#include "Engine/Math/Point3.hpp"
#include "Engine/Math/Transform3.hpp"
#include "Engine/Utility/Color.hpp"
#include "Engine/Utility/RGBColor.hpp"
#include "Engine/Math/Shapes/AABB2.hpp"
#include "Engine/Math/Shapes/AABB3.hpp"
#include "Engine/Math/Shapes/Cylinder.hpp"
#include "Engine/ECS/EntityID.hpp"
#include "Engine/Reflection/DataTypeID.hpp"
#include "Engine/Graphics/Light/PointLight.hpp"
#include "Engine/Graphics/Light/DirectionalLight.hpp"
#include "Engine/Math/Shapes/Shape.hpp"
#include "Engine/Utility/Camera.hpp"
#include "Engine/Asset/AssetID.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"
#include "Engine/Asset/AssetManager.hpp"

[[nodiscard]] nlohmann::json ToJSON(const bool& value);
[[nodiscard]] nlohmann::json ToJSON(const char& value);
[[nodiscard]] nlohmann::json ToJSON(const int& value);
[[nodiscard]] nlohmann::json ToJSON(const unsigned int& value);
[[nodiscard]] nlohmann::json ToJSON(const float& value);

namespace std
{
	[[nodiscard]] nlohmann::json ToJSON(const std::string& value);
}

namespace CLX
{
	[[nodiscard]] nlohmann::json SaveDataPtr(const DataTypeID dataTypeID, const void* dataPtr, const Blackboard& blackboard);

	[[nodiscard]] nlohmann::json ToJSON(const Transform& transform);

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const Vector2<T>& vector)
	{
		nlohmann::json json;

		json["x"] = vector.x;
		json["y"] = vector.y;

		return json;
	}

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const Vector3<T>& vector)
	{
		nlohmann::json json;


		json["x"] = vector.x;
		json["y"] = vector.y;
		json["z"] = vector.z;

		return json;
	}

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const Vector4<T>& vector)
	{
		nlohmann::json json;

		json["x"] = vector.x;
		json["y"] = vector.y;
		json["z"] = vector.z;
		json["w"] = vector.w;

		return json;
	}

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const Point2<T>& point)
	{
		nlohmann::json json;

		json["x"] = point.x;
		json["y"] = point.y;

		return json;
	}

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const Point3<T>& point)
	{
		nlohmann::json json;

		json["x"] = point.x;
		json["y"] = point.y;
		json["z"] = point.z;

		return json;
	}

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const UnitVector2<T>& vector)
	{
		nlohmann::json json;

		json["x"] = vector.X();
		json["y"] = vector.Y();

		return json;
	}

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const UnitVector3<T>& vector)
	{
		nlohmann::json json;

		json["x"] = vector.X();
		json["y"] = vector.Y();
		json["z"] = vector.Z();

		return json;
	}

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const AABB2<T>& aabb)
	{
		nlohmann::json json;

		json["Min"] = ToJSON(aabb.get_min());
		json["Max"] = ToJSON(aabb.get_max());

		return json;
	}

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const AABB3<T>& aabb)
	{
		nlohmann::json json;

		json["Min"] = ToJSON(aabb.get_min());
		json["Max"] = ToJSON(aabb.get_max());

		return json;
	}

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const Cylinder<T>& cylinder)
	{
		nlohmann::json json;
		json["Center"] = ToJSON(cylinder.GetCenter());
		json["Axis"] = ToJSON(cylinder.GetAxis());
		json["Radius"] = ::ToJSON(cylinder.GetRadius().value());
		json["Height"] = ::ToJSON(cylinder.GetHeight());
		return json;
    }

	[[nodiscard]] nlohmann::json ToJSON(const Color& color);
	[[nodiscard]] nlohmann::json ToJSON(const RGBColor& color);

	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const Radians<T>& radians)
	{
		return ::ToJSON(radians.value());
	}
	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const Degrees<T>& degrees)
	{
		return ::ToJSON(degrees.value());
	}

	[[nodiscard]] nlohmann::json ToJSON(const EntityID& entityID, const Blackboard& blackboard);

	[[nodiscard]] nlohmann::json ToJSON(const PointLight& pointlight);
	[[nodiscard]] nlohmann::json ToJSON(const DirectionalLight& directionalLight);
	[[nodiscard]] nlohmann::json ToJSON(const Camera& camera);
    [[nodiscard]] nlohmann::json ToJSON(const Shape& shape, const Blackboard& blackboard);

	template<typename T>
	[[nodiscard]] inline nlohmann::json ToJSON(const AssetID<T>& assetID)
	{
		nlohmann::json value = assetID.value;
        return value;
	}

	[[nodiscard]] nlohmann::json CustomToJSON(const std::array<TextureAssetID, 3>& textureAssets, AssetManager& assetManager);

	template<typename T, size_t N>
	[[nodiscard]] nlohmann::json ToJSON(const std::array<T, N>& value, const Blackboard& blackboard)
	{
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
        return CustomToJSON(value, assetManager);
	}

	template<typename T> requires std::is_enum_v<T>
	[[nodiscard]] nlohmann::json ToJSON(const T& value)
	{
		return ::ToJSON(std::to_underlying(value));
	}

	template<typename T>
	concept NormalSavable = requires(const T & value)
	{
		{ ToJSON(value) } -> std::same_as<nlohmann::json>;
	};

    template<NormalSavable T>
	[[nodiscard]] nlohmann::json ToJSON(const T& value, const Blackboard&)
	{
        return ToJSON(value);
	}
}

namespace std
{
	template<typename T>
	[[nodiscard]] nlohmann::json ToJSON(const std::vector<T>& vector, const CLX::Blackboard& blackboard)
	{
		nlohmann::json arrayJson = nlohmann::json::array();
		for (const T& data : vector)
		{
			nlohmann::json element = CLX::SaveDataPtr(CLX::GetDataTypeID<T>(), &data, blackboard);

			arrayJson.push_back(std::move(element));
		}
		return arrayJson;
	}
}

namespace clxstd
{

    template<size_t N>
    [[nodiscard]] nlohmann::json ToJSON(const fixed_string<N>& fixedString)
    {
        return std::string(fixedString.view());
    }
}
