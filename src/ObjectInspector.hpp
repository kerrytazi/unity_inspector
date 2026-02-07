#pragma once

#include "BaseInspector.hpp"

#include "il2cpp/gc_ref.hpp"

namespace UnityEngine { class Transform; }
namespace UnityEngine { class GameObject; }

struct UnityInspector;
struct ThreePaneDock;

struct ObjectInspector : BaseInspector
{
	il2cpp::gc_ref<UnityEngine::GameObject> obj;
	std::vector<char> obj_name_cache;
	std::string obj_full_path_cache;

	UnityEngine::Transform* transform = nullptr;

	ObjectInspector(UnityInspector* _unity_inspector, const std::shared_ptr<ThreePaneDock>& _three_pane, int _id, UnityEngine::GameObject* _obj);
	~ObjectInspector();

	bool Draw();

	std::string& GetFullPath();
};
