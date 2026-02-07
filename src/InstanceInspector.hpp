#pragma once

#include "BaseInspector.hpp"

#include "il2cpp/gc_ref.hpp"

#include <memory>
#include <optional>
#include <map>

class MyImGuiTextFilter;
struct UnityInspector;

struct InstanceInspector : BaseInspector
{
	il2cpp::gc_ref<System::Object> obj;

	std::map<const il2cpp::Method*, std::optional<il2cpp::gc_ref<System::Object>>> prop_results;

	std::unique_ptr<MyImGuiTextFilter> text_filter_field;
	std::unique_ptr<MyImGuiTextFilter> text_filter_property;

	InstanceInspector(UnityInspector* _unity_inspector, const std::shared_ptr<ThreePaneDock>& _three_pane, int _id, System::Object* _obj);
	~InstanceInspector();

	bool Draw();
};
