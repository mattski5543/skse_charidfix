// Reading a character's ID from a save's name (see SaveName.h).

#include "core/SaveName.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <format>

namespace charidfix
{
	namespace
	{
		bool IEquals(std::string_view a, std::string_view b)
		{
			return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
				return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
			});
		}

		bool AllDigits(std::string_view a_text)
		{
			return std::ranges::all_of(a_text, [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
		}

		bool AllHexDigits(std::string_view a_text)
		{
			return std::ranges::all_of(a_text, [](char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; });
		}
	}

	std::optional<std::uint32_t> CharacterIdFromSaveName(std::string_view a_name)
	{
		if (a_name.size() >= 4 && IEquals(a_name.substr(a_name.size() - 4), ".ess")) {
			a_name.remove_suffix(4);
		}

		// <type><number>_<ID>_<the rest>
		const auto first = a_name.find('_');
		if (first == std::string_view::npos) {
			return std::nullopt;
		}
		const auto second = a_name.find('_', first + 1);
		if (second == std::string_view::npos) {
			return std::nullopt;
		}

		const auto typeAndNumber = a_name.substr(0, first);
		const auto type = typeAndNumber.substr(0, typeAndNumber.find_first_of("0123456789"));
		if (!IEquals(type, "Save") && !IEquals(type, "Autosave") && !IEquals(type, "Quicksave")) {
			return std::nullopt;
		}
		if (!AllDigits(typeAndNumber.substr(type.size()))) {
			return std::nullopt;
		}

		const auto idText = a_name.substr(first + 1, second - first - 1);
		if (idText.size() != 8 || !AllHexDigits(idText)) {
			return std::nullopt;
		}
		std::uint32_t id{ 0 };
		const auto [end, error] = std::from_chars(idText.data(), idText.data() + idText.size(), id, 16);
		if (error != std::errc{} || end != idText.data() + idText.size()) {
			return std::nullopt;
		}
		return id;
	}

	std::string FormatCharacterId(std::uint32_t a_id)
	{
		return std::format("{:08X}", a_id);
	}
}
