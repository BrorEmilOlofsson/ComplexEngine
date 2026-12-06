#pragma once
#include <string>
#include <vector>
#include <limits>
#include <typeindex>
#include <any>

#include <External/nlohmann/json.hpp>

#include "Engine/Reflection/DataTypeID.hpp"
#include "Engine/Reflection/MemberVariable.hpp"
#include "Engine/Reflection/ViewAndEditResult.hpp"
#include "Engine/Utility/Blackboard.hpp"
#include "Engine/CLXSTL/fundamental_function_definitions.hpp"

namespace CLX
{

    class DataType final
    {
    public:
        std::string name;
        std::string prettyName;
        std::vector<DataTypeMemberVariable> memberVariables;

        ViewAndEditResult(*viewAndEdit)(void* dataPtr, const Blackboard& blackboard, const DataTypeMemberVariable* member) = nullptr;
        nlohmann::json(*toJSON)(const void* dataPtr, const Blackboard& blackboard) = nullptr;
        void(*fromJSON)(void* dataPtr, const nlohmann::json& json, const Blackboard& blackboard) = nullptr;

        clxstd::InplaceConstructFunction inplaceConstruct;
        clxstd::DestroyFunction destroy;
        clxstd::CopyConstructFunction copyConstruct;
        clxstd::CopyAssignFunction copyAssign;
        clxstd::MoveConstructFunction moveConstruct;
        clxstd::MoveAssignFunction moveAssign;
        clxstd::SwapFunction swap;
        clxstd::EqualsFunction equals;
        clxstd::ToAnyFunction toAny;
        clxstd::FromAnyFunction fromAny;

        std::size_t size = std::numeric_limits<std::size_t>::max();
        std::size_t alignment = std::numeric_limits<std::size_t>::max();
        std::type_index type;
        DataTypeID containingValueDataTypeID = InvalidDataTypeID;
        bool isComponent = false;
    };

}