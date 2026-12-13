#include "Engine/Precompiled/EnginePch.hpp"
#include "Engine/Reflection/EditDataFunctions.hpp"

#include "Engine/Graphics/GraphicsConstants.hpp"
#include "Engine/Utility/Camera.hpp"
#include "Engine/Graphics/RenderState.hpp"
#include "Engine/Scene/Scene.hpp"
#include "Engine/Asset/AssetManager.hpp"
#include "Engine/OperatingSystem/WindowView.hpp"
#include "Engine/Graphics/Mesh/Mesh.hpp"
#include "Engine/Graphics/Model/Model.hpp"
#include "Engine/Graphics/Model/AnimatedModel.hpp"
#include "Engine/Graphics/Texture/Texture.hpp"
#include "Engine/Graphics/Animation/Animation.hpp"
#include "Engine/Reflection/DataTypeRegistry.hpp"
#include "Engine/ECS/ECS.hpp"
#include "Engine/ECSEngine/Components/NameComponent.hpp"
#include "Engine/Reflection/VariantReflection.hpp"

#include "Engine/Utility/ImGui/ImGuiUtility.hpp"
#include "Engine/Utility/File/FileUtility.hpp"
#include "Engine/Math/RotationMath.hpp"

#include <External/imgui/imgui.h>
#include <External/imgui/imguizmo/imguizmo.h>

namespace CLX
{

    constexpr static float labelWidth = 120;

    static float CalculateItemWidth(const int itemCount)
    {
        return (ImGui::GetContentRegionAvail().x - labelWidth) / itemCount;
    }

    static ViewAndEditResult CustomDragFloat1(std::string_view str, float& value, const float width, const std::string& imguiTag, Color color, float speed, float min, float max)
    {
        ViewAndEditResult viewAndEditResult;
        ImGui::PushStyleColor(ImGuiCol_Button, ToImVec4(color));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ToImVec4(color));
        const std::string xStr = std::string(str) + "##" + imguiTag;
        ImGui::Button(xStr.c_str());
        ImGui::PopStyleColor();
        ImGui::PopStyleColor();

        ImGui::SameLine();
        ImGui::SetNextItemWidth(width);
        const std::string floatX = "##" + std::string(str) + imguiTag;
        ImGui::PushID(&value);
        if (ImGui::DragFloat(floatX.c_str(), &value, speed, min, max, "%.3f", ImGuiSliderFlags_AlwaysClamp))
        {
            viewAndEditResult.isEdited = true;
        }
        ImGui::PopID();
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    static ViewAndEditResult CustomDragFloat3(const char* label, float& x, float& y, float& z, float speed = 0.01f, float min = 0, float max = 0)
    {
        ViewAndEditResult viewAndEditResult;

        const float width = CalculateItemWidth(3);

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, (ImVec2(0, 0)));

        ViewAndEditResult viewAndEditResultX = CustomDragFloat1("X", x, width, label, Colors::Red, speed, min, max);
        viewAndEditResult.isEdited |= viewAndEditResultX.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultX.isActive;
        ImGui::SameLine();
        ViewAndEditResult viewAndEditResultY = CustomDragFloat1("Y", y, width, label, Color(0, 0.7f, 0), speed, min, max);
        viewAndEditResult.isEdited |= viewAndEditResultY.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultY.isActive;
        ImGui::SameLine();
        ViewAndEditResult viewAndEditResultZ = CustomDragFloat1("Z", z, width, label, Colors::Blue, speed, min, max);
        viewAndEditResult.isEdited |= viewAndEditResultZ.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultZ.isActive;

        ImGui::PopStyleVar();

        ImGui::SameLine();
        ImGui::SetNextItemWidth(labelWidth);
        ImGui::PushID((std::string(label) + "CustomDragFloat3").c_str());
        ImGui::Text(label);
        ImGui::PopID();

