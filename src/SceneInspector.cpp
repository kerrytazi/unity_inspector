#include "pch.hpp"

#include "SceneInspector.hpp"
#include "ThreePaneDock.hpp"
#include "UnityInspector.hpp"
#include "ObjectInspector.hpp"

#include "utils/imgui_util.hpp"
#include "utils/MyImGuiTextFilter.hpp"

#include "common/StringUtils.hpp"

#include "System/primitives.hpp"
#include "System/String.hpp"

#include "UnityEngine/SceneManagement/SceneManager.hpp"
#include "UnityEngine/SceneManagement/Scene.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"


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

		text_filter->DrawContextMenuItem();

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

	text_filter->DrawSearchInput();

	if (selected_scene.empty())
	{
		ImGui::Text("Select Scene");
	}
	else
	{
		auto scene = selected_scene == "DontDestroyOnLoad"
			? UnityEngine::SceneManagement::Scene::_GetDontDestroyOnLoadScene()
			: UnityEngine::SceneManagement::SceneManager::GetSceneByName(System::String::New(selected_scene));

		for (auto obj : *scene.GetRootGameObjects())
			DrawObject(obj);
	}

	ImGui::End();

	return active;
}

int SceneInspector::IsObjectPassFilter(UnityEngine::GameObject* obj)
{
	assert(text_filter->IsActive());

	auto obj_name = obj->get_name()->_AsString();
	if (text_filter->IsIncluded(obj_name) && !text_filter->IsExcluded(obj_name))
		return 0;

	for (auto child : obj->get_transform()->GetGameObjectsView())
		if (auto r = IsObjectPassFilter(child); r != -1)
			return r + 1;

	return -1;
}

void SceneInspector::DrawObject(UnityEngine::GameObject* obj)
{
	bool force_open = false;

	if (text_filter->IsActive())
	{
		auto pass_result = IsObjectPassFilter(obj);

		if (pass_result == -1)
			return;

		if (pass_result > 0)
			force_open = true;
	}

	ImGuiTreeNodeFlags node_flags = 0;

	auto transform = obj->get_transform();
	auto child_count = transform->get_childCount();

	if (obj == unity_inspector->selected_object_)
		node_flags |= ImGuiTreeNodeFlags_Selected;

	if (obj == three_pane->selected_object)
		node_flags |= ImGuiTreeNodeFlags_Selected;

	if (child_count == 0)
		node_flags |= ImGuiTreeNodeFlags_Leaf;

	bool checked = obj->get_activeSelf();
	ImGui::PushID((int32_t)(intptr_t)obj);
	if (ImGui::Checkbox("##checkbox", &checked))
		obj->SetActive(checked);
	ImGui::PopID();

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

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::MenuItem("Inspect"))
			try_open_object_inspector();

		if (ImGui::MenuItem("Inspect in a new window"))
			unity_inspector->OpenNewObjectInspector(nullptr, obj);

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
