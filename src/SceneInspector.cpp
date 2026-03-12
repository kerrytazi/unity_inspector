#include "pch.hpp"

#include "SceneInspector.hpp"
#include "ThreePaneDock.hpp"
#include "UnityInspector.hpp"
#include "ObjectInspector.hpp"
#include "Clipboard.hpp"

#include "utils/imgui_util.hpp"
#include "utils/MyImGuiTextFilter.hpp"

#include "common/Log.hpp"
#include "common/StringUtils.hpp"

#include "System/primitives.hpp"
#include "System/String.hpp"

#include "UnityEngine/SceneManagement/SceneManager.hpp"
#include "UnityEngine/SceneManagement/Scene.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/PrimitiveType.hpp"

enum class RelPos
{
	Before,
	InsideFirst,
	InsideLast,
	After,
};

static void MoveObjectHierarchy(UnityEngine::GameObject* obj, UnityEngine::GameObject* relative_to, RelPos rel_pos)
{
	assert(obj);
	assert(relative_to);

	if (obj->get_scene().m_Handle != relative_to->get_scene().m_Handle)
	{
		if (relative_to->get_scene().m_Handle == UnityEngine::SceneManagement::Scene::_GetDontDestroyOnLoadScene().m_Handle)
		{
			Log::Info("MoveObjectHierarchy: Moving object to DontDestroyOnLoad scene");
			UnityEngine::GameObject::DontDestroyOnLoad(obj);
		}
		else
		{
			Log::Error("MoveObjectHierarchy: Can't move object to different scene");
			return;
		}
	}

	auto objt = obj->get_transform();
	auto relt = relative_to->get_transform();
	auto relative_parent = relt->get_parent();

	// Can't change order of root objects. So using hack.
	// Move all objects to a different parent.
	// Then move back to root. They will be added at the end.
	auto move_rooted = [&]() {
		auto root_objects = relative_to->get_scene().GetRootGameObjects();
		bool found_relative = false;

		for (auto root_obj : *root_objects)
		{
			// If after relative: Reinsert all objects to back
			if (found_relative)
			{
				auto root_obj_transform = root_obj->get_transform();
				root_obj_transform->set_parent(objt);
				root_obj_transform->set_parent(nullptr);
			}
			else
			// If before relative: do nothing
			if (root_obj == relative_to)
			{
				found_relative = true;

				if (rel_pos == RelPos::Before)
				{
					relt->set_parent(objt);
					relt->set_parent(nullptr);
				}
			}
			else
			// If obj is before relative: reinsert to back
			if (root_obj == obj)
			{
				objt->set_parent(relt);
				objt->set_parent(nullptr);
			}
		}
	};

	switch (rel_pos)
	{
		case RelPos::Before:
			objt->set_parent(relative_parent);

			if (relative_parent)
				objt->SetSiblingIndex(relt->GetSiblingIndex());
			else
				move_rooted();

			break;

		case RelPos::After:
			objt->set_parent(relative_parent);

			if (relative_parent)
				objt->SetSiblingIndex(relt->GetSiblingIndex() + 1);
			else
				move_rooted();

			break;

		case RelPos::InsideLast:
			objt->set_parent(relt);
			objt->SetSiblingIndex(relt->get_childCount() - 1);
			break;

		case RelPos::InsideFirst:
			objt->set_parent(relt);
			objt->SetSiblingIndex(0);
			break;
	}
}

static UnityEngine::GameObject* CreatePrimitiveObject(UnityEngine::PrimitiveType type, UnityEngine::GameObject* relative_to, RelPos rel_pos)
{
	auto new_obj = UnityEngine::GameObject::CreatePrimitive(type);

	if (relative_to)
		MoveObjectHierarchy(new_obj, relative_to, rel_pos);

	return new_obj;
};

static UnityEngine::GameObject* CreatePrimitiveObjectMenu(const char* text, UnityEngine::PrimitiveType type, UnityEngine::GameObject* relative_to)
{
	UnityEngine::GameObject* result = nullptr;

	if (relative_to)
	{
		if (ImGui::BeginMenu(text))
		{
			if (ImGui::IsItemClicked())
			{
				result = CreatePrimitiveObject(type, relative_to, RelPos::InsideLast);
				ImGui::CloseCurrentPopup();
			}

			if (ImGui::MenuItem("Child First"))
				result = CreatePrimitiveObject(type, relative_to, RelPos::InsideFirst);

			if (ImGui::MenuItem("Child Last"))
				result = CreatePrimitiveObject(type, relative_to, RelPos::InsideLast);

			if (ImGui::MenuItem("Above"))
				result = CreatePrimitiveObject(type, relative_to, RelPos::Before);

			if (ImGui::MenuItem("Bellow"))
				result = CreatePrimitiveObject(type, relative_to, RelPos::After);

			ImGui::EndMenu();
		}
	}
	else
	{
		if (ImGui::MenuItem(text))
			result = CreatePrimitiveObject(type, relative_to, RelPos::InsideLast);
	}

	return result;
}

