#include "pch.hpp"

#include "ObjectInspector.hpp"
#include "ThreePaneDock.hpp"
#include "UnityInspector.hpp"
#include "InstanceInspector.hpp"

#include "utils/imgui_util.hpp"

#include "common/StringUtils.hpp"

#include "il2cpp/gc_ref.hpp"

#include "System/String.hpp"

#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/Behaviour.hpp"
#include "UnityEngine/LayerMask.hpp"

ObjectInspector::ObjectInspector(UnityInspector* _unity_inspector, const std::shared_ptr<ThreePaneDock>& _three_pane, int _id, UnityEngine::GameObject* _obj)
	: BaseInspector(_unity_inspector, _three_pane, _obj->get_name()->AsString() + "##_ObjectInspector_" + su::u8(_id), _id)
	, obj{ _obj }
	, transform{ _obj->get_transform() }
{
}

ObjectInspector::~ObjectInspector()
{
	if (three_pane)
	{
		if (three_pane->selected_object == obj.get_obj())
			three_pane->selected_object = nullptr;

		three_pane->RemoveObjectInspector(this);
	}
}

bool ObjectInspector::Draw()
{
	assert(id != 0);

	if (three_pane && three_pane.get() != last_three_pane)
	{
		last_three_pane = three_pane.get();
		ImGui::SetNextWindowDockID(three_pane->middle);
	}

	bool active = true;
	ImGui::SetNextWindowSizeConstraints(ImVec2(400, 400), ImVec2(2000, 1000));
	ImGui::Begin(name.c_str(), &active);

	if (!ShouldRenderWindow(name.c_str()))
	{
		ImGui::End();
		return active;
	}

	// If detached
	if (three_pane && !three_pane->IsInsideSplit(ImGui::GetCurrentWindow()->DockNode))
	{
		if (three_pane->selected_object == obj.get_obj())
			three_pane->selected_object = nullptr;

		three_pane->RemoveObjectInspector(this);

		if (three_pane->object_inspectors.empty())
			three_pane->should_recreate = true;

		three_pane = {};
	}

	if (obj)
	{
		if (ImGui::IsWindowFocused())
		{
			unity_inspector->selected_object = obj.get_obj();

			if (three_pane)
				three_pane->selected_object = obj.get_obj();
		}

		if (ImGui::BeginTable("Object Info", 2, ImGuiTableFlags_Resizable))
		{
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 150.0f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 50.0f);

			int row_id = 0;

			WithImGuiID(row_id, [&]() {
				MiniTableRow2("Name", [&]() {
					auto read_func = [&]() { return obj->get_name()->AsU16StringView(); };
					auto write_func = [&](const auto& new_str) { obj->set_name(System::String::New(new_str)); };
					if (MiniFieldText(read_func, write_func))
						unity_inspector->ClearSceneCaches(); // scene inspectors have cached object names
				});
			});

			WithImGuiID(row_id, [&]() {
				MiniTableRow2("Full Path", [&]() {
					auto read_func = [&]() { return std::string_view(GetFullPath()); };
					auto write_func = nullptr;
					MiniFieldText(read_func, write_func);
				});
			});

			WithImGuiID(row_id, [&]() {
				MiniTableRow2("Tag", [&]() {
					auto read_func = [&]() { return obj->get_tag()->AsU16StringView(); };
					auto write_func = [&](const auto& new_str) { obj->set_tag(System::String::New(new_str)); };
					MiniFieldText(read_func, write_func);
				});
			});

			WithImGuiID(row_id, [&]() {
				MiniTableRow2("Layer", [&]() {
					auto read_func = [&]() { return UnityEngine::LayerMask::LayerToName(obj->get_layer())->AsU16StringView(); };
					auto write_func = [&](const auto& new_str) { obj->set_layer(UnityEngine::LayerMask::NameToLayer(System::String::New(new_str))); };
					MiniFieldText(read_func, write_func);
				});
			});

			WithImGuiID(row_id, [&]() {
				MiniTableRow2("Active", [&]() {
					bool checked = obj->get_activeSelf();
					if (ImGui::Checkbox("##active", &checked))
						obj->SetActive(checked);
				});
			});

			WithImGuiID(row_id, [&]() {
				MiniTableRow2("Local Position", [&]() {
					auto read_func = [&]() { return transform->get_localPosition(); };
					auto write_func = [&](const auto& pos) { transform->set_localPosition(pos); };
					MiniFieldSlider3(10, read_func, write_func);
				});
			});
			WithImGuiID(row_id, [&]() {
				MiniTableRow2("Local Angles", [&]() {
					auto read_func = [&]() { return transform->get_localEulerAngles(); };
					auto write_func = [&](const auto& pos) { transform->set_localEulerAngles(pos); };
					MiniFieldSlider3(360, read_func, write_func);
				});
			});
			WithImGuiID(row_id, [&]() {
				MiniTableRow2("Local Scale", [&]() {
					auto read_func = [&]() { return transform->get_localScale(); };
					auto write_func = [&](const auto& pos) { transform->set_localScale(pos); };
					MiniFieldSlider3(10, read_func, write_func);
				});
			});

			ImGui::EndTable();

			ImGui::BeginGroup();
			ImGui::Text("Components");
			ImGui::Separator();

			for (auto comp : *obj->GetComponents())
			{
				ImGui::PushID((int)(intptr_t)comp);

				if (auto beh = comp->TryDownCast<UnityEngine::Behaviour>())
				{
					bool checked = beh->get_enabled();
					if (ImGui::Checkbox("##checkbox", &checked))
						beh->set_enabled(checked);

					ImGui::SameLine();
				}

				{
					ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_SpanFullWidth;

					if (comp == unity_inspector->selected_instance)
						node_flags |= ImGuiTreeNodeFlags_Selected;

					if (three_pane)
						if (comp == three_pane->selected_instance)
							node_flags |= ImGuiTreeNodeFlags_Selected;

					bool opened = ImGui::TreeNodeEx("##comp", node_flags, "%s", comp->GetClass()->GetName().data());

					auto try_open_component_inspector = [&]() {
						auto& component_inspector = unity_inspector->OpenNewInstanceInspector(three_pane, comp);

						if (!three_pane)
						{
							auto object_window = ImGui::GetCurrentWindow();

							if (!TrySplitOrMergeWindow(object_window, component_inspector->name, "_InstanceInspector_"))
								SplitWindowInNewDock(object_window, component_inspector->name);
						}
					};

					if (ImGui::BeginPopupContextItem())
					{
						if (ImGui::MenuItem("Inspect"))
							try_open_component_inspector();

						if (ImGui::MenuItem("Inspect in a new window"))
							unity_inspector->OpenNewInstanceInspector(nullptr, comp);

						if (ImGui::MenuItem("Destroy"))
							UnityEngine::Object::Destroy(comp);

						ImGui::EndPopup();
					}

					if (ImGui::IsItemActive() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
						try_open_component_inspector();

					if (opened)
						ImGui::TreePop();
				}

				ImGui::PopID();
			}
			ImGui::EndGroup();
		}
	}
	else
	{
		ImGui::Text("Object Destroyed");
		obj = {};
	}

	ImGui::End();

	return active;
}

std::string& ObjectInspector::GetFullPath()
{
	obj_full_path_cache.clear();

	auto tmp = obj.get_obj();

	while (tmp)
	{
		obj_full_path_cache = tmp->get_name()->AsString() + std::move(obj_full_path_cache);
		obj_full_path_cache = "/" + std::move(obj_full_path_cache);

		if (auto parent = tmp->get_transform()->get_parent())
			tmp = parent->get_gameObject();
		else
			break;
	}

	return obj_full_path_cache;
}
