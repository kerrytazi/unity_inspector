#include "pch.hpp"

#include "InstanceInspector.hpp"
#include "ThreePaneDock.hpp"
#include "UnityInspector.hpp"

#include "utils/imgui_util.hpp"
#include "utils/MyImGuiTextFilter.hpp"

#include "common/StringUtils.hpp"

#include "il2cpp/gc_ref.hpp"
#include "il2cpp/Class.hpp"
#include "il2cpp/Property.hpp"

#include "System/String.hpp"

InstanceInspector::InstanceInspector(UnityInspector* _unity_inspector, const std::shared_ptr<ThreePaneDock>& _three_pane, int _id, System::Object* _obj)
	: BaseInspector(_unity_inspector, _three_pane, std::string(_obj->GetClass()->GetName()) + "##_InstanceInspector_" + su::u8(_id), _id)
	, obj{ make_wref(_obj) }
{
	text_filter_field = std::make_unique<MyImGuiTextFilter>();
	text_filter_property = std::make_unique<MyImGuiTextFilter>();
}

InstanceInspector::~InstanceInspector()
{
	if (three_pane)
	{
		if (three_pane->selected_instance == obj.get_obj())
			three_pane->selected_instance = nullptr;

		three_pane->RemoveInstanceInspector(this);
	}
}

