#pragma once

// The settings in Data\SKSE\Plugins\CharacterIDFix.ini and their parser.
// Free of the game so it can be unit tested; Config.cpp reads the file and
// logs what this reports.

#include <istream>
#include <string>
#include <vector>

namespace charidfix::config
{
	struct Settings
	{
		// [General]
		bool debugLog{ false };  // a detailed log, for reporting a problem
	};

	// Applies the INI's keys on top of a_settings. Sections and keys are
	// case-insensitive; ';' and '#' start a comment anywhere on a line.
	// Unknown keys, bad values and lines that aren't settings are skipped,
	// with a line each for the log in a_warnings.
	void Parse(std::istream& a_in, Settings& a_settings, std::vector<std::string>& a_warnings);
}
