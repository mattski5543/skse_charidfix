#pragma once

// Settings from Data\SKSE\Plugins\CharacterIDFix.ini. Missing keys keep their
// defaults. The settings and the parser are in core/Settings.h.

#include "core/Settings.h"

namespace charidfix::config
{
	const Settings& Get();
	void            Load();
}
