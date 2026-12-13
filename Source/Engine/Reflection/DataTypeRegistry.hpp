#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <concepts>
#include <type_traits>
#include <typeinfo>
#include <any>
#include <functional>
#include <string_view>
#include <optional>

#include <External/nlohmann/json.hpp>

#include "Engine/CLXSTL/assert.hpp"
#include "Engine/Utility/Algorithm.hpp"
#include "Engine/Utility/Blackboard.hpp"
#include "Engine/Reflection/DataTypeID.hpp"
#include "Engine/Reflection/DataType.hpp"
#include "Engine/Reflection/MemberVariable.hpp"
#include "Engine/Reflection/EditDataFunctions.hpp"
#include "Engine/Reflection/LoadDataFunctions.hpp"
#include "Engine/Reflection/SaveDataFunctions.hpp"
#include "Engine/Reflection/ViewAndEditResult.hpp"

namespace CLX
{

    class DataTypeRegistry;

    template<typename T>
    concept Editable = requires(T & data, const Blackboard & blackboard, const DataTypeMemberVariable* memberData)
    {
        { ViewAndEditValue(data, blackboard, memberData) } -> std::same_as<ViewAndEditResult>;
    };

    template<typename T>
    concept Savable = requires(const T & data, const Blackboard & blackboard)
    {
        { ToJSON(data, blackboard) } -> std::same_as<nlohmann::json>;
    };

    template<typename T>
    concept Loadable = requires(T & data, const nlohmann::json & json, const Blackboard & blackboard)
    {
        { FromJSON(data, json, blackboard) };
    };

    struct MemberMetaData
    {
        std::optional<std::string> customName;
        bool shouldExpose = true;
        bool canEdit = true;
        std::optional<std::any> defaultValue;
        std::optional<std::any> minValue;
        std::optional<std::any> maxValue;
        std::optional<float> editorSpeed;
        DataTypeID dataTypeID;
        DataTypeID ownerDataTypeID;
        std::function<void(void* ownerPtr, void* outPtr)> getFunction;
        std::function<void(void* ownerPtr, const void* newValuePtr)> setFunction;
    };

    class DataTypeRegistry final
    {
    public:

        DataTypeRegistry() = default;

        ViewAndEditResult ViewAndEditData(DataTypeID dataTypeID, void* dataPtr, const Blackboard& blackboard, const DataTypeMemberVariable* memberData = nullptr) const;
        void LoadDataJSON(const DataType& dataType, void* dataPtr, const nlohmann::json& json, const Blackboard& blackboard) const;
        void LoadDataJSON(DataTypeID dataTypeID, void* dataPtr, const nlohmann::json& json, const Blackboard& blackboard) const;
        nlohmann::json SaveDataJSON(const DataType& dataType, const void* dataPtr, const Blackboard& blackboard) const;
        nlohmann::json SaveDataJSON(DataTypeID dataTypeID, const void* dataPtr, const Blackboard& blackboard) const;

        void InplaceAllocateData(DataTypeID dataTypeID, void* destinationPtr) const;
        void CopyConstructData(DataTypeID dataTypeID, void* destinationPtr, const void* sourcePtr) const;
        void CopyAssignData(DataTypeID dataTypeID, void* destinationPtr, const void* sourcePtr) const;
        void MoveConstructData(DataTypeID dataTypeID, void* destinationPtr, void* sourcePtr) const;
        void MoveAssignData(DataTypeID dataTypeID, void* destinationPtr, void* sourcePtr) const;
        void SwapData(DataTypeID dataTypeID, void* dataPtr1, void* dataPtr2) const;
        void DestroyData(DataTypeID dataTypeID, void* dataPtr) const;
        bool EqualsData(DataTypeID dataTypeID, const void* dataPtr1, const void* dataPtr2) const;

        [[nodiscard]] std::any ToAny(DataTypeID dataTypeID, const void* dataPtr) const;
        void FromAny(DataTypeID dataTypeID, void* dataPtr, const std::any& any) const;

        [[nodiscard]] size_t GetDataTypeSize(DataTypeID dataTypeID) const;
        [[nodiscard]] clxstd::InplaceConstructFunction GetInplaceConstructFunction(DataTypeID dataTypeID) const;
        [[nodiscard]] clxstd::DestroyFunction GetDestroyFunction(DataTypeID dataTypeID) const;
        [[nodiscard]] clxstd::CopyAssignFunction GetCopyAssignFunction(DataTypeID dataTypeID) const;

