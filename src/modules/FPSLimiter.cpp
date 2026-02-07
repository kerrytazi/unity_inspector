#ifndef NDEBUG
#include "pch.hpp"

#include "common/ModuleManager.hpp"
#include "common/Module.hpp"

#include "UnityEngine/Application.hpp"

struct FPSLimiterConfig
{
	bool enable = true;
	System::Int32 limited_fps = 20;
};

class FPSLimiterModule : public Module
{
public:

	virtual void Unload()
	{
		CheckLimit(true);
	}

	virtual void Update() override
	{
		CheckLimit(UnityEngine::Application::get_isFocused());
	}

#ifdef ICMF_ENABLE_IMGUI
	virtual void OnImGuiMenu() override
	{
		if (ImGui::CollapsingHeader("FPS Limiter"))
		{
			ImGui::Checkbox("Enable", &config_.enable);
			ImGui::InputInt("Unfocused FPS", &config_.limited_fps);
		}
	}
#endif // ICMF_ENABLE_IMGUI

private:

	void CheckLimit(bool is_focused)
	{
		if (!config_.enable)
			return;

		if (limited_ != is_focused)
			return;

		if (limited_)
		{
			limited_ = false;
			UnityEngine::Application::set_targetFrameRate(normal_fps_);
		}
		else
		{
			limited_ = true;
			normal_fps_ = UnityEngine::Application::get_targetFrameRate();
			UnityEngine::Application::set_targetFrameRate(config_.limited_fps);
		}
	}

	FPSLimiterConfig config_;
	System::Int32 normal_fps_ = 60;
	bool limited_ = false;
};

static RegisterModuleStatic<FPSLimiterModule> registered;

#endif // !NDEBUG
