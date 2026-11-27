#pragma once

// When to put a character's ID back after the race menu (see CharacterId.h
// in src/). Free of the game so it can be unit tested.

#include <cstdint>
#include <optional>

namespace charidfix::character
{
	// After the game handled the race menu's name being confirmed, which gives
	// the player a new character ID (so later saves become another
	// character): the ID to put back, if any.
	//
	// a_known is the character in play, from the names of the saves loaded
	// and made since the last new game or main menu. a_before and a_after are
	// the game's ID before and after its handler ran. a_before is the known
	// character's, or 0 when the game hasn't set it yet (straight after the
	// session's first load). Any other ID isn't ours to replace, including
	// the previous character's, which the game keeps for a little while
	// after loading another. A new game's character creation has no known
	// character, so it keeps the new ID.
	[[nodiscard]] std::optional<std::uint32_t> IdToKeep(std::optional<std::uint32_t> a_known, std::uint32_t a_before, std::uint32_t a_after);
}
