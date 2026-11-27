// Parsing CharacterIDFix.ini (see Settings.h).

#include "core/Settings.h"

#include <algorithm>
#include <cctype>
#include <format>
#include <optional>
#include <string_view>
#include <utility>

namespace charidfix::config
{
	namespace
	{
		std::string Trim(std::string_view a_text)
		{
			const auto space = [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; };
			while (!a_text.empty() && space(a_text.front())) {
				a_text.remove_prefix(1);
			}
			while (!a_text.empty() && space(a_text.back())) {
				a_text.remove_suffix(1);
			}
			return std::string(a_text);
		}

		std::string Lower(std::string a_text)
		{
			std::ranges::transform(a_text, a_text.begin(), [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); });
			return a_text;
		}

		std::optional<bool> ParseBool(const std::string& a_value)
		{
			const auto v = Lower(a_value);
			if (v == "1" || v == "true" || v == "yes" || v == "on") {
				return true;
			}
			if (v == "0" || v == "false" || v == "no" || v == "off") {
				return false;
			}
			return std::nullopt;
		}
	}

	void Parse(std::istream& a_in, Settings& a_settings, std::vector<std::string>& a_warnings)
	{
		std::string section;
		std::string line;
		bool        first = true;
		while (std::getline(a_in, line)) {
			// Editors may save a UTF-8 byte order mark.
			if (std::exchange(first, false) && line.starts_with("\xEF\xBB\xBF")) {
				line.erase(0, 3);
			}
			if (const auto comment = line.find_first_of(";#"); comment != std::string::npos) {
				line.erase(comment);
			}
			line = Trim(line);
			if (line.empty()) {
				continue;
			}
			if (line.front() == '[' && line.back() == ']') {
				section = Lower(Trim(std::string_view(line).substr(1, line.size() - 2)));
				continue;
			}
			const auto eq = line.find('=');
			if (eq == std::string::npos) {
				a_warnings.push_back(std::format("Config: not a setting: '{}'", line));
				continue;
			}
			const auto key = Lower(Trim(std::string_view(line).substr(0, eq)));
			const auto value = Trim(std::string_view(line).substr(eq + 1));

			if (section == "general" && key == "bdebuglog") {
				if (const auto on = ParseBool(value)) {
					a_settings.debugLog = *on;
				} else {
					a_warnings.push_back(std::format("Config: bad value for [{}] {} = '{}', expected 0 or 1", section, key, value));
				}
			} else {
				a_warnings.push_back(std::format("Config: unknown key [{}] {}", section, key));
			}
		}
	}
}