        [[nodiscard]] DataType* Find(DataTypeID dataTypeID);
        [[nodiscard]] const DataType* Find(DataTypeID dataTypeID) const;

        [[nodiscard]] DataTypeID Find(std::string_view name) const;

        template<typename T>
        [[nodiscard]] DataType* Find();

        template<typename T>
        [[nodiscard]] const DataType* Find() const;

        template<typename Filter>
        [[nodiscard]] auto GetDataTypesFiltered(Filter&& filter) const;

        [[nodiscard]] void* GetPropertyPathDataPtr(void* dataPtr, const PropertyPath& propertyPath) const;
        [[nodiscard]] const void* GetPropertyPathDataPtr(const void* dataPtr, const PropertyPath& propertyPath) const;

    public:

        void Assert() const;

        template<typename T>
        void RegisterType(const bool isComponent);

        template<typename MemberType, typename ParentType>
        void RegisterMemberVariable(MemberType ParentType::* variable, const std::string& variableName, const MemberMetaData& memberMetaData);

        void RegisterMemberVariable2(const std::string& variableName, const MemberMetaData& memberMetaData);

    private:

        std::unordered_map<DataTypeID, DataType> mDataTypes;
        std::unordered_map<std::string, DataTypeID> mNameToID;
    };

    template<typename T>
    DataType* DataTypeRegistry::Find()
    {
        return Find(GetDataTypeID<T>());
    }

    template<typename T>
    const DataType* DataTypeRegistry::Find() const
    {
        return Find(GetDataTypeID<T>());
    }

    template<typename Filter>
    auto DataTypeRegistry::GetDataTypesFiltered(Filter&& filter) const
    {
        return mDataTypes | std::views::filter([filter](const auto& p) { return filter(p.second); });
    }

    // Concept that matches std::vector of any type and allocator
    template<typename T>
    concept IsVector = requires
    {
        typename T::value_type;
        requires std::same_as<T, std::vector<typename T::value_type, typename T::allocator_type>>;
    };

    template<typename T>
    void DataTypeRegistry::RegisterType(const bool isComponent)
    {
        const DataTypeID dataTypeID = GetDataTypeID<T>();
        [[maybe_unused]] const bool alreadyExistOrHashCollision = mDataTypes.contains(dataTypeID);

        ASSERT(alreadyExistOrHashCollision == false, "Data type already exists or hash collision occurred");

        std::string name = ConvertTypeIndexNameToPrettyName(typeid(T));
        std::string prettyName = RemoveSubStringIfExist(name, "Component");

        const std::type_info& typeInfo = typeid(T);

        DataTypeID containingValueDataTypeID = InvalidDataTypeID;

        constexpr bool HasContainingValue = requires (T t)
        {
            typename T::value_type;
        };
        if constexpr (HasContainingValue)
        {
            containingValueDataTypeID = GetDataTypeID<typename T::value_type>();
        }

        clxstd::EqualsFunction equalsFunction;
        if constexpr (IsVector<T>)
        {
            using ValueType = typename T::value_type;
            if constexpr (std::equality_comparable<ValueType>)
            {
                equalsFunction = clxstd::CreateEqualsFunction<T>();
            }
        }
        else if constexpr (std::equality_comparable<T>)
        {
            equalsFunction = clxstd::CreateEqualsFunction<T>();
        }

        DataType dataType
        {
            .name = std::move(name),
            .prettyName = std::move(prettyName),
            .inplaceConstruct = clxstd::CreateInplaceConstructFunction<T>(),
            .destroy = clxstd::CreateDestroyFunction<T>(),
            .copyConstruct = clxstd::CreateCopyConstructFunction<T>(),
            .copyAssign = clxstd::CreateCopyAssignFunction<T>(),
            .moveConstruct = clxstd::CreateMoveConstructFunction<T>(),
            .moveAssign = clxstd::CreateMoveAssignFunction<T>(),
            .swap = clxstd::CreateSwapFunction<T>(),
            .equals = equalsFunction,
            .toAny = clxstd::CreateToAnyFunction<T>(),
            .fromAny = clxstd::CreateFromAnyFunction<T>(),
            .size = sizeof(T),
            .alignment = alignof(T),
            .type = std::type_index(typeInfo),
            .containingValueDataTypeID = containingValueDataTypeID,
            .isComponent = isComponent
        };

        if constexpr (Editable<T>)
        {
            dataType.viewAndEdit = [](void* dataPtr, const Blackboard& blackboard, const DataTypeMemberVariable* member) -> ViewAndEditResult
                {
                    T* pointer = reinterpret_cast<T*>(dataPtr);
                    return ViewAndEditValue(*pointer, blackboard, member);
                };
        }

        if constexpr (std::is_fundamental_v<T>)
        {
            dataType.toJSON = [](const void* dataPtr, const Blackboard&) -> nlohmann::json
                {
                    const T* pointer = reinterpret_cast<const T*>(dataPtr);
                    return ::ToJSON(*pointer);
                };
        }
        else if constexpr (Savable<T>)
        {
            dataType.toJSON = [](const void* dataPtr, const Blackboard& blackboard) -> nlohmann::json
                {
                    const T* pointer = reinterpret_cast<const T*>(dataPtr);
                    return ToJSON(*pointer, blackboard);
                };
        }

        if constexpr (std::is_fundamental_v<T>)
        {
            dataType.fromJSON = [](void* dataPtr, const nlohmann::json& json, const Blackboard&)
                {
                    T* pointer = reinterpret_cast<T*>(dataPtr);
                    ::FromJSON(*pointer, json);
                };
        }
        else if constexpr (Loadable<T>)
        {
            dataType.fromJSON = [](void* dataPtr, const nlohmann::json& json, const Blackboard& blackboard)
                {
                    T* pointer = reinterpret_cast<T*>(dataPtr);
                    FromJSON(*pointer, json, blackboard);
                };
        }

        mNameToID[dataType.name] = dataTypeID;
        mDataTypes.emplace(dataTypeID, std::move(dataType));

        if constexpr (!IsVector<T>)
        {
            RegisterType<std::vector<T>>(false);
        }
    }

