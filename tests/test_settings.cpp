// The settings and their parser: core/Settings.h.

#include "core/Settings.h"

#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <sstream>

using namespace charidfix::config;

namespace
{
	struct Parsed
	{
		Settings                 settings;
		std::vector<std::string> warnings;
	};

	Parsed ParseText(const std::string& a_text)
	{
		Parsed             out;
		std::istringstream in(a_text);
		Parse(in, out.settings, out.warnings);
		return out;
	}
}

TEST_CASE("bDebugLog", "[config]")
{
	CHECK_FALSE(Settings{}.debugLog);
	CHECK(ParseText("[General]\nbDebugLog = 1\n").settings.debugLog);
	CHECK_FALSE(ParseText("[General]\nbDebugLog = 0\n").settings.debugLog);
	CHECK(ParseText("[general]\nBDEBUGLOG=true").settings.debugLog);
	CHECK(ParseText("[General]\nbDebugLog = 1 ; on for now\n").settings.debugLog);
}

TEST_CASE("An INI saved with a byte order mark", "[config]")
{
	const auto parsed = ParseText("\xEF\xBB\xBF[General]\nbDebugLog = 1\n");
	CHECK(parsed.settings.debugLog);
	CHECK(parsed.warnings.empty());
}

TEST_CASE("Unknown keys and bad values are skipped with a warning", "[config]")
{
	SECTION("a bad value keeps the default")
	{
		const auto parsed = ParseText("[General]\nbDebugLog = maybe\n");
		CHECK_FALSE(parsed.settings.debugLog);
		REQUIRE(parsed.warnings.size() == 1);
		CHECK(parsed.warnings[0].find("bdebuglog") != std::string::npos);
	}
	SECTION("an unknown key")
	{
		const auto parsed = ParseText("[General]\nbDebugLogs = 1\n");
		CHECK_FALSE(parsed.settings.debugLog);
		CHECK(parsed.warnings.size() == 1);
	}
	SECTION("the right key in another section")
	{
		const auto parsed = ParseText("[Other]\nbDebugLog = 1\n");
		CHECK_FALSE(parsed.settings.debugLog);
		CHECK(parsed.warnings.size() == 1);
	}
	SECTION("a line that isn't a setting")
	{
		const auto parsed = ParseText("[General]\nbDebugLog 1\n");
		CHECK_FALSE(parsed.settings.debugLog);
		CHECK(parsed.warnings.size() == 1);
	}
	SECTION("comments and blank lines aren't keys")
	{
		CHECK(ParseText("; a comment\n\n# another\n[General]\n").warnings.empty());
	}
}

TEST_CASE("The shipped INI parses without warnings", "[config]")
{
	std::ifstream in(CHARIDFIX_SOURCE_DIR "/dist-files/CharacterIDFix.ini");
	REQUIRE(in);
	Settings                 settings;
	std::vector<std::string> warnings;
	Parse(in, settings, warnings);
	CHECK(warnings.empty());
}
