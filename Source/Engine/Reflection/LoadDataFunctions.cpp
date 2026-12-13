#include "Engine/Precompiled/EnginePch.hpp"
#include "LoadDataFunctions.hpp"
#include "Engine/Utility/Win/WinConsole.hpp"
#include "Engine/Utility/Camera.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/Reflection/DataTypeRegistry.hpp"
#include "Engine/Graphics/GraphicsConstants.hpp"
#include "Engine/Reflection/VariantReflection.hpp"
#include "Engine/Math/RotationMath.hpp"
#include <filesystem>

namespace CLX
{
    void LoadDataPtr(DataTypeID dataTypeID, void* dataPtr, const nlohmann::json& json, const Blackboard& blackboard)
    {
        blackboard.Get<Key_DataTypeRegistry>().LoadDataJSON(dataTypeID, dataPtr, json, blackboard);
    }
}

void FromJSON(bool& value, const nlohmann::json& json)
{
    value = json;
}

void FromJSON(char& value, const nlohmann::json& json)
{
    int8_t temp = json;
    value = static_cast<char>(temp);
}

void FromJSON(int8_t& value, const nlohmann::json& json)
{
    value = json;
}

void FromJSON(uint8_t& value, const nlohmann::json& json)
{
    value = json;
}

void FromJSON(int32_t& value, const nlohmann::json& json)
{
    value = json;
}

void FromJSON(uint32_t& value, const nlohmann::json& json)
{
    value = json;
}

void FromJSON(int64_t& value, const nlohmann::json& json)
{
    value = json;
}

void FromJSON(uint64_t& value, const nlohmann::json& json)
{
    value = json;
}

void FromJSON(float& value, const nlohmann::json& json)
{
    value = json;
}

void FromJSON(double& value, const nlohmann::json& json)
{
    value = json;
}

namespace std
{
    void FromJSON(std::string& value, const nlohmann::json& json)
    {
        value = json;
    }
}

namespace CLX
{

    void FromJSON(Transform& transform, const nlohmann::json& json)
    {
        const auto& data = json;

        Point3f position;
        position.x = data["Position"]["x"];
        position.y = data["Position"]["y"];
        position.z = data["Position"]["z"];

        Rotatorf rotation;
        rotation.Pitch().value() = data["Rotation"]["x"];
        rotation.Yaw().value() = data["Rotation"]["y"];
        rotation.Roll().value() = data["Rotation"]["z"];

        Vector3f scale;
        scale.x = data["Scale"]["x"];
        scale.y = data["Scale"]["y"];
        scale.z = data["Scale"]["z"];

        transform.SetScale(scale);
        transform.SetRotation(ToRotationMatrix(rotation));
        transform.SetPosition(position);
    }

    void FromJSON(Color& color, const nlohmann::json& json)
    {
        color.r = json.at("r");
        color.g = json.at("g");
        color.b = json.at("b");
        color.a = json.at("a");
    }

    void FromJSON(RGBColor& color, const nlohmann::json& json)
    {
        color.r = json.at("r");
        color.g = json.at("g");
        color.b = json.at("b");
    }

    void FromJSON(EntityID& entityID, const nlohmann::json& json, const Blackboard& blackboard)
    {
        if (json.is_null())
        {
            entityID = InvalidEntityID;
            return;
        }

        const auto& entityMap = blackboard.Get<Key_EntitySerializationMap>();
        
        EntitySerializationID entitySerializationID;
        ::FromJSON(entitySerializationID.value, json);
        entityID = entityMap.at(entitySerializationID);
    }

    void FromJSON(PointLight& pointLight, const nlohmann::json& json)
    {
        FromJSON(pointLight.color, json.at("Color"));
        pointLight.intensity = json.at("Intensity");
        pointLight.range = json.at("Range");
    }

    void FromJSON(DirectionalLight& directionalLight, const nlohmann::json& json)
    {
        FromJSON(directionalLight.direction, json.at("Direction"));
        FromJSON(directionalLight.color, json.at("Color"));
        directionalLight.intensity = json.at("Intensity");
    }

    void FromJSON(Camera& camera, const nlohmann::json& json)
    {
        const Dimension2u resolution = Dimension2u(1600, 900);
        const float aspectRatio = ToAspectRatio(resolution);
        Point3f position;
        position.x = json["Position"]["x"];
        position.y = json["Position"]["y"];
        position.z = json["Position"]["z"];

        camera.SetAspectRatio(aspectRatio);
        camera.SetPosition(position);
        camera.SetHorizontalFOV(Radiansf(json["HorizontalFoV"]));
        camera.SetNearPlane(json["NearPlane"]);
        camera.SetFarPlane(json["FarPlane"]);
    }

    void FromJSON(Shape& shape, const nlohmann::json& json, const Blackboard& blackboard)
    {
        std::string type = json.at("Type").get<std::string>();
        const DataTypeRegistry& dataTypeRegistry = blackboard.Get<Key_DataTypeRegistry>();
        SetVariantTypeFiltered(shape, [&dataTypeRegistry, &type](const DataTypeID dataTypeID)
            {
                return dataTypeRegistry.Find(dataTypeID)->name == type;
            });
    }

    constexpr std::string_view GetNameBySlot(const std::size_t slot)
    {
        switch (slot)
        {
        case TextureSlots::Albedo:
            return "Albedo";
        case TextureSlots::Normal:
            return "Normal";
        case TextureSlots::Material:
            return "Material";
        default:
            throw std::out_of_range("Invalid texture slot index");
        }
    }

    static void CustomFromJSON(std::array<TextureAssetID, 3>& textureAssets, const nlohmann::json& json, AssetManager& assetManager)
    {

        auto load = [&textureAssets, &assetManager](const std::filesystem::path& texturePath, const std::size_t index) -> std::tuple<bool, std::filesystem::path>
            {
                const std::filesystem::path absolutePath = std::filesystem::absolute(SIMPLE_DIR_ASSETS / texturePath);
                if (!absolutePath.empty() && std::filesystem::exists(absolutePath))
                {
                    const TextureAssetID textureAssetID = assetManager.GetAssetID<Texture>(AssetPath::FromPath(absolutePath));
                    if (textureAssetID == InvalidAssetID)
                    {
                        return { false, absolutePath };
                    }
                    textureAssets[index] = textureAssetID;
                    return { true, "" };
                }

                return { false, absolutePath };
            };

        for (std::size_t i = 0; i < textureAssets.size(); ++i)
        {
            const std::filesystem::path path = json[GetNameBySlot(i)];
            auto [isValidFile, loadFailureText] = load(path, i);

            if (!isValidFile)
            {
                auto textureAssetID = assetManager.GetAssetID<Texture>(GetAssetPath(eTextureType::Default_Albedo));
                ASSERT(textureAssetID != InvalidAssetID, "Default texture asset not found in asset manager");
                textureAssets[i] = textureAssetID;
                const std::string text = "Texture Error: Could not find file at " + loadFailureText.string() + ". Default Texture has replaced.";
                Console::Print(text, ConsoleTextColor::Red);
            }
        }
    }

    void CustomFromJSON(std::array<TextureAssetID, 3>& textureAssets, const nlohmann::json& json, const Blackboard& blackboard)
    {
        CustomFromJSON(textureAssets, json, blackboard.Get<Key_AssetManager>());
    }
}