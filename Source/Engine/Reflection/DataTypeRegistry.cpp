#include "Engine/Precompiled/EnginePch.hpp"
#include "Engine/Reflection/DataTypeRegistry.hpp"
#include <External/imgui/imgui.h>
#include "PropertyPath.hpp"
#include "Engine/Utility/Memory/GenericBufferArena.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include <fstream>
#include <stdexcept>

namespace CLX
{

    void DataTypeRegistry::Assert() const
    {
        for (auto& [_, dataType] : mDataTypes)
        {
            const bool hasEditFunction = dataType.viewAndEdit;
            const bool hasSaveFunction = dataType.toJSON;
            const bool hasLoadFunction = dataType.fromJSON;

            const uint8_t n = static_cast<uint8_t>(hasEditFunction) +
                static_cast<uint8_t>(hasSaveFunction) +
                static_cast<uint8_t>(hasLoadFunction);

            if (n != 0 && n != 3)
            {
                ASSERT(false, "DataType must have either all or none of the edit, save, and load functions defined.");
            }
        }
    }

    ViewAndEditResult DataTypeRegistry::ViewAndEditData(const DataTypeID dataTypeID, void* const dataPtr, const Blackboard& blackboard, const DataTypeMemberVariable* memberData) const
    {
        const DataType* dataType = Find(dataTypeID);
        if (dataType == nullptr)
        {
            return ViewAndEditResult{};
        }
        if (dataType->viewAndEdit != nullptr)
        {
            return dataType->viewAndEdit(dataPtr, blackboard, memberData);
        }

        ViewAndEditResult viewAndEditResult;
        for (auto& member : dataType->memberVariables)
        {
            if (!member.shouldExpose)
            {
                continue;
            }

            ImGui::BeginDisabled(!member.canEdit);
            if (std::holds_alternative<clxstd::byte_offset>(member.memberType))
            {
                void* memberDataPtr = dataPtr + std::get<clxstd::byte_offset>(member.memberType);
                Blackboard newBlackboard = blackboard;
                newBlackboard.Insert<Key_VariableName>(member.customName);
                PropertyPath propertyPath = newBlackboard.Get<Key_CurrentPropertyPath>();
                propertyPath.elements.push_back(member.name);
                newBlackboard.Insert<Key_CurrentPropertyPath>(propertyPath);


                ViewAndEditResult result = ViewAndEditData(member.dataTypeID, memberDataPtr, newBlackboard, &member);

                viewAndEditResult.isActive |= result.isActive;
                if (result.isEdited)
                {
                    viewAndEditResult.isEdited = result.isEdited;
                    viewAndEditResult.dataTypeID = member.dataTypeID;
                    viewAndEditResult.dataPtr = dataPtr + std::get<clxstd::byte_offset>(member.memberType);
                    viewAndEditResult.propertyPath = propertyPath;
                    viewAndEditResult.vectorEditOperation = result.vectorEditOperation;
                }
            }
            else
            {
                ASSERT(false, "Path has not been tested");
                const DataType* memberDataType = Find(member.dataTypeID);
                ASSERT(memberDataType != nullptr, "Member data type is not registered");
                void* ownerPtr = dataPtr;
                GenericBufferArena<1028> arena;
                void* allocatedDataPtr = arena.AllocateTypeErased(memberDataType->size, memberDataType->alignment, memberDataType->destroy, memberDataType->copyConstruct, memberDataType->type);
                FunctionMember functionMember = std::get<FunctionMember>(member.memberType);
                functionMember.getFunction(ownerPtr, allocatedDataPtr);
                viewAndEditResult = ViewAndEditData(member.dataTypeID, allocatedDataPtr, blackboard);
            }

            if (viewAndEditResult.isActive)
            {
                //blackboard.Get<Key_ActivePropertyPath>() = blackboard.Get<Key_CurrentPropertyPath>();
            }

            ImGui::EndDisabled();
        }
        return viewAndEditResult;
    }

