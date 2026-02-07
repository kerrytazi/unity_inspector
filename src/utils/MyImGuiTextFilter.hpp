#pragma once

#include <string_view>
#include <string>
#include <vector>

class MyImGuiTextFilter
{
public:

	void DrawContextMenuItem();

	void DrawSearchInput();

	MyImGuiTextFilter()
	{
		im_buf_[0] = '\0';
	}

	bool IsActive() const
	{
		return active_;
	}

	bool IsIncluded(std::string_view val) const;

	bool IsExcluded(std::string_view val) const
	{
		return IsInList(excludes_, val, case_sensitive_);
	}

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
