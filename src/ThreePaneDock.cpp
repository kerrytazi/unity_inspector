#include "pch.hpp"

#include "ThreePaneDock.hpp"

#include "common/StringUtils.hpp"

ThreePaneDock::ThreePaneDock(int id)
{
	split_id = ImGui::GetID(("ThreePaneDock_" + su::u8(id)).c_str());

	auto split_pos = ImVec2(80, 80);
	auto split_size = ImGui::GetMainViewport()->Size;

	split_size.x -= split_pos.x * 2;
	split_size.y -= split_pos.y * 2;

	split_pos.x += (id - 1) * 20;
	split_pos.y += (id - 1) * 20;

	if (auto node = ImGui::DockBuilderGetNode(split_id))
	{
		split_pos = node->Pos;
		split_size = node->Size;
		ImGui::DockBuilderRemoveNode(split_id);
	}

	ImGui::DockBuilderAddNode(split_id);
	ImGui::DockBuilderSetNodePos(split_id, split_pos);
	ImGui::DockBuilderSetNodeSize(split_id, split_size);
	ImGuiID tmp_right = 0;
	ImGui::DockBuilderSplitNode(split_id, ImGuiDir_Left, 0.25f, &left, &tmp_right);
	ImGui::DockBuilderSplitNode(tmp_right, ImGuiDir_Left, 0.33f, &middle, &right);
	ImGui::DockBuilderFinish(split_id);
}

ThreePaneDock::~ThreePaneDock()
{
}

bool ThreePaneDock::IsInsideSplit(ImGuiDockNode* node) const
{
	while (node)
	{
		if (node->ID == split_id)
			return true;

		node = node->ParentNode;
	}

	return false;
}
