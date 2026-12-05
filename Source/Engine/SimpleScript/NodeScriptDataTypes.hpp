#pragma once
#include "NodeScript/FlyRegistration.hpp"
#include "NodeScript/DataType/FlyFundamentalTypeFunctions.hpp"
#include "NodeScriptCustomTypes.hpp"
#include <External/imgui/imgui.h>
#include <nlohmann/json.hpp>

namespace std
{
	Fly::ViewAndEditResult ViewAndEdit(std::string& aValue);
	void View(const std::string& aValue);
	void Save(const std::string& aValue, nlohmann::json& aJson);
	void Load(std::string& aValue, const nlohmann::json& aJson);
}

void RegisterFundamentalDataTypes();