    template<typename MemberType, typename OwnerType>
    void DataTypeRegistry::RegisterMemberVariable(MemberType OwnerType::* variable, const std::string& variableName, const MemberMetaData& memberMetaData)
    {
        DataTypeMemberVariable member
        {
            .name = variableName,
            .dataTypeID = GetDataTypeID<MemberType>(),
            .memberType = clxstd::get_byte_offset(variable),
            .shouldExpose = memberMetaData.shouldExpose,
            .canEdit = memberMetaData.canEdit,
            .minValue = memberMetaData.minValue,
            .maxValue = memberMetaData.maxValue,
            .editorSpeed = memberMetaData.editorSpeed
        };
        
        if (memberMetaData.customName.has_value())
        {
            member.customName = std::move(memberMetaData.customName.value());
        }
        else
        {
            member.customName = ConvertAndAddSpaceToSubStringWithUpperCase(variableName);
        }

        ASSERT(Find<OwnerType>() != nullptr, "Owner type not found");
        ASSERT(Find<MemberType>() != nullptr, "Member type not found");

        auto& ownerMembers = Find<OwnerType>()->memberVariables;
        auto it = std::ranges::find_if(ownerMembers, [&variableName](const DataTypeMemberVariable& obj) { return obj.name == variableName; });

        if (it == end(ownerMembers))
        {
            ownerMembers.push_back(member);
        }
    }

    inline void DataTypeRegistry::RegisterMemberVariable2(const std::string& variableName, const MemberMetaData& memberMetaData)
    {
        DataTypeMemberVariable member
        {
            .name = variableName,
            .dataTypeID = memberMetaData.dataTypeID,
            .memberType = FunctionMember{ memberMetaData.getFunction, memberMetaData.setFunction },
            .shouldExpose = memberMetaData.shouldExpose,
            .canEdit = memberMetaData.canEdit,
            .minValue = memberMetaData.minValue,
            .maxValue = memberMetaData.maxValue,
            .editorSpeed = memberMetaData.editorSpeed,
        };

        if (memberMetaData.customName.has_value())
        {
            member.customName = memberMetaData.customName.value();
        }
        else
        {
            member.customName = ConvertAndAddSpaceToSubStringWithUpperCase(variableName);
        }

        ASSERT(memberMetaData.ownerDataTypeID != InvalidDataTypeID, "Invalid owner data type ID");

        auto& ownerMembers = Find(memberMetaData.ownerDataTypeID)->memberVariables;
        auto it = std::ranges::find_if(ownerMembers, [&variableName](const DataTypeMemberVariable& obj) { return obj.name == variableName; });

        if (it == end(ownerMembers))
        {
            ownerMembers.push_back(member);
        }
    }
}
