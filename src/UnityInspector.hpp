#pragma once

struct InstanceInspector;
struct ObjectInspector;
struct SceneInspector;
struct ThreePaneDock;
struct Clipboard;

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

	void ClearSceneCaches();

	std::shared_ptr<InstanceInspector>& OpenNewInstanceInspector(const std::shared_ptr<ThreePaneDock>& _three_pane, System::Object* obj);
	std::shared_ptr<ObjectInspector>& OpenNewObjectInspector(const std::shared_ptr<ThreePaneDock>& _three_pane, UnityEngine::GameObject* obj);
	std::shared_ptr<SceneInspector>& OpenNewSceneInspector();

	std::vector<std::shared_ptr<InstanceInspector>> component_inspectors;
	std::vector<std::shared_ptr<ObjectInspector>> object_inspectors;
	std::vector<std::shared_ptr<SceneInspector>> scene_inspectors;
	std::unique_ptr<Clipboard> clipboard;

	bool dockspace_active = false;
	bool DontDestroyOnLoad_exist = false;

	bool auto_call_get = false;

	// Only for comparison. May be non-null but invalid.
	UnityEngine::GameObject* selected_object = nullptr;
	System::Object* selected_instance = nullptr;
};