        return viewAndEditResult;
    }

    static ViewAndEditResult CustomDragFloat3(const char* label, Vector3f& vector, float speed = 0.01f, float min = 0, float max = 0)
    {
        return CustomDragFloat3(label, vector.x, vector.y, vector.z, speed, min, max);
    }

    static ViewAndEditResult CustomDragFloat3(const char* label, Point3f& point)
    {
        return CustomDragFloat3(label, point.x, point.y, point.z);
    }

    static ViewAndEditResult CustomDragFloat3(const char* label, Rotatorf& rotator)
    {
        return CustomDragFloat3(label, rotator.Pitch().value(), rotator.Yaw().value(), rotator.Roll().value());
    }
}

namespace CLX
{
    static std::string ExtractStringFromImGuiIDFullName(const std::string& string)
    {
        const size_t position = string.find("##");

        std::string variableNameWithoutImGuiID;

        if (position != std::string::npos)
        {
            return string.substr(0, position);
        }

        return string;
    }

    static ViewAndEditResult ViewAndEditDataPtr(const DataTypeID dataTypeID, void* dataPtr, const Blackboard& blackboard, DataTypeRegistry& dataTypeRegistry)
    {
        return dataTypeRegistry.ViewAndEditData(dataTypeID, dataPtr, blackboard);
    }

    ViewAndEditResult ViewAndEditDataPtr(const DataTypeID dataTypeID, void* dataPtr, const Blackboard& blackboard)
    {
        return ViewAndEditDataPtr(dataTypeID, dataPtr, blackboard, blackboard.Get<Key_DataTypeRegistry>());
    }