static UnityEngine::GameObject* CreatePrimitiveObjectMenus(UnityEngine::GameObject* relative_to)
{
	UnityEngine::GameObject* result = nullptr;

	if (auto res = CreatePrimitiveObjectMenu("Sphere", UnityEngine::PrimitiveType::Sphere, relative_to))
		result = res;

	if (auto res = CreatePrimitiveObjectMenu("Capsule", UnityEngine::PrimitiveType::Capsule, relative_to))
		result = res;

	if (auto res = CreatePrimitiveObjectMenu("Cylinder", UnityEngine::PrimitiveType::Cylinder, relative_to))
		result = res;

	if (auto res = CreatePrimitiveObjectMenu("Cube", UnityEngine::PrimitiveType::Cube, relative_to))
		result = res;

	if (auto res = CreatePrimitiveObjectMenu("Plane", UnityEngine::PrimitiveType::Plane, relative_to))
		result = res;

	if (auto res = CreatePrimitiveObjectMenu("Quad", UnityEngine::PrimitiveType::Quad, relative_to))
		result = res;

	return result;
};

SceneInspector::SceneInspector(UnityInspector* _unity_inspector, const std::shared_ptr<ThreePaneDock>& _three_pane, int _id)
	: BaseInspector(_unity_inspector, _three_pane, "Scene Inspector##" + su::u8(_id), _id)
{
	text_filter = std::make_unique<MyImGuiTextFilter>();

	System::Int32 num_scenes = UnityEngine::SceneManagement::SceneManager::get_sceneCount();

	if (num_scenes > 0)
	{
		auto scene = UnityEngine::SceneManagement::SceneManager::GetSceneAt(0);
		selected_scene = scene.get_name()->AsString();
	}
}

SceneInspector::~SceneInspector()
{
}

bool SceneInspector::Draw()
{
	assert(id != 0);

	if (!three_pane)
		three_pane = std::make_shared<ThreePaneDock>(id);

	if (three_pane && three_pane.get() != last_three_pane)
	{
		last_three_pane = three_pane.get();
		ImGui::SetNextWindowDockID(three_pane->left);
	}

	bool active = true;
	ImGui::SetNextWindowSizeConstraints(ImVec2(400, 400), ImVec2(2000, 1000));
	ImGui::Begin(name.c_str(), &active, ImGuiWindowFlags_MenuBar);

	if (!ShouldRenderWindow(name.c_str()))
	{
		ImGui::End();
		return active;
	}

	if (!three_pane->IsInsideSplit(ImGui::GetCurrentWindow()->DockNode))
		three_pane = std::make_shared<ThreePaneDock>(id);

	if (ImGui::BeginMenuBar())
	{
		if (!selected_scene.empty() && selected_scene != "DontDestroyOnLoad")
		{
			if (!UnityEngine::SceneManagement::SceneManager::GetSceneByName(System::String::New(selected_scene)).IsValid())
				selected_scene = {};
		}

		if (ImGui::BeginMenu("Scenes"))
		{
			System::Int32 num_scenes = UnityEngine::SceneManagement::SceneManager::get_sceneCount();
			for (System::Int32 i = 0; i < num_scenes; ++i)
			{
				auto scene = UnityEngine::SceneManagement::SceneManager::GetSceneAt(i);
				auto scene_name = scene.get_name();
				auto scene_name_str = scene_name->_AsString();

				if (ImGui::MenuItem(scene_name_str.data(), nullptr, selected_scene == scene_name_str))
					selected_scene = scene_name_str;
			}

			if (unity_inspector->DontDestroyOnLoad_exist)
				if (ImGui::MenuItem("DontDestroyOnLoad", nullptr, selected_scene == "DontDestroyOnLoad"))
					selected_scene = "DontDestroyOnLoad";

			ImGui::EndMenu();
		}

		if (!selected_scene.empty())
			ImGui::BeginMenu(selected_scene.c_str(), false);

		expand_all_once = false;
		collapse_all_once = false;
		if (ImGui::BeginMenu("Items"))
		{
			if (ImGui::MenuItem("Expand all"))
				expand_all_once = true;

			if (ImGui::MenuItem("Collapse all"))
				collapse_all_once = true;

			ImGui::EndMenu();
		}

		ImGui::EndMenuBar();
	}

	if (text_filter->DrawSearchInput())
		filter_pass_cache.clear();

	if (selected_scene.empty())
	{
		ImGui::Text("Select Scene");
	}
	else
	{
		auto scene = selected_scene == "DontDestroyOnLoad"
			? UnityEngine::SceneManagement::Scene::_GetDontDestroyOnLoadScene()
			: UnityEngine::SceneManagement::SceneManager::GetSceneByName(System::String::New(selected_scene));

		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, 0));

		for (auto obj : *scene.GetRootGameObjects())
			DrawObject(obj);

		ImGui::PopStyleVar();

		ImGui::Dummy(ImGui::GetContentRegionAvail());

		if (ImGui::BeginPopupContextItem("EmptySpaceContext"))
		{
			if (ImGui::BeginMenu("Create Primitive"))
			{
				auto new_obj = CreatePrimitiveObjectMenus(nullptr);

				if (selected_scene == "DontDestroyOnLoad")
					UnityEngine::GameObject::DontDestroyOnLoad(new_obj);

				ImGui::EndMenu();
			}

			ImGui::EndPopup();
		}
	}

	ImGui::End();

	return active;
}