    void DataTypeRegistry::LoadDataJSON(const DataType& dataType, void* dataPtr, const nlohmann::json& json, const Blackboard& blackboard) const
    {
        if (dataType.fromJSON != nullptr)
        {
            dataType.fromJSON(dataPtr, json, blackboard);
            return;
        }

        for (const DataTypeMemberVariable& member : dataType.memberVariables)
        {
            const DataType* memberDataType = Find(member.dataTypeID);
            if (memberDataType == nullptr)
            {
                continue;
            }

            if (!json.contains(member.name))
            {
                continue;
            }

            void* const memberPtr = dataPtr + std::get<clxstd::byte_offset>(member.memberType);
            const nlohmann::json& memberJSON = json[member.name];
            LoadDataJSON(*memberDataType, memberPtr, memberJSON, blackboard);
        }
    }

    void DataTypeRegistry::LoadDataJSON(const DataTypeID dataTypeID, void* dataPtr, const nlohmann::json& json, const Blackboard& blackboard) const
    {
        const DataType* dataType = Find(dataTypeID);
        if (dataType == nullptr)
        {
            return;
        }

        LoadDataJSON(*dataType, dataPtr, json, blackboard);
    }

    nlohmann::json DataTypeRegistry::SaveDataJSON(const DataType& dataType, const void* dataPtr, const Blackboard& blackboard) const
    {
        if (dataType.toJSON != nullptr)
        {
            return dataType.toJSON(dataPtr, blackboard);
        }

        nlohmann::json json;

        for (const DataTypeMemberVariable& member : dataType.memberVariables)
        {
            const DataType* memberDataType = Find(member.dataTypeID);
            if (memberDataType == nullptr)
            {
                continue;
            }

            const void* const memberPtr = dataPtr + std::get<clxstd::byte_offset>(member.memberType);
            json[member.name] = SaveDataJSON(*memberDataType, memberPtr, blackboard);
        }

        return json;
    }

    nlohmann::json DataTypeRegistry::SaveDataJSON(const DataTypeID dataTypeID, const void* dataPtr, const Blackboard& blackboard) const
    {
        const DataType* dataType = Find(dataTypeID);
        if (dataType == nullptr)
        {
            return {};
        }

        return SaveDataJSON(*dataType, dataPtr, blackboard);
    }

    void DataTypeRegistry::InplaceAllocateData(DataTypeID dataTypeID, void* dataPtr) const
    {
        mDataTypes.at(dataTypeID).inplaceConstruct(dataPtr);
    }

    void DataTypeRegistry::CopyConstructData(DataTypeID dataTypeID, void* destination, const void* source) const
    {
        mDataTypes.at(dataTypeID).copyConstruct(destination, source);
    }

    void DataTypeRegistry::CopyAssignData(DataTypeID dataTypeID, void* destination, const void* source) const
    {
        mDataTypes.at(dataTypeID).copyAssign(destination, source);
    }

    void DataTypeRegistry::MoveConstructData(DataTypeID dataTypeID, void* destination, void* source) const
    {
        mDataTypes.at(dataTypeID).moveConstruct(destination, source);
    }

    void DataTypeRegistry::MoveAssignData(DataTypeID dataTypeID, void* destination, void* source) const
    {
        mDataTypes.at(dataTypeID).moveAssign(destination, source);
    }

    void DataTypeRegistry::SwapData(DataTypeID dataTypeID, void* dataPtr1, void* dataPtr2) const
    {
        mDataTypes.at(dataTypeID).swap(dataPtr1, dataPtr2);
    }

    void DataTypeRegistry::DestroyData(DataTypeID dataTypeID, void* dataPtr) const
    {
        mDataTypes.at(dataTypeID).destroy(dataPtr);
    }

