#include "pch.hpp"

#include "Unicode.hpp"

// idk. ask ai. Too lazy to add ICU.
uint32_t unicode::ToLower(uint32_t val)
{
	// ASCII/Latin range (most common case)
	if (val >= 'A' && val <= 'Z')
	{
		return val + ('a' - 'A');
	}

	if (val < 128)
		return val; // short path

	// Extended Latin (Latin-1 Supplement)
	if (val >= 0xC0 && val <= 0xD6)
	{
		return val + 32;
	}

	if (val >= 0xD8 && val <= 0xDE)
	{
		return val + 32;
	}

	// Greek alphabet (Modern Greek)
	if (val >= 0x391 && val <= 0x3A1)
	{ // Α to Ρ
		return val + 32;
	}
	if (val >= 0x3A3 && val <= 0x3AB)
	{ // Σ to Ϋ (skip 0x3A2 which doesn't exist)
		return val + 32;
	}

	// Cyrillic alphabets (Russian, Ukrainian, Bulgarian, Serbian, etc.)
	if (val >= 0x410 && val <= 0x42F)
	{ // А to Я
		return val + 32;
	}
	// Ukrainian/Belarusian specific letters
	if (val == 0x400) return 0x450; // Ѐ to ѐ
	if (val == 0x401) return 0x451; // Ё to ё

	if (val < 0x500)
		return val; // short path

	// Armenian
	if (val >= 0x531 && val <= 0x556)
	{
		return val + 48;
	}

	// Georgian (Mkhedruli script - modern Georgian)
	// Georgian uses separate uppercase and lowercase blocks
	if (val >= 0x10A0 && val <= 0x10C5)
	{
		return val + 48;
	}

	// Hebrew (some letters have final forms)
	if (val >= 0x5D0 && val <= 0x5EA)
	{
		// Hebrew typically doesn't have case, but some letters have final forms
		// Handle final forms
		switch (val)
		{
			case 0x5DA: return 0x5DA; // Final Kaf
			case 0x5DD: return 0x5DD; // Final Mem
			case 0x5DF: return 0x5DF; // Final Nun
			case 0x5E3: return 0x5E3; // Final Pe
			case 0x5E5: return 0x5E5; // Final Tsadi
			default: return val;
		}
	}

	// Arabic (typically caseless, but handle some presentation forms)
	// Arabic is mostly caseless, but we handle some common letters
	if (val >= 0x0627 && val <= 0x064A)
	{
		return val; // Arabic letters don't have case distinction
	}

	// Devanagari (Hindi, Marathi, Sanskrit, etc.)
	// Devanagari is abugida, no case distinction
	if (val >= 0x0900 && val <= 0x097F)
	{
		return val;
	}

	// Chinese/Japanese/Korean (CJK)
	// These scripts don't have case distinction
	if ((val >= 0x4E00 && val <= 0x9FFF) ||  // CJK Unified Ideographs
		(val >= 0x3040 && val <= 0x309F) ||  // Hiragana
		(val >= 0x30A0 && val <= 0x30FF))
	{  // Katakana
		return val;
	}

	// Turkish specific handling (dotted and dotless I)
	if (val == 0x130) return 0x69; // İ to i (dotted I)
	if (val == 0x131) return val;  // ı stays ı (dotless i)

	// Additional Latin Extended
	if (val >= 0x100 && val <= 0x24F)
	{
		// Handle common Latin Extended characters
		static const std::array<std::pair<uint32_t, uint32_t>, 10> latinExtended = { {
			{0x100, 0x101}, // Ā to ā
			{0x102, 0x103}, // Ă to ă
			{0x104, 0x105}, // Ą to ą
			{0x106, 0x107}, // Ć to ć
			{0x108, 0x109}, // Ĉ to ĉ
			{0x10A, 0x10B}, // Ċ to ċ
			{0x10C, 0x10D}, // Č to č
			{0x10E, 0x10F}, // Ď to ď
			{0x110, 0x111}, // Đ to đ
			{0x112, 0x113}, // Ē to ē
		} };

		for (const auto& pair : latinExtended)
		{
			if (val == pair.first) return pair.second;
		}

		// Pattern: many Latin extended uppercase are even, lowercase are next odd
		if (val % 2 == 0)
		{
			uint32_t lower = val + 1;
			// Verify it's in a reasonable range
			if (lower <= 0x24F)
			{
				return lower;
			}
		}
	}

	// For all other Unicode characters, check if they have a lowercase mapping
	// This is a simplified approach - for production, use ICU or similar library

	// Return unchanged if no case mapping exists
	return val;
}
