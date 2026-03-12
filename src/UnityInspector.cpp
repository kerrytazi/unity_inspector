#include "pch.hpp"

#include "UnityInspector.hpp"

#include "UnityEngine/Input.hpp"
#include "UnityEngine/SceneManagement/SceneManager.hpp"
#include "UnityEngine/SceneManagement/Scene.hpp"

#include "InstanceInspector.hpp"
#include "ObjectInspector.hpp"
#include "SceneInspector.hpp"
#include "ThreePaneDock.hpp"
#include "Clipboard.hpp"

template <typename T> requires std::is_base_of_v<BaseInspector, T>
static int FindEmptyID(const std::vector<std::shared_ptr<T>>& inspectors)
{
	int new_id = 1;

	for (int i = 0; i < inspectors.size(); ++i, ++new_id)
	{
		auto it = std::ranges::find(inspectors, new_id, [](const auto& exp) { return exp->id; });

		if (it == inspectors.end())
			break;
	}

	return new_id;
}

template <typename T, typename... TArgs> requires std::is_base_of_v<BaseInspector, T>
static std::shared_ptr<T>& OpenNewInspector(UnityInspector* unity_inspector, const std::shared_ptr<ThreePaneDock>& _three_pane, std::vector<std::shared_ptr<T>>& inspectors, TArgs&&... args)
{
	int new_id = FindEmptyID(inspectors);
	return inspectors.emplace_back(std::make_shared<T>(unity_inspector, _three_pane, new_id, std::forward<TArgs>(args)...));
}

UnityInspector::UnityInspector()
{
	clipboard = std::make_unique<Clipboard>();
}

UnityInspector::~UnityInspector()
{
}

void UnityInspector::Load()
{
	DontDestroyOnLoad_exist = UnityEngine::SceneManagement::Scene::_GetDontDestroyOnLoadScene().IsValid();
}

void UnityInspector::Update()
{
	if (dockspace_active)
		return;

	if (UnityEngine::Input::GetKeyDown(UnityEngine::KeyCode::U) &&
		UnityEngine::Input::GetKey(UnityEngine::KeyCode::LeftAlt))
	{
		dockspace_active = true;

		if (scene_inspectors.empty())
			OpenNewSceneInspector();
	}
}

bool UnityInspector::IsForceImGui()
{
	return dockspace_active;
}

void UnityInspector::OnPostImGuiMenu()
{
	if (dockspace_active && ImGui::IsKeyDown(ImGuiKey_LeftAlt) && ImGui::IsKeyPressed(ImGuiKey_U, false))
		dockspace_active = false;

	if (!dockspace_active)
		return;

	ImGui::SetNextWindowPos(ImVec2(0, 0));
	ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::Begin("Unity Inspector", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_MenuBar);
	ImGui::PopStyleVar();

	ImGuiID dockspace_id = ImGui::GetID("Unity Inspector Dockspace");
	ImGui::DockSpace(dockspace_id, ImVec2(), ImGuiDockNodeFlags_PassthruCentralNode);

	if (ImGui::BeginMenuBar())
	{
		if (ImGui::BeginMenu("Unity Inspector"))
		{
			if (ImGui::MenuItem("New Scene Inspector"))
				OpenNewSceneInspector();

			if (ImGui::MenuItem("Close"))
				dockspace_active = false;

			ImGui::MenuItem("Auto Get", nullptr, &auto_call_get);

			if (ImGui::BeginMenu("UI Scale"))
			{
				auto& scale = ImGui::GetStyle().FontScaleMain;

				auto add_item = [&](const char* text, float val) {
					bool selected = val == scale;

					if (ImGui::MenuItem(text, nullptr, &selected))
						scale = val;
				};

				add_item( "25%", 0.25f);
				add_item( "50%", 0.50f);
				add_item( "75%", 0.75f);
				add_item("100%", 1.00f);
				add_item("125%", 1.25f);
				add_item("150%", 1.50f);
				add_item("175%", 1.75f);
				add_item("200%", 2.00f);
				add_item("250%", 2.50f);
				add_item("300%", 3.00f);
				add_item("400%", 4.00f);

				ImGui::EndMenu();
			}

			ImGui::EndMenu();
		}

		ImGui::EndMenuBar();
	}

	for (auto& scene_inspector : scene_inspectors)
	{
		if (!scene_inspector->three_pane)
			continue;
		if (!scene_inspector->three_pane->should_recreate)
			continue;

		auto prev_pane = std::move(scene_inspector->three_pane);

		scene_inspector->three_pane = std::make_shared<ThreePaneDock>(scene_inspector->id);

		for (auto& weak_component_inspector : prev_pane->component_inspectors)
			weak_component_inspector.lock()->three_pane = scene_inspector->three_pane;

		for (auto& weak_object_inspector : prev_pane->object_inspectors)
			weak_object_inspector.lock()->three_pane = scene_inspector->three_pane;

		assert(prev_pane.use_count() == 1);
	}

	bool anything_opened = false;

	auto draw_inspectors = [&](auto& inspectors) {
		for (auto it = inspectors.begin(); it != inspectors.end();)
		{
			if (!(*it)->Draw())
				it = inspectors.erase(it);
			else
				++it;

			anything_opened = true;
		}
	};

	// Reset each frame.
	selected_instance = nullptr;
	selected_object = nullptr;

	// Order of draw_inspectors is important!
	draw_inspectors(component_inspectors);
	draw_inspectors(object_inspectors);
	draw_inspectors(scene_inspectors);

	ImGui::End();

	if (!anything_opened)
		dockspace_active = false;
}

void UnityInspector::ClearSceneCaches()
{
	for (auto& insp : scene_inspectors)
		insp->ClearCaches();
}

std::shared_ptr<InstanceInspector>& UnityInspector::OpenNewInstanceInspector(const std::shared_ptr<ThreePaneDock>& _three_pane, System::Object* obj)
{
	auto& inspector = OpenNewInspector(this, _three_pane, component_inspectors, obj);

	if (_three_pane)
		_three_pane->component_inspectors.push_back(inspector);

	return inspector;
}

std::shared_ptr<ObjectInspector>& UnityInspector::OpenNewObjectInspector(const std::shared_ptr<ThreePaneDock>& _three_pane, UnityEngine::GameObject* obj)
{
	auto& inspector = OpenNewInspector(this, _three_pane, object_inspectors, obj);

	if (_three_pane)
		_three_pane->object_inspectors.push_back(inspector);

	return inspector;
}

std::shared_ptr<SceneInspector>& UnityInspector::OpenNewSceneInspector()
{
	return OpenNewInspector(this, nullptr, scene_inspectors);
}
