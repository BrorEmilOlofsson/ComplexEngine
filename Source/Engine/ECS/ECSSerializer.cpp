#include "Engine/Precompiled/EnginePch.hpp"
#include "ECSSerializer.hpp"
#include "Engine/ECS/EntityComposition.hpp"
#include "Engine/Reflection/DataTypeRegistry.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include <fstream>
#include <ranges>
#include <algorithm>

namespace CLX
{

    static void SaveComponents(ECS::ConstEntityView entityView, nlohmann::ordered_json& entityJson, const Blackboard& blackboard)
    {
        const DataTypeRegistry& dataTypeRegistry = blackboard.Get<Key_DataTypeRegistry>();
        std::size_t componentCount = 0;

        for (auto [typeInfo, componentPtr] : entityView)
        {
            const DataType* componentDataType = dataTypeRegistry.Find(GetDataTypeID(typeInfo));

            nlohmann::ordered_json& componentJson = entityJson["Components"][componentCount];

            componentJson["Name"] = componentDataType->name;
            componentJson["Properties"] = dataTypeRegistry.SaveDataJSON(*componentDataType, componentPtr, blackboard);

            ++componentCount;
        }
    }

    void SaveECS(const ECS& ecs, nlohmann::ordered_json& json, const Blackboard& blackboard)
    {
        Blackboard newBlackboard = blackboard;
        newBlackboard.Insert<Key_CurrentECSConst>(ecs);

        auto& entityIDsJSON = json["EntityIDs"];
        for (auto entityView : ecs.ViewEntities())
        {
            entityIDsJSON.emplace_back(entityView.GetSerializationID().value);
        }

        auto& entitiesJSON = json["Entities"];

        std::size_t i = 0;
        for (auto entityView : ecs.ViewEntities())
        {
            nlohmann::ordered_json& entityJson = entitiesJSON[i];
            entityJson["SID"] = entityView.GetSerializationID().value;

            SaveComponents(entityView, entityJson, newBlackboard);
            i++;
        }
    }

    [[nodiscard]] static bool IsJSONDataDifferentFromPropertyData(const std::span<const DataTypeMemberVariable> members, nlohmann::json& memberJson)
    {
        if (members.size() == memberJson.size())
        {
            return false;
        }

        auto propertyItems = memberJson.items();

        std::vector<std::string> itemKeys;
        std::vector<std::string> allPropertyKeys;

        for (auto& keyName : propertyItems)
        {
            itemKeys.emplace_back(keyName.key());
        }

        for (auto& keyName : members)
        {
            allPropertyKeys.emplace_back(keyName.name);
        }

        auto missingKeys = itemKeys | std::views::filter([&allPropertyKeys](const std::string& str) -> bool { return std::ranges::find(allPropertyKeys, str) == allPropertyKeys.end(); });
        nlohmann::json allProperties = memberJson;

        for (auto& missingKey : missingKeys)
        {
            allProperties.erase(missingKey);
        }

        memberJson = allProperties;

        return true;
    }

    static void EraseMissingElementFromJSON(const nlohmann::json& jsonData, const std::filesystem::path& absolutePath, const std::size_t entityIndex, const size_t componentIndex)
    {
        nlohmann::json newData = jsonData;
        auto& entityJson = newData["Entities"][entityIndex];

        nlohmann::json entityComponentJson = entityJson;
        entityComponentJson["Components"].erase(componentIndex);

        entityJson = entityComponentJson;
        newData["Entities"][entityIndex] = entityJson;

        std::ofstream writeFile(absolutePath);
        assert(writeFile.is_open() && "Failed to open the file");

        writeFile << newData;
        writeFile.close();
    }

    void HandleSerializationID(EntitySerializationIDGenerator& entityIDGenerator, const EntitySerializationID& loadedSerializationID)
    {
        std::optional<clxstd::bounds<uint64_t>> usedSerializationIDBounds = entityIDGenerator.GetUsedIDBounds();
        if (usedSerializationIDBounds)
        {
            if (usedSerializationIDBounds->contains(loadedSerializationID.value) && entityIDGenerator.IsIDUsed(loadedSerializationID))
            {
                ASSERT(false, "Duplicate serialization ID detected");
            }
            else
            {
                usedSerializationIDBounds->expand_to_contain(loadedSerializationID.value);
            }
        }
        else
        {
            entityIDGenerator.SetUsedIDBounds(clxstd::bounds<uint64_t>::from_min_and_max(loadedSerializationID.value, loadedSerializationID.value));
        }
    }

