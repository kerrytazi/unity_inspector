#pragma once

#include <string_view>
#include <string>
#include <vector>

class MyImGuiTextFilter
{
public:

	void DrawContextMenuItem();

	bool DrawSearchInput();

	MyImGuiTextFilter();

	bool IsActive() const;
	bool HaveIncludes() const;
	bool IsIncluded(std::string_view val) const;
	bool IsExcluded(std::string_view val) const;

private:

	void RecreateFilter();

	static bool IsInList(const std::vector<std::string>& list, std::string_view val, bool case_sensitive);

	std::vector<std::string> includes_;
	std::vector<std::string> excludes_;
	bool active_ = false;
	bool case_sensitive_ = false;
	bool update_on_enter_ = false;

	char im_buf_[512];
};