    bool DataTypeRegistry::EqualsData(DataTypeID dataTypeID, const void* dataPtr1, const void* dataPtr2) const
    {
        const DataType* dataType = Find(dataTypeID);
        if (dataType == nullptr)
        {
            throw std::runtime_error("Data Type is not registered");
        }
        if (clxstd::EqualsFunction equalsFunction = dataType->equals)
        {
            return equalsFunction(dataPtr1, dataPtr2);
        }

        for (auto& member : dataType->memberVariables)
        {
            ASSERT(Find(member.dataTypeID) != nullptr, "Member data type is not registered");
            const void* memberDataPtr1 = dataPtr1 + std::get<clxstd::byte_offset>(member.memberType);
            const void* memberDataPtr2 = dataPtr2 + std::get<clxstd::byte_offset>(member.memberType);
            if (!EqualsData(member.dataTypeID, memberDataPtr1, memberDataPtr2))
            {
                return false;
            }
        }

        return true;
    }

    std::any DataTypeRegistry::ToAny(DataTypeID dataTypeID, const void* dataPtr) const
    {
        return Find(dataTypeID)->toAny(dataPtr);
    }

    void DataTypeRegistry::FromAny(DataTypeID dataTypeID, void* dataPtr, const std::any& any) const
    {
        Find(dataTypeID)->fromAny(dataPtr, any);
    }

    size_t DataTypeRegistry::GetDataTypeSize(DataTypeID dataTypeID) const
    {
        return mDataTypes.at(dataTypeID).size;
    }

    clxstd::InplaceConstructFunction DataTypeRegistry::GetInplaceConstructFunction(DataTypeID dataTypeID) const
    {
        return mDataTypes.at(dataTypeID).inplaceConstruct;
    }

    clxstd::DestroyFunction DataTypeRegistry::GetDestroyFunction(DataTypeID dataTypeID) const
    {
        return mDataTypes.at(dataTypeID).destroy;
    }

    clxstd::CopyAssignFunction DataTypeRegistry::GetCopyAssignFunction(DataTypeID dataTypeID) const
    {
        return mDataTypes.at(dataTypeID).copyAssign;
    }

    DataType* DataTypeRegistry::Find(DataTypeID dataTypeID)
    {
        auto it = mDataTypes.find(dataTypeID);
        if (it == mDataTypes.end())
        {
            return nullptr;
        }
        return &it->second;
    }

    const DataType* DataTypeRegistry::Find(DataTypeID dataTypeID) const
    {
        auto it = mDataTypes.find(dataTypeID);
        if (it == mDataTypes.end())
        {
            return nullptr;
        }
        return &it->second;
    }

    DataTypeID DataTypeRegistry::Find(std::string_view name) const
    {
        auto it = mNameToID.find(std::string(name));
        if (it == mNameToID.end())
        {
            return InvalidDataTypeID;
        }

        return it->second;
    }

    void* DataTypeRegistry::GetPropertyPathDataPtr(void* dataPtr, const PropertyPath& propertyPath) const
    {
        auto findMember = [&](DataTypeID dataTypeID, std::string_view name) -> std::optional<DataTypeMemberVariable>
            {
                auto members = mDataTypes.at(dataTypeID).memberVariables;
                auto result = std::ranges::find_if(members,
                    [&name](const DataTypeMemberVariable& member)
                    { 
                        return member.name == name; 
                    }
                );
                if (result == members.end())
                {
                    return std::nullopt;
                }
                return *result;
            };

        clxstd::byte_offset byteOffset{ 0 };
        for (const auto& element : propertyPath.elements)
        {
            if (std::holds_alternative<std::string_view>(element))
            {
                const std::string_view memberName = std::get<std::string_view>(element);
                const auto member = findMember(propertyPath.dataTypeID, memberName);
                if (!member.has_value())
                {
                    ASSERT(false, "Member not found in data type.");
                }

                byteOffset += std::get<clxstd::byte_offset>(member->memberType);
                
            }
            else
            {
                ASSERT(false, "Indexing into vectors or arrays is not yet supported.");
            }
        }

        return dataPtr + byteOffset;
    }

    const void* DataTypeRegistry::GetPropertyPathDataPtr(const void* dataPtr, const PropertyPath& propertyPath) const
    {
        return const_cast<const void*>(GetPropertyPathDataPtr(const_cast<void*>(dataPtr), propertyPath));
    }
}
