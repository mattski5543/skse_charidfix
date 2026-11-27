#pragma once

// Reading a character's ID from a save's name. Free of the game so it can be
// unit tested.

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace charidfix
{
	// The character ID in a save name the game made, with or without ".ess":
	// the 8 hex digits after the type and number, as in
	// Save7_1A2B3C4D_1_5376656E_Tamriel_071559_20261013204815_66_1 (also
	// Autosave and Quicksave). None for any other name, such as one from the
	// console's "save MySave".
	[[nodiscard]] std::optional<std::uint32_t> CharacterIdFromSaveName(std::string_view a_name);

	// As the game writes it in save names: "1A2B3C4D".
	[[nodiscard]] std::string FormatCharacterId(std::uint32_t a_id);
}