    bool LoadECS(ECS& ecs, const nlohmann::json& jsonData, const std::filesystem::path& path, const Blackboard& blackboard)
    {
        PROFILER_FUNCTION(profiler::colors::Brick);

        const DataTypeRegistry& dataTypeRegistry = blackboard.Get<Key_DataTypeRegistry>();
        bool shouldUpdateJSON = false;

        std::unordered_map<EntitySerializationID, EntityID> serializationIDToEntityIDMap;

        for (uint64_t sid : jsonData["EntityIDs"])
        {
            EntitySerializationID loadedSerializationID{ sid };
            EntityID entityID = ecs.CreateEntity(loadedSerializationID);
            serializationIDToEntityIDMap.emplace(loadedSerializationID, entityID);
        }

        Blackboard newBlackboard = blackboard;
        newBlackboard.Insert<Key_EntitySerializationMap>(serializationIDToEntityIDMap);

        const nlohmann::json& entitiesJson = jsonData["Entities"];


        for (size_t i = 0; i < entitiesJson.size(); ++i)
        {
            const nlohmann::json& entityData = entitiesJson[i];
            const EntitySerializationID loadedSerializationID = { entityData["SID"] };

            const EntityID mappedEntityID = serializationIDToEntityIDMap.at(loadedSerializationID);

            const auto& componentsJson = entityData["Components"];

            for (size_t j = 0; j < componentsJson.size(); ++j)
            {
                const nlohmann::json& componentDataJSON = componentsJson[j];

                const std::string componentName = componentDataJSON["Name"];
                const DataTypeID dataTypeID = dataTypeRegistry.Find(componentName);
                if (dataTypeID == InvalidDataTypeID)
                {
                    EraseMissingElementFromJSON(jsonData, path, i, j);
                    continue;
                }

                const ECSRegistry& registry = ecs.GetRegistry();
                const std::vector<DataTypeMemberVariable>& componentProperties = dataTypeRegistry.Find(dataTypeID)->memberVariables;
                void* componentPointer = registry.GetComponentType(dataTypeID.typeIndex).addComponentFunction(ecs, mappedEntityID, nullptr);

                nlohmann::json membersJSON = componentDataJSON["Properties"];

                if (IsJSONDataDifferentFromPropertyData(componentProperties, membersJSON))
                {
                    shouldUpdateJSON = true;
                }

                dataTypeRegistry.LoadDataJSON(dataTypeID, componentPointer, membersJSON, newBlackboard);
            }
        }

        return shouldUpdateJSON;
    }

    static void SaveEntityComposition(const std::filesystem::path& path, const EntityComposition& entityComposition, const Blackboard& blackboard)
    {
        nlohmann::ordered_json json;


        std::filesystem::path absolutePath = std::filesystem::absolute(path);
        std::filesystem::create_directories(absolutePath.parent_path());
        std::ofstream writeFile(absolutePath, std::ios::out);

        if (!writeFile.is_open())
        {
            return;
        }
        const ECS& ecs = entityComposition.GetECS();
        SaveECS(ecs, json, blackboard);

        writeFile << json;

    }

    void SaveEntityCompositionAsset(const EntityCompositionAssetID assetID, AssetManager& assetManager, const Blackboard& blackboard)
    {
        if (assetID != InvalidAssetID)
        {
            auto path = assetManager.GetPathFromID(assetID);
            ASSERT(path.has_value(), "Asset path not found");
            auto entityCompositionOpt = assetManager.GetAsset<EntityComposition>(assetID);
            ASSERT(entityCompositionOpt.has_value(), "EntityComposition not found");
            auto& entityComposition = entityCompositionOpt.value().get();
            Blackboard newBlackboard = blackboard;
            newBlackboard.Insert<Key_CurrentECS>(entityComposition.GetECS());
            SaveEntityComposition(path.value().GetPath(), entityComposition, newBlackboard);
        }
    }

    std::optional<EntityComposition> LoadEntityComposition(const std::filesystem::path& path, const ECSRegistry& ecsRegistry,
        EntitySerializationIDGenerator& idGenerator, ECSManager& ecsManager, const Blackboard& blackboard)
    {
        if (!std::filesystem::exists(path))
        {
            return std::nullopt;
        }


        std::ifstream file(path);

        if (!file.is_open())
        {
            return std::nullopt;
        }
        nlohmann::json json = nlohmann::json::parse(file);

        ECSID ecsID = ecsManager.CreateECS(ecsRegistry, idGenerator);
        ECSOwningHandle ecsOwningHandle(ecsManager, ecsID);
        LoadECS(ecsOwningHandle.Get(), json, path, blackboard);

        EntityID rootEntity = EntityID{ 0, 0 };

        EntityComposition entityComposition(ecsOwningHandle, rootEntity);

        return entityComposition;
    }
}