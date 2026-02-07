#include "pch.hpp"

#include "utils/imgui_util.hpp"

#include "il2cpp/Type.hpp"

#include "System/primitives.hpp"
#include "System/String.hpp"

#include "UnityEngine/Vector2.hpp"
#include "UnityEngine/Vector3.hpp"
#include "UnityEngine/Vector4.hpp"
#include "UnityEngine/Vector2Int.hpp"
#include "UnityEngine/Vector3Int.hpp"
#include "UnityEngine/Rect.hpp"
#include "UnityEngine/RectInt.hpp"
#include "UnityEngine/Quaternion.hpp"
#include "UnityEngine/LayerMask.hpp"

#include "imgui_internal.h"

void SplitWindowInNewDock(ImGuiWindow* left_window, const std::string& right_name)
{
	ImGuiID split_id = ImGui::GetID((std::string(left_window->Name) + "_Dock").c_str());

	ImGuiID left_id = 0;
	ImGuiID right_id = 0;

	ImGui::DockBuilderAddNode(split_id);
	ImGui::DockBuilderSetNodePos(split_id, left_window->Pos);
	auto new_size = left_window->Size;
	if (new_size.x < 700) new_size.x += 400;
	ImGui::DockBuilderSetNodeSize(split_id, new_size);

	ImGui::DockBuilderSplitNode(split_id, ImGuiDir_Left, 0.5f, &left_id, &right_id);
	ImGui::DockBuilderDockWindow(left_window->Name, left_id);
	ImGui::DockBuilderDockWindow(right_name.c_str(), right_id);

	ImGui::DockBuilderFinish(split_id);
}

bool TrySplitOrMergeWindow(ImGuiWindow* left_window, const std::string& right_name, std::string_view merge_with)
{
	if (!left_window->DockNode)
		return false;
	if (!left_window->DockNode->ParentNode)
		return false;

	auto parent = left_window->DockNode->ParentNode;

	auto sibling_node = parent->ChildNodes[0];
	if (left_window->DockNode == sibling_node)
		sibling_node = parent->ChildNodes[1];

	// If left_window was splitted before but now have no siblings.
	// FIXME: sibling_node may exist but be in invalid state.
	// As a workaround we check VisibleWindow.
	if (sibling_node && (!sibling_node->VisibleWindow || std::string_view(sibling_node->VisibleWindow->Name).find(merge_with) != std::string_view::npos))
	{
		ImGui::DockBuilderDockWindow(right_name.c_str(), sibling_node->ID);
	}
	else
		// If can't split then just add new window to tabs.
	{
		ImGui::DockBuilderDockWindow(right_name.c_str(), left_window->DockNode->ID);
	}

	ImGui::DockBuilderFinish(parent->ID);

	return true;
}

std::optional<bool> InputValueSimple(void* val, const il2cpp::Type* type)
{
	if (type->IsTypeFastSearch())
	{
		// primitives
		if (type->IsTypeClass<System::Boolean>())
			return ImGui::Checkbox("##field", (bool*)val);

		if (type->IsTypeClass<System::SByte>())
			return ImGui::InputScalar("##field", ImGuiDataType_S8, val);

		if (type->IsTypeClass<System::Byte>())
			return ImGui::InputScalar("##field", ImGuiDataType_U8, val);

		if (type->IsTypeClass<System::Int16>())
			return ImGui::InputScalar("##field", ImGuiDataType_S16, val);

		if (type->IsTypeClass<System::UInt16>())
			return ImGui::InputScalar("##field", ImGuiDataType_U16, val);

		if (type->IsTypeClass<System::Int32>())
			return ImGui::InputScalar("##field", ImGuiDataType_S32, val);

		if (type->IsTypeClass<System::UInt32>())
			return ImGui::InputScalar("##field", ImGuiDataType_U32, val);

		if (type->IsTypeClass<System::Int64>() || type->IsTypeClass<System::IntPtr>())
			return ImGui::InputScalar("##field", ImGuiDataType_S64, val);

		if (type->IsTypeClass<System::UInt64>() || type->IsTypeClass<System::UIntPtr>())
			return ImGui::InputScalar("##field", ImGuiDataType_U64, val);

		if (type->IsTypeClass<System::Single>())
			return ImGui::InputScalar("##field", ImGuiDataType_Float, val);

		if (type->IsTypeClass<System::Double>())
			return ImGui::InputScalar("##field", ImGuiDataType_Double, val);


		// string is not primitive but common
		if (type->IsTypeClass<System::String>())
		{
			auto pstr = static_cast<System::String**>(val);
			auto read_func = [&]() { return (*pstr)->AsU16StringView(); };
			auto write_func = [&](const auto& new_str) { *pstr = System::String::New(new_str); };
			return MiniFieldText(read_func, write_func);
		}
	}

	// well known structs
	if (type->IsTypeClass<UnityEngine::Vector2Int>())
		return ImGui::InputScalarN("##field", ImGuiDataType_S32, val, 2);

	if (type->IsTypeClass<UnityEngine::Vector3Int>())
		return ImGui::InputScalarN("##field", ImGuiDataType_S32, val, 3);

	if (type->IsTypeClass<UnityEngine::Vector2>())
		return ImGui::InputScalarN("##field", ImGuiDataType_Float, val, 2);

	if (type->IsTypeClass<UnityEngine::Vector3>())
		return ImGui::InputScalarN("##field", ImGuiDataType_Float, val, 3);

	if (type->IsTypeClass<UnityEngine::Vector4>())
		return ImGui::InputScalarN("##field", ImGuiDataType_Float, val, 4);

	if (type->IsTypeClass<UnityEngine::RectInt>())
		return ImGui::InputScalarN("##field", ImGuiDataType_S32, val, 4);

	if (type->IsTypeClass<UnityEngine::Rect>())
		return ImGui::InputScalarN("##field", ImGuiDataType_Float, val, 4);


	if (type->IsTypeClass<UnityEngine::Quaternion>())
		return ImGui::InputScalarN("##field", ImGuiDataType_Float, val, 4);


	if (type->IsTypeClass<UnityEngine::LayerMask>())
	{
		auto mask = *static_cast<UnityEngine::LayerMask*>(val);

		auto read_func = [&]() { return mask.m_Mask ? UnityEngine::LayerMask::LayerToName(mask.m_Mask)->AsU16StringView() : u""; };
		auto write_func = [&](const auto& new_str) { mask.m_Mask = UnityEngine::LayerMask::NameToLayer(System::String::New(new_str)); };
		return MiniFieldText(read_func, write_func);
	}

	return std::nullopt;
}

bool ShouldRenderWindow(const char* name)
{
	// For non-docked windows, always render
	ImGuiWindow* window = ImGui::FindWindowByName(name);
	if (!window || !window->DockIsActive)
		return true;

	// For docked windows, only render if they're the selected tab
	ImGuiDockNode* node = window->DockNode;
	if (node && node->TabBar && node->TabBar->TabsActiveCount > 0)
	{
		return node->TabBar->SelectedTabId == window->TabId;
	}

	return true;
}
