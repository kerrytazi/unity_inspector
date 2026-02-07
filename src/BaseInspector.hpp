#pragma once

#include <memory>
#include <string>

struct UnityInspector;
struct ThreePaneDock;

struct BaseInspector
{
	UnityInspector* unity_inspector = nullptr;
	std::shared_ptr<ThreePaneDock> three_pane;
	std::string name;
	int id = 0;

	ThreePaneDock* last_three_pane = nullptr;

	BaseInspector(UnityInspector* _unity_inspector, const std::shared_ptr<ThreePaneDock>& _three_pane, std::string _name, int _id);
	~BaseInspector();
};
