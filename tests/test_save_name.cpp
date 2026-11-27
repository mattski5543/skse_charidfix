// Reading a character's ID from a save's name: core/SaveName.h.

#include "core/SaveName.h"

#include <catch2/catch_test_macros.hpp>

using namespace charidfix;

TEST_CASE("The character ID is read from the game's save names", "[saves]")
{
	SECTION("each kind of save")
	{
		CHECK(CharacterIdFromSaveName("Save7_1A2B3C4D_1_5376656E_Tamriel_071559_20261013204815_66_1") == 0x1A2B3C4Du);
		CHECK(CharacterIdFromSaveName("Autosave3_5E6F7A8B_0_496E67726964_WhiterunBanneredMare_000004_20261017135626_1_1") == 0x5E6F7A8Bu);
		CHECK(CharacterIdFromSaveName("Quicksave0_9C0D1E2F_1_476F726D_RiverwoodSleepingGiantInn_000001_20261014174236_1_1") == 0x9C0D1E2Fu);
	}
	SECTION("with the file extension")
	{
		CHECK(CharacterIdFromSaveName("Save7_1A2B3C4D_1_5376656E_Tamriel_071559_20261013204815_66_1.ess") == 0x1A2B3C4Du);
		CHECK(CharacterIdFromSaveName("Save7_1A2B3C4D_x.ESS") == 0x1A2B3C4Du);
	}
	SECTION("in any case")
	{
		CHECK(CharacterIdFromSaveName("save12_1a2b3c4d_x") == 0x1A2B3C4Du);
		CHECK(CharacterIdFromSaveName("AUTOSAVE1_1A2B3C4D_x") == 0x1A2B3C4Du);
	}
	SECTION("a long number, or none")
	{
		CHECK(CharacterIdFromSaveName("Save1234_1A2B3C4D_x") == 0x1A2B3C4Du);
		CHECK(CharacterIdFromSaveName("Save_1A2B3C4D_x") == 0x1A2B3C4Du);
	}
	SECTION("an ID of 0 is read as it is")
	{
		CHECK(CharacterIdFromSaveName("Save1_00000000_x") == 0u);
	}
}

TEST_CASE("Names without a character ID give none", "[saves]")
{
	CHECK_FALSE(CharacterIdFromSaveName(""));
	CHECK_FALSE(CharacterIdFromSaveName("MySave"));             // the console's "save MySave"
	CHECK_FALSE(CharacterIdFromSaveName("My_Save_Name"));       // a custom name with underscores
	CHECK_FALSE(CharacterIdFromSaveName("MySave.ess"));
	CHECK_FALSE(CharacterIdFromSaveName("Save7"));
	CHECK_FALSE(CharacterIdFromSaveName("Save7_1A2B3C4D"));     // nothing after the ID
	CHECK_FALSE(CharacterIdFromSaveName("Save7_1A2B3C4D.ess"));
	CHECK_FALSE(CharacterIdFromSaveName("Save7_1A2B3C4_x"));    // 7 hex digits
	CHECK_FALSE(CharacterIdFromSaveName("Save7_1A2B3C4DA_x"));  // 9 hex digits
	CHECK_FALSE(CharacterIdFromSaveName("Save7_1A2G3C4D_x"));   // not hex
	CHECK_FALSE(CharacterIdFromSaveName("Save7_+1A2B3C4_x"));   // a sign
	CHECK_FALSE(CharacterIdFromSaveName("Save7_-1A2B3C4_x"));
	CHECK_FALSE(CharacterIdFromSaveName("Save7_ 1A2B3C4_x"));   // a space
	CHECK_FALSE(CharacterIdFromSaveName("Save7__x"));           // an empty ID
	CHECK_FALSE(CharacterIdFromSaveName("Backup7_1A2B3C4D_x")); // not a kind of save the game makes
	CHECK_FALSE(CharacterIdFromSaveName("7_1A2B3C4D_x"));       // no kind
	CHECK_FALSE(CharacterIdFromSaveName("Save7x_1A2B3C4D_x"));  // not a number after the kind
}

TEST_CASE("Character IDs are written as in save names", "[saves]")
{
	CHECK(FormatCharacterId(0x1A2B3C4D) == "1A2B3C4D");
	CHECK(FormatCharacterId(0xABC) == "00000ABC");
	CHECK(FormatCharacterId(0) == "00000000");
}
