// Loads CharacterIDFix.ini at startup. The parsing itself is in core/Settings.cpp.

#include "Config.h"

namespace charidfix::config
{
	namespace
	{
		Settings g_settings;
	}

	const Settings& Get()
	{
		return g_settings;
	}

	void Load()
	{
		const auto    path = std::filesystem::current_path() / "Data" / "SKSE" / "Plugins" / "CharacterIDFix.ini";
		std::ifstream in(path);
		if (!in) {
			logger::info("Config: CharacterIDFix.ini not found, using the defaults");
			return;
		}

		std::vector<std::string> warnings;
		Parse(in, g_settings, warnings);
		for (const auto& line : warnings) {
			logger::warn("{}", line);
		}
		logger::info("Config: debugLog={}", g_settings.debugLog);
	}
}
