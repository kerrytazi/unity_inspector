#include "pch.hpp"

#include "utils/MyImGuiTextFilter.hpp"
#include "utils/Unicode.hpp"

#include "common/StringUtils.hpp"

void MyImGuiTextFilter::DrawContextMenuItem()
{
	if (ImGui::BeginMenu("Search"))
	{
		ImGui::MenuItem("Case sensitive", nullptr, &case_sensitive_);
		ImGui::MenuItem("Update on Enter", nullptr, &update_on_enter_);

		ImGui::EndMenu();
	}
}

bool MyImGuiTextFilter::DrawSearchInput()
{
	bool changed = false;
	//ImGui::SetNextItemWidth(-FLT_MIN);

	ImGuiInputTextFlags input_flags = 0;

	if (update_on_enter_)
		input_flags |= ImGuiInputTextFlags_EnterReturnsTrue;

	if (ImGui::InputTextWithHint("##Filter", "incl,-excl", im_buf_, sizeof(im_buf_), input_flags))
	{
		changed = true;
		RecreateFilter();
	}

	ImGui::SameLine();

	if (ImGui::Button("Clear") && im_buf_[0] != '\0')
	{
		im_buf_[0] = '\0';
		changed = true;
		RecreateFilter();
	}

	return changed;
}

MyImGuiTextFilter::MyImGuiTextFilter()
{
	im_buf_[0] = '\0';
}

bool MyImGuiTextFilter::IsActive() const
{
	return active_;
}

bool MyImGuiTextFilter::HaveIncludes() const
{
	return !includes_.empty();
}

bool MyImGuiTextFilter::IsIncluded(std::string_view val) const
{
	return IsInList(includes_, val, case_sensitive_);
}

bool MyImGuiTextFilter::IsExcluded(std::string_view val) const
{
	return IsInList(excludes_, val, case_sensitive_);
}

void MyImGuiTextFilter::RecreateFilter()
{
	char* ptr = im_buf_;
	char* last = ptr;
	bool excl = false;

	includes_.clear();
	excludes_.clear();

	auto add_last = [&]() {
		if (ptr == last)
			return;

		std::string val_string;
		val_string.reserve(ptr - last);

		if (case_sensitive_)
		{
			val_string = std::string(last, ptr);
		}
		else
		{
			// Store them in lowercase in advance
			auto lower_unicode =
				std::ranges::subrange(su::UTF8Iterator(last), su::UTF8Iterator(ptr)) |
				std::views::transform(&unicode::ToLower);

			auto lower_utf8 =
				std::ranges::subrange(su::UnicodeIterator(lower_unicode.begin()), su::UnicodeIterator(lower_unicode.end())) |
				std::views::join;

			std::ranges::copy(lower_utf8, std::back_inserter(val_string));
		}

		if (excl)
			excludes_.push_back(std::move(val_string));
		else
			includes_.push_back(std::move(val_string));
	};

	for (; *ptr != '\0'; ++ptr)
	{
		if (ptr == last && *ptr == '-' && !excl)
		{
			excl = true;
			last = ptr + 1;
			continue;
		}

		if (*ptr == ',')
		{
			add_last();
			last = ptr + 1;
			excl = false;
			continue;
		}
	}

	add_last();

	active_ = !includes_.empty() || !excludes_.empty();
}

bool MyImGuiTextFilter::IsInList(const std::vector<std::string>& list, std::string_view val, bool case_sensitive)
{
	if (case_sensitive)
	{
		auto pred = [&](const std::string_view& list_val) {
			auto found = std::ranges::search(val, list_val);
			return !found.empty();
		};

		return std::ranges::find_if(list, pred) != list.end();
	}
	else
	{
		auto pred = [&](const std::string_view& list_val) {
			if (list_val.size() > val.size())
				return false;

			auto found = std::ranges::search(
				su::UTF8StringView(val),
				su::UTF8StringView(list_val),
				std::ranges::equal_to{},
				&unicode::ToLower,
				std::identity{} // lists are already stored in lowercase
			);

			return !found.empty();
		};

		return std::ranges::find_if(list, pred) != list.end();
	}
}