bool InstanceInspector::Draw()
{
	assert(id != 0);

	if (three_pane && three_pane.get() != last_three_pane)
	{
		last_three_pane = three_pane.get();
		ImGui::SetNextWindowDockID(three_pane->right);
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
		if (three_pane->selected_instance == obj.get_obj())
			three_pane->selected_instance = nullptr;

		three_pane->RemoveInstanceInspector(this);

		if (three_pane->component_inspectors.empty())
			three_pane->should_recreate = true;

		three_pane = {};
	}

	if (obj)
	{
		if (ImGui::IsWindowFocused())
		{
			unity_inspector->selected_instance = obj.get_obj();

			if (three_pane)
				three_pane->selected_instance = obj.get_obj();
		}

		if (ImGui::CollapsingHeader("Fields"))
		{
			WithImGuiID(0, [&]() { text_filter_field->DrawSearchInput(); });

			if (ImGui::BeginTable("Instance Fields", 4, ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchSame))
			{
				ImGui::TableSetupColumn("Class", ImGuiTableColumnFlags_WidthFixed, 200.0f);
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 200.0f);
				ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 200.0f);
				ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

				ImGui::TableHeadersRow();

				int row_id = 0 + 100000;

				auto k = obj->GetClass();

				while (k)
				{
					for (auto field : k->GetFields())
					{
						if (!field->IsInstance())
							continue;

						auto type = field->GetType();

						if (text_filter_field->IsActive())
						{
							if (text_filter_field->IsExcluded(k->GetName()) ||
								text_filter_field->IsExcluded(field->GetName()) ||
								text_filter_field->IsExcluded(field->GetType()->_GetName()))
							{
								continue;
							}

							if (text_filter_field->HaveIncludes())
							{
								if (!text_filter_field->IsIncluded(k->GetName()) &&
									!text_filter_field->IsIncluded(field->GetName()) &&
									!text_filter_field->IsIncluded(field->GetType()->_GetName()))
								{
									continue;
								}
							}
						}

						WithImGuiID(row_id, [&]() {
							ImGui::TableNextRow();
							ImGui::TableNextColumn();

							ImGui::Selectable("##Row", false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap);

							if (ImGui::BeginPopupContextItem())
							{
								if (ImGui::MenuItem("Copy Class"))
								{
									ImGui::SetClipboardText(k->GetName().data());
								}
								if (ImGui::MenuItem("Copy Name"))
								{
									ImGui::SetClipboardText(field->GetName().data());
								}
								if (ImGui::MenuItem("Copy Type"))
								{
									ImGui::SetClipboardText(field->GetType()->_GetName().data());
								}
								ImGui::EndPopup();
							}

							ImGui::SameLine();
							ImGui::TextColored(g_color_class, "%s", k->GetName().data());
							ImGui::TableNextColumn();
							ImGui::TextColored(g_color_name, "%s", field->GetName().data());
							ImGui::TableNextColumn();
							ImGui::TextColored(g_color_type, "%s", field->GetType()->_GetName().data());
							ImGui::TableNextColumn();

							ImGui::PushItemWidth(-1);
							auto handled = InputValueSimple(field->GetInstance(obj.get_obj()), field->GetType()).has_value();
							ImGui::PopItemWidth();

							if (handled)
								return;
						});
					}

					k = k->GetBase();
				}
			}

			ImGui::EndTable();
		}

		if (ImGui::CollapsingHeader("Properties"))
		{
			WithImGuiID(1, [&]() { text_filter_property->DrawSearchInput(); });

			if (ImGui::BeginTable("Instance Properties", 4, ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchSame))
			{
				ImGui::TableSetupColumn("Class", ImGuiTableColumnFlags_WidthFixed, 200.0f);
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 200.0f);
				ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 200.0f);
				ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

				ImGui::TableHeadersRow();

				int row_id = 0 + 200000;

				auto k = obj->GetClass();

				while (k)
				{
					for (auto prop : k->GetProperties())
					{
						auto mget = prop->GetGetMethod();
						auto mset = prop->GetSetMethod();

						auto prop_type = mget
							? mget->GetReturnType()
							: mset->GetParameterAt(0);

						if (text_filter_property->IsActive())
						{
							if (text_filter_property->IsExcluded(k->GetName()) ||
								text_filter_property->IsExcluded(prop->GetName()) ||
								text_filter_property->IsExcluded(prop_type->_GetName()))
							{
								continue;
							}

							if (text_filter_property->HaveIncludes())
							{
								if (!text_filter_property->IsIncluded(k->GetName()) &&
									!text_filter_property->IsIncluded(prop->GetName()) &&
									!text_filter_property->IsIncluded(prop_type->_GetName()))
								{
									continue;
								}
							}
						}

						WithImGuiID(row_id, [&]() {
							ImGui::TableNextRow();
							ImGui::TableNextColumn();

							ImGui::Selectable("##Row", false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap);

							if (ImGui::BeginPopupContextItem())
							{
								if (ImGui::MenuItem("Copy Class"))
								{
									ImGui::SetClipboardText(k->GetName().data());
								}
								if (ImGui::MenuItem("Copy Name"))
								{
									ImGui::SetClipboardText(prop->GetName().data());
								}
								if (ImGui::MenuItem("Copy Type"))
								{
									ImGui::SetClipboardText(prop_type->_GetName().data());
								}
								if (ImGui::MenuItem("Copy Value"))
								{
									if (auto it = prop_results.find(mget); it != prop_results.end())
									{
										auto& opt = it->second;

										if (opt.has_value() && opt->is_alive())
										{
											auto obj = opt->get_obj();
											auto str_repr = obj->DynamicInvoke<System::String*>("ToString");
											ImGui::SetClipboardText(str_repr->_AsString().c_str());
										}
									}
								}
								ImGui::EndPopup();
							}

							ImGui::SameLine();
							ImGui::TextColored(g_color_class, "%s", k->GetName().data());
							ImGui::TableNextColumn();
							ImGui::TextColored(g_color_name, "%s", prop->GetName().data());
							ImGui::TableNextColumn();
							ImGui::TextColored(g_color_type, "%s", prop_type->_GetName().data());
							ImGui::TableNextColumn();

							// Not supported for now
							if (!mget)
							{
								ImGui::TextColored(g_color_error, "No get() method");
								return;
							}

							if (ConditionalImGuiDisabled(!mget || mget->GetParametersCount() != 0, [&]() { return ImGui::Button("get") || unity_inspector->auto_call_get; }))
							{
								if (auto res = mget->RuntimeInvoke<System::Object*>(mget->IsStatic() ? nullptr : obj.get_obj()))
									prop_results[mget] = make_ref(*res);
								else
									prop_results[mget] = std::nullopt;
							}

							ImGui::SameLine();

							if (ConditionalImGuiDisabled(!mset || mset->GetParametersCount() != 1, [&]() { return ImGui::Button("set"); }))
							{
								// TODO
							}

							ImGui::SameLine();

							if (auto it = prop_results.find(mget); it != prop_results.end())
							{
								auto& opt = it->second;

								if (opt.has_value())
								{
									if (opt->is_alive())
									{
										auto obj = opt->get_obj();
										void* inst = &obj;

										if (obj->GetClass()->IsValueType())
											inst = obj->Unbox();

										ImGui::PushItemWidth(-1);
										auto handled = ConditionalImGuiDisabled(true, [&]() { return InputValueSimple(inst, obj->GetClass()->GetType()); }).has_value();
										ImGui::PopItemWidth();

										if (handled)
										{
											return;
										}
										else
										{
											ImGui::TextColored(g_color_error, "Unknown Display");
										}
									}
									else
									{
										ImGui::TextColored(g_color_error, "GC collected");
									}
								}
								else
								{
									ImGui::TextColored(g_color_error, "Error during get()");
								}
							}
						});
					}

					k = k->GetBase();
				}
			}

			ImGui::EndTable();
		}
	}
	else
	{
		ImGui::Text("Instance Destroyed");
		obj = {};
	}

	ImGui::End();

	return active;
}
