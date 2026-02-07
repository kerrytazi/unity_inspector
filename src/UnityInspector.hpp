#pragma once

struct InstanceInspector;
struct ObjectInspector;
struct SceneInspector;
struct ThreePaneDock;

namespace UnityEngine { class GameObject; }
namespace System { class Object; }

struct UnityInspector
{
	UnityInspector();
	~UnityInspector();

	void Load();
	void Update();
	bool IsForceImGui();
	void OnPostImGuiMenu();

	std::shared_ptr<InstanceInspector>& OpenNewInstanceInspector(const std::shared_ptr<ThreePaneDock>& _three_pane, System::Object* obj);
	std::shared_ptr<ObjectInspector>& OpenNewObjectInspector(const std::shared_ptr<ThreePaneDock>& _three_pane, UnityEngine::GameObject* obj);
	std::shared_ptr<SceneInspector>& OpenNewSceneInspector();

	std::vector<std::shared_ptr<InstanceInspector>> component_inspectors_;
	std::vector<std::shared_ptr<ObjectInspector>> object_inspectors_;
	std::vector<std::shared_ptr<SceneInspector>> scene_inspectors_;

	bool dockspace_active_ = false;
	bool DontDestroyOnLoad_exist = false;

	// Only for comparison. May be non-null but invalid.
	UnityEngine::GameObject* selected_object_ = nullptr;
	System::Object* selected_instance_ = nullptr;
};
