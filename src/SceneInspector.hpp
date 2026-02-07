#pragma once

#include "BaseInspector.hpp"

class MyImGuiTextFilter;
struct UnityInspector;

namespace UnityEngine { class GameObject; }

struct SceneInspector : BaseInspector
{
	std::string selected_scene;

	std::unique_ptr<MyImGuiTextFilter> text_filter;

	bool expand_all_once = false;
	bool collapse_all_once = false;

	SceneInspector(UnityInspector* _unity_inspector, const std::shared_ptr<ThreePaneDock>& _three_pane, int _id);
	~SceneInspector();

	bool Draw();

	// Returns depth to object that passes test
	// -1 if failed
	int IsObjectPassFilter(UnityEngine::GameObject* obj);

	void DrawObject(UnityEngine::GameObject* obj);
};
