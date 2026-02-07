#include "pch.hpp"

#include "common/ModuleManager.hpp"
#include "common/MyWindows.hpp"

extern "C" const char* GetConfigPath()
{
	// Disable config
	return nullptr;
}

#ifdef ICMF_ENABLE_IMGUI
extern "C" void OnImGuiInit()
{
	auto& io = ImGui::GetIO();

	if (!io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeui.ttf", 22.0f))
		io.Fonts->AddFontDefault();

	ImGui::StyleColorsDark();
}

extern "C" const char* GetImGuiIniFilename()
{
	// Disable imgui configs
	return nullptr;
}

extern "C" const char* GetImGuiLogFilename()
{
	// Disable imgui logs
	return nullptr;
}

extern "C" int GetImGuiSwitchClientMenuKey()
{
	// Disable menu
	return 0;
}

#endif // ICMF_ENABLE_IMGUI
