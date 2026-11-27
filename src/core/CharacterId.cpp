// When to put a character's ID back after the race menu (see CharacterId.h).

#include "core/CharacterId.h"

namespace charidfix::character
{
	std::optional<std::uint32_t> IdToKeep(std::optional<std::uint32_t> a_known, std::uint32_t a_before, std::uint32_t a_after)
	{
		if (!a_known || *a_known == 0 || a_after == a_before || a_after == *a_known) {
			return std::nullopt;
		}
		if (a_before != *a_known && a_before != 0) {
			return std::nullopt;
		}
		return a_known;
	}
}
