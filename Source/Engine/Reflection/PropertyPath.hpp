#pragma once
#include <vector>
#include <string_view>
#include <variant>
#include <format>
#include <string>

#include "Engine/CLXSTL/index.hpp"
#include "Engine/CLXSTL/visitor.hpp"

#include "Engine/Reflection/DataTypeID.hpp"

namespace CLX
{

    using PropertyElement = std::variant<std::string_view, clxstd::index>;

    struct PropertyPath final
    {
        DataTypeID dataTypeID;
        std::vector<PropertyElement> elements;
    };

    [[nodiscard]] constexpr bool operator==(const PropertyElement& lhs, const PropertyElement& rhs)
    {
        if (lhs.index() != rhs.index())
        {
            return false;
        }

        return std::visit(clxstd::visitor
            {
                [&](const std::string_view memberNameLhs, const std::string_view memberNameRhs)
                {
                    return memberNameLhs == memberNameRhs;
                },
                [&](const clxstd::index indexLhs, const clxstd::index indexRhs)
                {
                    return indexLhs.value == indexRhs.value;
                },
                [](const auto&, const auto&)
                {
                    return false;
                }
            }, lhs, rhs);
    }

    [[nodiscard]] inline bool operator==(const PropertyPath& lhs, const PropertyPath& rhs)
    {
        return lhs.dataTypeID == rhs.dataTypeID && lhs.elements == rhs.elements;
    }

    /*void* GetPropertyPtr(void* currentDataPtr, const PropertyElement& element)
    {
        if (member.name == std::get<std::string>(element))
        {
            return static_cast<char*>(currentDataPtr) + member.byteOffset;
        }
    }*/

    //inline std::pair<void*, const DataType*> GetPropertyPtr(void* currentDataPtr, const DataType& dataType, std::string_view name)
    //{
    //    for (auto& member : dataType.memberVariables)
    //    {
    //        if (member.name == name)
    //        {
    //            return { static_cast<char*>(currentDataPtr) + member.byteOffset, &dataType };
    //        }
    //    }
    //    return { nullptr, nullptr };
    //}

    //inline void* GetProperty(ECS& ecs, const DataTypeRegistry& dataTypeRegistry, const PropertyPath& path)
    //{
    //    const DataType* dataType = dataTypeRegistry.Find(path.componentDataTypeID);
    //    ASSERT(dataType != nullptr);

    //    void* currentDataPtr = ecs.GetComponent(path.entityID, path.componentDataTypeID);

    //    for (auto& element : path.elements)
    //    {
    //        std::visit(Visitor
    //            {
    //                [&](const std::string_view memberName)
    //                {
    //                    auto [ptr, newDataType] = GetPropertyPtr(currentDataPtr, *dataType, memberName);
    //                    currentDataPtr = ptr;
    //                    dataType = newDataType;
    //                },
    //                [&](const Index& index)
    //                {
    //                    index;
    //                    ASSERT(false);
    //                //currentDataPtr = GetPropertyPtr(currentDataPtr, element);
    //                }
    //            }, element);
    //    }

    //    return currentDataPtr;
    //}
}

template<>
struct std::formatter<CLX::PropertyPath> : std::formatter<std::string, char>
{
    template<typename FormatContext>
    [[nodiscard]] auto format(const CLX::PropertyPath& propertyPath, FormatContext& ctx) const
    {
        std::string result;/*"EntityID: " + std::to_string(static_cast<uint32_t>(propertyPath.entityID.id)) + ", ComponentDataTypeID: " + std::to_string(propertyPath.componentDataTypeID.typeIndex.hash_code());*/
        for (const auto& element : propertyPath.elements)
        {
            result += " -> ";
            std::visit(clxstd::visitor
                {
                    [&](const std::string_view memberName)
                    {
                        result += memberName;
                    },
                    [&](const clxstd::index& index)
                    {
                        result += "[" + std::to_string(index.value) + "]";
                    }
                }, element);
        }
        return std::format_to(ctx.out(), "{}", result);
    }
};