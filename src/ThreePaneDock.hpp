#pragma once

#include "imgui.h"
#include "imgui_internal.h"

#include <vector>
#include <memory>

namespace UnityEngine { class GameObject; }
namespace System { class Object; }

struct BaseInspector;
struct InstanceInspector;
struct ObjectInspector;
struct SceneInspector;

struct ThreePaneDock
{
	ImGuiID split_id = 0;
	ImGuiID left = 0;
	ImGuiID middle = 0;
	ImGuiID right = 0;

	bool should_recreate = false;

	std::vector<std::weak_ptr<InstanceInspector>> component_inspectors;
	std::vector<std::weak_ptr<ObjectInspector>> object_inspectors;

	// Only for comparison. May be non-null but invalid.
	UnityEngine::GameObject* selected_object = nullptr;
	System::Object* selected_instance = nullptr;

	explicit ThreePaneDock(int id);
	~ThreePaneDock();

	bool IsInsideSplit(ImGuiDockNode* node) const;

	template <typename T>
	void _RemoveInspector(std::vector<std::weak_ptr<T>>& inspectors, const T* to_find)
	{
		for (auto it = inspectors.begin(); it != inspectors.end();)
		{
			auto inspector = it->lock();

			if (inspector.get() == to_find)
				it = inspectors.erase(it);
			else
				++it;
		}
	}

	void RemoveInstanceInspector(const InstanceInspector* component_inspector)
	{
		_RemoveInspector(component_inspectors, component_inspector);
	}

	void RemoveObjectInspector(const ObjectInspector* object_inspector)
	{
		_RemoveInspector(object_inspectors, object_inspector);
	}
};
