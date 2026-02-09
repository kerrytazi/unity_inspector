#pragma once

#include "System/Object.hpp"
#include "il2cpp/gc_ref.hpp"

#include <cassert>
#include <vector>

struct ClipboardEntryBase
{
	gc_ref<System::Object> obj;
	bool cut = false;
};

template <typename TClass>
struct ClipboardEntry
{
	TClass* GetObject() const { return (TClass*)_base->obj.get_obj(); }
	bool IsCut() const { return _base->cut; }
	bool IsCopy() const { return !_base->cut; }

	operator bool() const { return _base; }

	const ClipboardEntryBase* _base;
};

struct Clipboard
{
	template <typename TClass>
	ClipboardEntry<TClass> TryPaste() const
	{
		if (!have_value)
			return { nullptr };

		assert(!list.empty());

		const auto& last = list.back();

		if (!last.obj.is_alive())
			return { nullptr };

		if (!last.obj->GetClass()->CanUpCastTo(il2cpp::Find<TClass>()))
			return { nullptr };

		return { &last };
	}

	void CutDone()
	{
		assert(have_value);
		assert(!list.empty());
		assert(list.back().cut);

		list.pop_back();
		have_value = false;
	}

	void Cut(System::Object* obj)
	{
		list.emplace_back(make_ref(obj), true);
		have_value = true;
	}

	void Copy(System::Object* obj)
	{
		list.emplace_back(make_ref(obj), false);
		have_value = true;
	}

	void Clear()
	{
		list.clear();
		have_value = false;
	}

	std::vector<ClipboardEntryBase> list;
	bool have_value = false;
};