    ViewAndEditResult ViewAndEditValue(bool& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::Checkbox(variableName.c_str(), &value);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(bool& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(char& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        const std::string constCharToString(1, value);

        std::string variableNameWithoutImGuiID = ExtractStringFromImGuiIDFullName(variableName);
        variableNameWithoutImGuiID += ": " + constCharToString;

        char c[1]{ value };
        if (ImGui::InputText(variableNameWithoutImGuiID.c_str(), c, 1))
        {
            value = c[0];
            viewAndEditResult.isEdited;
        }

        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(char& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(int& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::DragInt(variableName.c_str(), &value);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(int& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(float& value, const std::string& variableName, float speed, float min, float max)
    {
        const float width = CalculateItemWidth(1);
        ImGui::SetNextItemWidth(width);
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::DragFloat(variableName.c_str(), &value, speed, min, max);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }


    ViewAndEditResult ViewAndEditValue(float& value, const std::string& variableName)
    {
        float speed = 0.1f;
        float min = 0.f;
        float max = 0.f;
        return ViewAndEditValue(value, variableName, speed, min, max);
    }

    ViewAndEditResult ViewAndEditValue(float& value, const DataTypeMemberVariable* memberData)
    {
        float speed = 0.1f;
        float min = 0.f;
        float max = 0.f;
        return ViewAndEditValue(value, memberData ? memberData->customName : "", speed, min, max);
    }

    ViewAndEditResult ViewAndEditValue(std::string& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        char buffer[256]{};
        memset(buffer, '\0', sizeof(buffer));
        strncpy_s(buffer, value.c_str(), sizeof(buffer));
        buffer[sizeof(buffer) - 1] = '\0';

        if (ImGui::InputTextWithHint(variableName.c_str(), "Text", buffer, sizeof(buffer)))
        {
            value = std::string(buffer);
            viewAndEditResult.isEdited = true;
        }

        viewAndEditResult.isActive = ImGui::IsItemActive();

        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(std::string& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(Vector2f& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::DragFloat2(variableName.c_str(), &value.x);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Vector2f& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(Vector2i& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::DragInt2(variableName.c_str(), &value.x);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Vector2i& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(Vector3f& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::DragFloat3(variableName.c_str(), &value.x, 0.01f);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Vector3f& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(Vector4f& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::DragFloat4(variableName.c_str(), &value.x);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Vector4f& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(Point2f& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::DragFloat2(variableName.c_str(), &value.x);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Point2f& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(Point2i& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::DragInt2(variableName.c_str(), &value.x);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Point2i& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(Point3f& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        viewAndEditResult.isEdited = ImGui::DragFloat3(variableName.c_str(), &value.x, 0.01f);
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Point3f& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(UnitVector2f& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        Vector2f values = value * 1.f;
        ImGui::SetNextItemWidth(CalculateItemWidth(1));
        if (ImGui::DragFloat2(variableName.c_str(), &values.x))
        {
            if (values != Vector2f::Zero())
            {
                value = UnitVector2f(values);
                viewAndEditResult.isEdited = true;
            }
        }
        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(UnitVector2f& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult VisualizeInScene(UnitVector3f& value, const Point3f& origin, const Camera& camera, RenderList& renderList)
    {
        ViewAndEditResult viewAndEditResult;
        Matrix4x4f matrix = Matrix4x4f::CreateTRMatrix(origin, RotationMatrix3f::FromZ(value));
        if (ImGuizmo::Manipulate(camera.GetViewMatrix().GetDataPtr(), camera.GetProjectionMatrix().GetDataPtr(), ImGuizmo::OPERATION::ROTATE, ImGuizmo::MODE::WORLD, matrix.GetDataPtr()))
        {
            value = matrix.GetForward();
            viewAndEditResult.isEdited = true;
        }

        viewAndEditResult.isActive = ImGuizmo::IsUsing();

        {
            const Point3f start = origin;
            const Point3f end = start + value;
            const Color color = Colors::Orange;
            renderList.AddArrow(DrawArrow
                {
                    .arrow = Arrow3f::FromStartAndEndAndThickness(start, end, Radiusf(1.f)),
                    .color = color
                }
            );
        }

        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(UnitVector3f& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;
        Vector3f values = value * 1.f;
        ImGui::SetNextItemWidth(CalculateItemWidth(1));
        if (ImGui::DragFloat3(variableName.c_str(), &values.x))
        {
            if (values != Vector3f::Zero())
            {
                value = UnitVector3f(values);
                viewAndEditResult.isEdited = true;
            }
        }
        viewAndEditResult.isActive = ImGui::IsItemActive();

        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(UnitVector3f& value, const std::string& variableName, bool& showUnitVectorInScene, const Point3f& referencePoint, const Camera& currentCamera, RenderList& renderList)
    {
        ViewAndEditResult viewAndEditResult = ViewAndEditValue(value, variableName);

        ImGui::Checkbox("Show UnitVector in scene", &showUnitVectorInScene);
        if (!showUnitVectorInScene)
        {
            return viewAndEditResult;
        }

        ViewAndEditResult viewAndEditResultScene = VisualizeInScene(value, referencePoint, currentCamera, renderList);
        viewAndEditResult.isEdited |= viewAndEditResultScene.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultScene.isActive;

        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(UnitVector3f& value, const std::string& variableName, const Blackboard& blackboard)
    {
        const Transform& referenceTransform = blackboard.Get<Key_ReferenceTransform>();
        const Camera& currentCamera = blackboard.Get<Key_CurrentCamera>();
        RenderState& renderState = blackboard.Get<Key_CurrentRenderState>();
        bool& showInScene = blackboard.Get<Key_ShowUnitVectorInScene>();
        return ViewAndEditValue(value, variableName, showInScene, referenceTransform.GetPosition(), currentCamera, renderState.GetRenderList());
    }

    ViewAndEditResult ViewAndEditValue(UnitVector3f& value, const Blackboard& blackboard, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "", blackboard);
    }

    ViewAndEditResult ViewAndEditValue(Color& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;

        if (ImGui::ColorEdit4(variableName.c_str(), &value.r))
        {
            viewAndEditResult.isEdited = true;
        }

        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Color& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(RGBColor& value, const std::string& variableName)
    {
        ViewAndEditResult viewAndEditResult;

        if (ImGui::ColorEdit3(variableName.c_str(), &value.r))
        {
            viewAndEditResult.isEdited = true;
        }

        viewAndEditResult.isActive = ImGui::IsItemActive();
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(RGBColor& value, const DataTypeMemberVariable* memberData)
    {
        return ViewAndEditValue(value, memberData ? memberData->customName : "");
    }

    ViewAndEditResult ViewAndEditValue(Transform& value, const DataTypeMemberVariable* memberData)
    {
        memberData;
        ViewAndEditResult viewAndEditResult;

        {
            Point3f position = value.GetPosition();

            const ViewAndEditResult viewAndEditPosition = CustomDragFloat3("Position", position);
            viewAndEditResult.isEdited |= viewAndEditPosition.isEdited;
            viewAndEditResult.isActive |= viewAndEditPosition.isActive;

            if (viewAndEditPosition.isEdited)
            {
                viewAndEditResult.isEdited = true;
                value.SetPosition(position);
            }
        }

        {
            Rotatorf rotation = ToRotator(value.GetRotation());

            const ViewAndEditResult viewAndEditRotation = CustomDragFloat3("Rotation", rotation);
            viewAndEditResult.isEdited |= viewAndEditRotation.isEdited;
            viewAndEditResult.isActive |= viewAndEditRotation.isActive;

            if (viewAndEditRotation.isEdited)
            {
                value.SetRotation(ToRotationMatrix(rotation));
            }
        }

        {
            Vector3f scale = value.GetScale();

            const ViewAndEditResult viewAndEditScale = CustomDragFloat3("Scale", scale, 0.01f, 0.1f, 0.f);
            viewAndEditResult.isEdited |= viewAndEditScale.isEdited;
            viewAndEditResult.isActive |= viewAndEditScale.isActive;

            if (viewAndEditScale.isEdited)
            {
                scale = Max(scale, Vector3f(0.001f)); // Prevent scale from being zero or negative

                value.SetScale(scale);
                std::println("{}", scale);
            }
        }

        return viewAndEditResult;
    }

    static ViewAndEditResult ViewAndEditValue(EntityID& entityID, const ECS& ecs, const std::string& variableName)
    {
        EntitySerializationID entitySerializationID = clxstd::invalid_id<EntitySerializationID>();


        ImGui::Text(variableName.c_str());
        ImGui::SameLine();
        std::string btnStr;
        if (entityID == InvalidEntityID)
        {
            btnStr = "None";
        }
        else
        {
            if (ecs.IsEntityValid(entityID) && ecs.IsEntityActive(entityID))
            {
                const NameComponent* nameComponent = ecs.GetComponent<NameComponent>(entityID);
                ASSERT(nameComponent, "Entity does not have a NameComponent");
                btnStr = nameComponent->name + " (" + std::to_string(entityID.id) + ")";
                entitySerializationID = ecs.GetSerializationID(entityID);
            }
            else
            {
                btnStr = "Invalid Entity (" + std::to_string(entityID.id) + ")";
            }
        }
        ImGui::Button(("SID " + std::to_string(entitySerializationID.value)).c_str());
        ImGui::Button(btnStr.c_str());
        ViewAndEditResult viewAndEditResult;

        if (entityID != InvalidEntityID)
        {
            ObjectSource(entityID, variableName.c_str());
        }
        if (auto result = ObjectTarget<EntityID>())
        {
            viewAndEditResult.isEdited = true;
            viewAndEditResult.isActive = true;
            entityID = result.value();
        }
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(EntityID& entityID, const Blackboard& blackboard, const DataTypeMemberVariable* memberData)
    {
        const ECS& ecs = blackboard.Get<Key_CurrentECS>();
        return ViewAndEditValue(entityID, ecs, memberData ? memberData->customName : "");
    }


    ViewAndEditResult ViewAndEditValue(PointLight& pointLight, const DataTypeMemberVariable* memberData)
    {
        memberData;
        ViewAndEditResult viewAndEditResult;
        ViewAndEditResult viewAndEditResultColor = ViewAndEditValue(pointLight.color, "Color");
        viewAndEditResult.isEdited |= viewAndEditResultColor.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultColor.isActive;
        ViewAndEditResult viewAndEditResultIntensity = ViewAndEditValue(pointLight.intensity, "Intensity", 0.01f, 0.0f, 10.f);
        viewAndEditResult.isEdited |= viewAndEditResultIntensity.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultIntensity.isActive;
        ViewAndEditResult viewAndEditResultRange = ViewAndEditValue(pointLight.range, "Radius", 0.01f, 0.01f, FLT_MAX);
        viewAndEditResult.isEdited |= viewAndEditResultRange.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultRange.isActive;
        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(DirectionalLight& directionalLight, const Blackboard& blackboard)
    {
        ViewAndEditResult viewAndEditResult;
        ViewAndEditResult viewAndEditResultDirection = ViewAndEditValue(directionalLight.direction, "Direction", blackboard);
        viewAndEditResult.isEdited |= viewAndEditResultDirection.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultDirection.isActive;
        ViewAndEditResult viewAndEditResultColor = ViewAndEditValue(directionalLight.color, "Color");
        viewAndEditResult.isEdited |= viewAndEditResultColor.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultColor.isActive;
        ViewAndEditResult viewAndEditResultIntensity = ViewAndEditValue(directionalLight.intensity, "Intensity", 0.01f, 0.0f, 1.f);
        viewAndEditResult.isEdited |= viewAndEditResultIntensity.isEdited;
        viewAndEditResult.isActive |= viewAndEditResultIntensity.isActive;
        return viewAndEditResult;
    }

    static ViewAndEditResult ViewAndEditCamera(Camera& camera)
    {
        ViewAndEditResult viewAndEditResult;

        /*Degreesf horizontalFoV = ToDegrees(camera.GetHorizontalFOV());
        float nearPlane = camera.GetNearPlane();
        float farPlane = camera.GetFarPlane();

        if (ImGui::DragFloat("HorizontalFoV", &horizontalFoV.Value(), 0.1f, 0.f, 179.f))
        {
            camera.SetHorizontalFOV(ToRadians(horizontalFoV), resolution);
            viewAndEditResult.isEdited = true;
            viewAndEditResult.isActive = ImGui::IsItemActive();
        }

        if (ImGui::DragFloat("NearPlane", &nearPlane, 0.1f, 0.f, 10.f))
        {
            camera.SetNearPlane(nearPlane, resolution);
            viewAndEditResult.isEdited = true;
            viewAndEditResult.isActive = ImGui::IsItemActive();
        }

        if (ImGui::DragFloat("FarPlane", &farPlane, 0.1f, 0.5f, 30000.f))
        {
            camera.SetFarPlane(farPlane, resolution);
            viewAndEditResult.isEdited = true;
            viewAndEditResult.isActive = ImGui::IsItemActive();
        }*/

        Degreesf horizontalFoV = ToDegrees(camera.GetHorizontalFOV());
        float nearPlane = camera.GetNearPlane();
        float farPlane = camera.GetFarPlane();

        if (ImGui::DragFloat("HorizontalFoV", &horizontalFoV.value(), 0.1f, 0.f, 179.f))
        {
            camera.SetHorizontalFOV(ToRadians(horizontalFoV));
            viewAndEditResult.isEdited = true;
        }
        viewAndEditResult.isActive |= ImGui::IsItemActive();

        if (ImGui::DragFloat("NearPlane", &nearPlane, 0.1f, 0.f, 10.f))
        {
            camera.SetNearPlane(nearPlane);
            viewAndEditResult.isEdited = true;
        }
        viewAndEditResult.isActive |= ImGui::IsItemActive();

        if (ImGui::DragFloat("FarPlane", &farPlane, 1.0f, 0.5f, 30000.f))
        {
            camera.SetFarPlane(farPlane);
            viewAndEditResult.isEdited = true;
        }
        viewAndEditResult.isActive |= ImGui::IsItemActive();

        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Camera& camera, const Blackboard&)
    {
        return ViewAndEditCamera(camera);
    }

    template<typename T, typename... Args>
    void ShowVariantSelectable(auto& variant, const DataTypeRegistry& dataTypeRegistry)
    {
        DataTypeID dataTypeID = GetDataTypeID<T>();
        const bool isSelected = std::holds_alternative<T>(variant);
        if (ImGui::Selectable(dataTypeRegistry.Find(dataTypeID)->name.c_str(), isSelected))
        {
            variant = T{};
        }

        if constexpr (sizeof...(Args) > 0)
        {
            ShowVariantSelectable<Args...>(variant, dataTypeRegistry);
        }
    }

    template<typename... Args>
    void ShowVariantCombo(std::variant<Args...>& variant, const DataTypeRegistry& dataTypeRegistry)
    {
        std::pair<DataTypeID, void*> variantResult = GetVariantInfo(variant);

        const DataType* currentDataType = dataTypeRegistry.Find(variantResult.first);
        ASSERT(currentDataType != nullptr, "Current data type not found in registry");

        if (ImGui::BeginCombo("Shape Type", currentDataType->name.c_str()))
        {
            ShowVariantSelectable<Args...>(variant, dataTypeRegistry);
            ImGui::EndCombo();
        }
    }

    ViewAndEditResult ViewAndEditValue(Shape& shape, const DataTypeRegistry& dataTypeRegistry, const Blackboard& blackboard)
    {
        ShowVariantCombo(shape, dataTypeRegistry);
        const std::pair<DataTypeID, void*> variantResult = GetVariantInfo(shape);
        dataTypeRegistry.ViewAndEditData(variantResult.first, variantResult.second, blackboard);

        return {};
    }

    ViewAndEditResult ViewAndEditValue(Shape& shape, const Blackboard& blackboard)
    {
        return ViewAndEditValue(shape, blackboard.Get<Key_DataTypeRegistry>(), blackboard);
    }

    ViewAndEditResult ViewAndEditValue(AABB3f& aabb, const DataTypeMemberVariable* memberData)
    {
        memberData;
        ViewAndEditResult viewAndEditResult;

        {
            Point3f center = aabb.get_center();
            ViewAndEditResult centerViewAndEditResult = ViewAndEditValue(center, "Center");
            viewAndEditResult.isEdited |= centerViewAndEditResult.isEdited;
            viewAndEditResult.isActive |= centerViewAndEditResult.isActive;
            if (centerViewAndEditResult.isEdited)
            {
                aabb.set_center(center);
            }
        }
        {
            Vector3f extent = aabb.get_extent();
            ViewAndEditResult extentViewAndEditResult = ViewAndEditValue(extent, "Extent");
            viewAndEditResult.isEdited |= extentViewAndEditResult.isEdited;
            viewAndEditResult.isActive |= extentViewAndEditResult.isActive;
            if (extentViewAndEditResult.isEdited)
            {
                aabb.set_extent(extent);
            }
        }

        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(Ray3f& ray, const Blackboard& blackboard)
    {
        ViewAndEditResult viewAndEditResult;

        {
            Point3f origin = ray.GetOrigin();
            ViewAndEditResult originViewAndEditResult = ViewAndEditValue(origin, "Origin");
            viewAndEditResult.isEdited |= originViewAndEditResult.isEdited;
            viewAndEditResult.isActive |= originViewAndEditResult.isActive;
            if (originViewAndEditResult.isEdited)
            {
                ray.SetOrigin(origin);
            }
        }
        {
            UnitVector3f direction = ray.GetDirection();
            Blackboard newBlackboard = blackboard;
            newBlackboard.Insert<Key_VariableName>("Direction");
            ViewAndEditResult directionViewAndEditResult = ViewAndEditValue(direction, newBlackboard, nullptr);
            viewAndEditResult.isEdited |= directionViewAndEditResult.isEdited;
            viewAndEditResult.isActive |= directionViewAndEditResult.isActive;
            if (directionViewAndEditResult.isEdited)
            {
                ray.SetDirection(direction);
            }
        }

        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(std::array<TextureAssetID, 3>& textureAssetIDs, AssetManager& assetManager)
    {
        ViewAndEditResult viewAndEditResult;

        ImGui::AlignTextToFramePadding();

        std::array<std::optional<std::reference_wrapper<Texture>>, 3> textureAssets
        {
            assetManager.GetAsset<Texture>(textureAssetIDs[TextureSlots::Albedo]),
            assetManager.GetAsset<Texture>(textureAssetIDs[TextureSlots::Normal]),
            assetManager.GetAsset<Texture>(textureAssetIDs[TextureSlots::Material])
        };
        ImTextureID albedoTextureID = textureAssets[TextureSlots::Albedo].has_value() ? textureAssets[TextureSlots::Albedo]->get().GetShaderResourceView() : nullptr;
        ImTextureID normalTextureID = textureAssets[TextureSlots::Normal].has_value() ? textureAssets[TextureSlots::Normal]->get().GetShaderResourceView() : nullptr;
        ImTextureID materialTextureID = textureAssets[TextureSlots::Material].has_value() ? textureAssets[TextureSlots::Material]->get().GetShaderResourceView() : nullptr;

        ImGui::Dummy(ImVec2(0, 10));

        const ImVec2 windowSize = ImGui::GetWindowSize();

        constexpr float imageWidth = 64.0f;
        constexpr float imageHeight = 64.0f;
        const float totalSpacing = windowSize.x - (imageWidth * 3);
        const float spacing = totalSpacing / 4.0f;

        for (size_t i = 0; i < textureAssets.size(); ++i)
        {
            std::string textureName;

            if (textureAssets[i])
            {
                const auto path = assetManager.GetPathFromID(textureAssetIDs[i]).transform([](const auto& p) { return p.GetPath(); }).value_or("");
                textureName = path.stem().string();
            }

            ImTextureID textureID = nullptr;
            const char* labelText = "";
            float xPosition = 0.0f;

            switch (i)
            {
            case TextureSlots::Albedo:
                textureID = albedoTextureID;
                labelText = "Albedo";
                xPosition = spacing;
                break;
            case TextureSlots::Normal:
                textureID = normalTextureID;
                labelText = "Normal";
                xPosition = spacing * 2 + imageWidth;
                break;
            case TextureSlots::Material:
                textureID = materialTextureID;
                labelText = "Material";
                xPosition = windowSize.x - imageWidth - spacing;
                break;
            }

            ImGui::SetCursorPos(ImVec2(xPosition, ImGui::GetCursorPosY()));
            const ImVec2 imagePos = ImGui::GetCursorScreenPos();

            ImGui::BeginGroup();
            ImGui::Image(textureID, ImVec2(imageWidth, imageHeight));

            ImDrawList* drawList = ImGui::GetWindowDrawList();
            const ImVec2 imageMin = imagePos;
            const ImVec2 imageMax = ImVec2(imagePos.x + imageWidth, imagePos.y + imageHeight);
            drawList->AddRect(imageMin, imageMax, IM_COL32(0, 0, 0, 255), 0.0f, ImDrawFlags_None, 2.0f);

            if (const ImGuiPayload* currentPayload = ImGui::GetDragDropPayload())
            {
                throw std::runtime_error("Drag and drop functionality for textures is currently disabled. Please implement the necessary logic to handle texture drag and drop.");
                //const std::filesystem::path path = std::filesystem::path(reinterpret_cast<const char*>(currentPayload->Data));
                //const std::filesystem::path extension = path.extension();

                //if (extension.string() == ".dds")
                //{
                //    if (ImGui::BeginDragDropTarget())
                //    {
                //        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("Asset"))
                //        {
                //            AssetID<Texture> droppedTextureAssetID = assetManager.GetAssetID<Texture>(path);
                //            auto textureOpt = assetManager.GetAsset<Texture>(droppedTextureAssetID);
                //            ASSERT(textureOpt.has_value(), "Dropped texture asset not found in asset manager");
                //            Texture& texture = textureOpt.value().get();
                //            void* shaderResourceView = texture.GetShaderResourceView();

                //            switch (i)
                //            {
                //            case TextureSlots::Albedo:
                //                albedoTextureID = shaderResourceView;
                //                break;
                //            case TextureSlots::Normal:
                //                normalTextureID = shaderResourceView;
                //                break;
                //            case TextureSlots::Material:
                //                materialTextureID = shaderResourceView;
                //                break;
                //            }

                //            bool isCubeMap = false/*IsCubeMap()*/;

                //            if (!isCubeMap)
                //            {
                //                textureAssetIDs[i] = droppedTextureAssetID;
                //                viewAndEditResult.isEdited = true;
                //                viewAndEditResult.isActive = true;
                //            }
                //        }

                //        ImGui::EndDragDropTarget();
                //    }

                //}
            }

            ImGui::Text("%s", labelText);
            ImGui::EndGroup();

            if (ImGui::IsItemHovered())
            {
                ImGui::SetTooltip(textureName.c_str());
            }

            if (i < textureAssetIDs.size() - 1)
            {
                ImGui::SameLine();
            }
        }

        return viewAndEditResult;
    }

    ViewAndEditResult ViewAndEditValue(std::array<TextureAssetID, 3>& textureAssets, const Blackboard& blackboard)
    {
        return ViewAndEditValue(textureAssets, blackboard.Get<Key_AssetManager>());
    }
}