int SceneInspector::_IsObjectPassFilter(UnityEngine::GameObject* obj)
{
	assert(text_filter->IsActive());

	{
		auto& obj_name = obj->get_name()->_AsString();

		if (!obj_name.empty() && obj_name.back() == '\0')
			int a = 0;

		if (text_filter->IsExcluded(obj_name))
			return -1;

		if (!text_filter->HaveIncludes() || text_filter->IsIncluded(obj_name))
			return 0;
	}

	for (auto child : obj->get_transform()->GetGameObjectsView())
		if (auto r = IsObjectPassFilterCached(child); r != -1)
			return r + 1;

	return -1;
}

int SceneInspector::IsObjectPassFilterCached(UnityEngine::GameObject* obj)
{
	assert(text_filter->IsActive());

	if (auto it = filter_pass_cache.find(obj); it != filter_pass_cache.end())
		return it->second;

	return filter_pass_cache[obj] = _IsObjectPassFilter(obj);
}

void SceneInspector::DrawObject(UnityEngine::GameObject* obj)
{
	bool force_open = false;

	if (text_filter->IsActive())
	{
		auto pass_result = IsObjectPassFilterCached(obj);

		if (pass_result == -1)
			return;

		if (pass_result > 0)
			force_open = true;
	}

	ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_SpanFullWidth;

	auto transform = obj->get_transform();
	auto child_count = transform->get_childCount();

	if (obj == unity_inspector->selected_object)
		node_flags |= ImGuiTreeNodeFlags_Selected;

	if (obj == three_pane->selected_object)
		node_flags |= ImGuiTreeNodeFlags_Selected;

	if (child_count == 0)
		node_flags |= ImGuiTreeNodeFlags_Leaf;

	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(-1, -1));
	{
		bool checked = obj->get_activeSelf();
		ImGui::PushID((int32_t)(intptr_t)obj);
		if (ImGui::Checkbox("##checkbox", &checked))
			obj->SetActive(checked);
		ImGui::PopID();
	}
	ImGui::PopStyleVar();

	ImGui::SameLine();

	if (force_open || expand_all_once)
		ImGui::SetNextItemOpen(true, ImGuiCond_Always);
	else
	if (collapse_all_once)
		ImGui::SetNextItemOpen(false, ImGuiCond_Always);

	bool node_opened = ImGui::TreeNodeEx(obj, node_flags, "%s", obj->get_name()->_AsString().data());

	auto try_open_object_inspector = [&]() {
		auto& object_inspector = unity_inspector->OpenNewObjectInspector(three_pane, obj);

		auto scene_window = ImGui::GetCurrentWindow();
		if (!TrySplitOrMergeWindow(scene_window, object_inspector->name, "_ObjectInspector_"))
			SplitWindowInNewDock(scene_window, object_inspector->name);
	};

	// Drag source
	if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_AcceptNoDrawDefaultRect))
	{
		ImGui::SetDragDropPayload("D&D GameObject", &obj, sizeof(&obj));
		ImGui::Text("Moving: %s", obj->get_name()->_AsString().data());
		ImGui::EndDragDropSource();
	}

	// Drop target
	if (ImGui::BeginDragDropTarget())
	{
		auto rect = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
		auto height = rect.GetHeight();

		ImRect above = rect;
		ImRect middle = rect;
		ImRect bellow = rect;

		above.TranslateY(height * -0.4f);
		bellow.TranslateY(height * 0.4f);

		above.Expand(ImVec2(0, height * -0.8f * 0.5f));
		middle.Expand(ImVec2(0, height * -0.4f * 0.5f));
		bellow.Expand(ImVec2(0, height * -0.8f * 0.5f));

		std::optional<RelPos> rel_pos;

		auto color = ImGui::GetStyleColorVec4(ImGuiCol_DragDropTarget);
		auto color_u32 = ImGui::GetColorU32(color);
		auto color_faded = color;
		color_faded.w *= 0.25;
		auto color_faded_u32 = ImGui::GetColorU32(color_faded);

		ImGui::GetWindowDrawList()->AddRect(rect.Min, rect.Max, color_faded_u32, 1.0f);

		if (ImGui::IsMouseHoveringRect(above.Min, above.Max))
		{
			rel_pos = RelPos::Before;
			ImGui::GetWindowDrawList()->AddRect(above.Min, above.Max, color_u32, 3.0f);
		}

		if (ImGui::IsMouseHoveringRect(middle.Min, middle.Max))
		{
			rel_pos = RelPos::InsideLast;
			ImGui::GetWindowDrawList()->AddRect(middle.Min, middle.Max, color_u32, 3.0f);
		}

		if (ImGui::IsMouseHoveringRect(bellow.Min, bellow.Max))
		{
			rel_pos = RelPos::After;
			ImGui::GetWindowDrawList()->AddRect(bellow.Min, bellow.Max, color_u32, 3.0f);
		}

		if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("D&D GameObject"))
		{
			auto from_obj = *(UnityEngine::GameObject**)payload->Data;

			assert(rel_pos.has_value());

			if (child_count > 0 && node_opened && rel_pos == RelPos::After)
				rel_pos = RelPos::InsideFirst;

			MoveObjectHierarchy(from_obj, obj, *rel_pos);
		}

		ImGui::EndDragDropTarget();
	}

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::MenuItem("Inspect"))
			try_open_object_inspector();

		if (ImGui::MenuItem("Inspect in a new window"))
			unity_inspector->OpenNewObjectInspector(nullptr, obj);

		if (ImGui::BeginMenu("Create Primitive"))
		{
			CreatePrimitiveObjectMenus(obj);

			ImGui::EndMenu();
		}

		auto cb_entry = unity_inspector->clipboard->TryPaste<UnityEngine::GameObject>();

		auto on_paste_object = [&](RelPos rel_pos) {
			if (cb_entry.IsCut())
			{
				MoveObjectHierarchy(cb_entry.GetObject(), obj, rel_pos);
				unity_inspector->clipboard->CutDone();
			}
			else
			{
				auto new_obj = (UnityEngine::GameObject*)UnityEngine::Object::Instantiate(cb_entry.GetObject());
				MoveObjectHierarchy(new_obj, obj, rel_pos);
			}
		};

		auto try_paste_object = [&](const char* text, RelPos rel_pos) {
			if (ImGui::MenuItem(text))
				on_paste_object(rel_pos);
		};

		if (ImGui::BeginMenu("Paste", cb_entry))
		{
			if (ImGui::IsItemClicked())
			{
				on_paste_object(RelPos::InsideLast);
				ImGui::CloseCurrentPopup();
			}

			if (ImGui::MenuItem("Child First"))
				on_paste_object(RelPos::InsideFirst);

			if (ImGui::MenuItem("Child Last"))
				on_paste_object(RelPos::InsideLast);

			if (ImGui::MenuItem("Above"))
				on_paste_object(RelPos::Before);

			if (ImGui::MenuItem("Bellow"))
				on_paste_object(RelPos::After);

			ImGui::EndMenu();
		}

		if (ImGui::MenuItem("Copy"))
			unity_inspector->clipboard->Copy(obj);

		if (ImGui::MenuItem("Cut"))
			unity_inspector->clipboard->Cut(obj);

		if (ImGui::MenuItem("Destroy"))
			UnityEngine::Object::Destroy(obj);

		ImGui::EndPopup();
	}

	if (ImGui::IsItemActive() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
		try_open_object_inspector();

	if (node_opened)
	{
		if (child_count > 0)
			for (auto child : transform->GetGameObjectsView())
				DrawObject(child);

		ImGui::TreePop();
	}
}

void SceneInspector::ClearCaches()
{
	filter_pass_cache.clear();
}
