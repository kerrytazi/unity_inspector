#include "pch.hpp"

#include "BaseInspector.hpp"


BaseInspector::BaseInspector(UnityInspector* _unity_inspector, const std::shared_ptr<ThreePaneDock>& _three_pane, std::string _name, int _id)
	: unity_inspector{ _unity_inspector }
	, three_pane{ _three_pane }
	, name{ std::move(_name) }
	, id{ _id }
{
}

BaseInspector::~BaseInspector()
{
}
