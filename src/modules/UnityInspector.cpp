#ifdef ICMF_ENABLE_IMGUI
#include "pch.hpp"

#include "common/ModuleManager.hpp"
#include "common/Module.hpp"

#include "UnityInspector.hpp"

class UnityInspectorModule : public Module
{
public:

	virtual void Load() override
	{
		inspector_.Load();
	}

	virtual void Update() override
	{
		inspector_.Update();
	}

	virtual bool IsForceImGui() override
	{
		return inspector_.IsForceImGui();
	}

	virtual void OnPostImGuiMenu() override
	{
		inspector_.OnPostImGuiMenu();
	}

private:

	UnityInspector inspector_;
};

static RegisterModuleStatic<UnityInspectorModule> registered;

#endif // ICMF_ENABLE_IMGUI
