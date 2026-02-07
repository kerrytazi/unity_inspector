#pragma once

#include "common/StringUtils.hpp"
#include "common/ExitScope.hpp"
#include "common/templates.hpp"
#include "UnityEngine/Vector3.hpp"

#include "imgui.h"

#include <string>
#include <string_view>

inline ImVec4 g_color_disabled = ImVec4(.5, .5, .5, 1);
inline ImVec4 g_color_class = ImVec4(.7, 1, .7, 1);
inline ImVec4 g_color_name = ImVec4(1, 1, .6, 1);
inline ImVec4 g_color_type = ImVec4(.6, .5, .9, 1);
inline ImVec4 g_color_error = ImVec4(1, .7, .7, 1);

struct IMGUI_API ImGuiWindow;

namespace il2cpp { class Type; }

void SplitWindowInNewDock(
	ImGuiWindow* left_window,
	const std::string& right_name);

bool TrySplitOrMergeWindow(
	ImGuiWindow* left_window,
	const std::string& right_name,
	std::string_view merge_with);

template <typename TReadFunc, typename TWriteFunc>
bool MiniFieldText(TReadFunc&& read_func, TWriteFunc&& write_func)
{
	constexpr bool is_write_null = std::is_null_pointer_v<std::remove_reference_t<TWriteFunc>>;

	ImGuiInputTextFlags flags = 0;
	if (is_write_null)
		flags |= ImGuiInputTextFlags_ReadOnly;
	else
		flags |= ImGuiInputTextFlags_EnterReturnsTrue;

	if constexpr (std::is_same_v<std::invoke_result_t<TReadFunc>, std::u16string_view>)
	{
		char buf[1024];
		auto orig_name = read_func();
		auto buf_size = su::u8(buf, sizeof(buf), orig_name);
		buf[buf_size] = '\0';

		ImGui::SetNextItemWidth(-FLT_MIN);
		if (ImGui::InputText("##MiniFieldText2", buf, sizeof(buf)), flags)
		{
			char16_t buf16[1024];
			auto buf16_size = su::u16(buf16, sizeof(buf16)/sizeof(buf16[0]), (const char*)buf);
			write_func(std::u16string_view(buf16, buf16_size));
			return true;
		}
	}
	else
	if constexpr (std::is_same_v<std::invoke_result_t<TReadFunc>, std::string_view>)
	{
		if constexpr (is_write_null)
		{
			auto orig_name = read_func();
			ImGui::SetNextItemWidth(-FLT_MIN);
			ImGui::InputText("##MiniFieldText", (char*)orig_name.data(), orig_name.size() + 1, flags);
		}
		else
		{
			char buf[1024]{};
			auto orig_name = read_func();
			memcpy(buf, orig_name.data(), orig_name.size());

			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::InputText("##MiniFieldText", buf, sizeof(buf)), flags)
			{
				write_func(std::string_view(buf));
				return true;
			}
		}
	}
	else
	{
		static_assert(templates::always_false<TReadFunc>, "Not Implemented");
	}

	return false;
}

template <typename TReadFunc, typename TWriteFunc>
void MiniFieldSlider3(float min_max, TReadFunc&& read_func, TWriteFunc&& write_func)
{
	bool changed = false;
	UnityEngine::Vector3 val = read_func();

	char buf[128]{};
	{
		char* it = buf;
		char* end = buf + sizeof(buf);
		it += su::u8(it, end - it, val.x);
		it += su::u8(it, end - it, ", ");
		it += su::u8(it, end - it, val.y);
		it += su::u8(it, end - it, ", ");
		it += su::u8(it, end - it, val.z);
	}

	float num_items = 3;
	float width = ImGui::GetColumnWidth(1);
	float spacing = ImGui::GetStyle().ItemSpacing.x;
	float half = width / 2 - spacing;
	float item_width = half / num_items;

	if (width >= 600)
		ImGui::SetNextItemWidth(half);
	else
		ImGui::SetNextItemWidth(-1);

	if (ImGui::InputText("##Value Full", buf, sizeof(buf), ImGuiInputTextFlags_EnterReturnsTrue))
	{
		UnityEngine::Vector3 result;
		const char* it = buf;
		const char* end = buf + sizeof(buf);
		while (*it == ' ') ++it;

		if (auto r = std::from_chars(it, end, result.x); r.ec == std::errc{})
			it = r.ptr;
		else
			return;

		while (*it == ' ') ++it;
		if (*it == ',') ++it;
		while (*it == ' ') ++it;

		if (auto r = std::from_chars(it, end, result.y); r.ec == std::errc{})
			it = r.ptr;
		else
			return;

		while (*it == ' ') ++it;
		if (*it == ',') ++it;
		while (*it == ' ') ++it;

		if (auto r = std::from_chars(it, end, result.z); r.ec == std::errc{})
			it = r.ptr;
		else
			return;

		while (*it == ' ') ++it;

		if (*it != '\0')
			return;

		changed = true;
		val = result;
	}

	if (width >= 600)
	{
		ImGui::SameLine();
		ImGui::SetNextItemWidth(item_width);
		if (ImGui::SliderFloat("##Value x", &val.x, -min_max, min_max))
			changed = true;
		ImGui::SameLine();
		ImGui::SetNextItemWidth(item_width);
		if (ImGui::SliderFloat("##Value y", &val.y, -min_max, min_max))
			changed = true;
		ImGui::SameLine();
		ImGui::SetNextItemWidth(item_width);
		if (ImGui::SliderFloat("##Value z", &val.z, -min_max, min_max))
			changed = true;
	}

	if (changed)
		write_func(val);
}

template <typename TFunc>
void MiniTableRow2(std::string_view name, TFunc&& func)
{
	ImGui::TableNextRow();
	ImGui::TableNextColumn();
	ImGui::AlignTextToFramePadding();
	ImGui::Text("%s", name.data());
	ImGui::TableNextColumn();
	func();
}

template <typename TFunc1, typename TFunc2>
void MiniTableRow3(std::string_view name, TFunc1&& func1, TFunc2&& func2)
{
	MiniTableRow2(name, std::move(func1));
	ImGui::TableNextColumn();
	func2();
}

template <typename TFunc>
void WithImGuiID(int&& id, TFunc&& func)
{
	ImGui::PushID(id);
	ExitScope _([]() { ImGui::PopID(); });
	func();
}

template <typename TFunc>
void WithImGuiID(int& id, TFunc&& func)
{
	WithImGuiID(std::move(id), std::move(func));
	id += 1;
}

template <typename TFunc>
auto ConditionalImGuiDisabled(bool read_only, TFunc&& func)
{
	if (read_only)
	{
		ImGui::PushStyleColor(ImGuiCol_TextDisabled, g_color_disabled);
		ImGui::BeginDisabled();
	}

	ExitScope _([&]() {
		if (read_only)
		{
			ImGui::EndDisabled();
			ImGui::PopStyleColor();
		}
	});

	return func();
}

std::optional<bool> InputValueSimple(void* val, const il2cpp::Type* type);

bool ShouldRenderWindow(const char* name);
