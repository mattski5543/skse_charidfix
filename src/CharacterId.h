#pragma once

// Keeping a character's saves together through the race menu. Each character's
// saves share a character ID (the hex part of a save's name), which the game's
// Load menu groups them by. Confirming the name as the race menu closes gives
// the player a new one, so after changing their look during play
// (showracemenu, or a mod that opens the menu) their next saves become
// another character. Here the ID the character had is put back
// (core/CharacterId.h says when).

#include <string_view>

namespace charidfix::character
{
	// Wraps the save manager's handler for the race menu's name being
	// confirmed, where the game makes the new ID. Call once, at DataLoaded.
	void InstallKeepIdHook();

	// The character in play, from the names of the saves loaded and made:
	// the save loading (PreLoadGame), whether it loaded (PostLoadGame), and
	// each save.
	void OnPreLoad(std::string_view a_saveName);
	void OnLoaded(bool a_success);
	void OnSaved(std::string_view a_saveName);

	// A new game or the main menu: no character known.
	void Forget(std::string_view a_why);
}
