// Keeping a character's saves together through the race menu (see CharacterId.h).

#include "CharacterId.h"

#include "Util.h"
#include "core/CharacterId.h"
#include "core/SaveName.h"

namespace charidfix::character
{
	namespace
	{
		// SKSE messages, the main menu's event and the race menu's name event
		// can arrive on different threads, so these are under g_lock.
		std::mutex                   g_lock;
		std::optional<std::uint32_t> g_known;    // the character in play, from a save's name
		std::optional<std::uint32_t> g_loading;  // the ID of the save loading

		std::optional<std::uint32_t> Known()
		{
			std::scoped_lock lock(g_lock);
			return g_known;
		}

		std::string Describe(std::optional<std::uint32_t> a_id)
		{
			return a_id ? FormatCharacterId(*a_id) : "none"s;
		}

		// The game's IDs next to the one from save names, for the debug log.
		// Straight after a load the game's current ID is 0, or still the
		// previous character's, until the game sets it a little later. The
		// display ID is the save manager's other one, which may be the one
		// the Load menu shows; logged so a report shows it too.
		void LogIds(std::string_view a_when)
		{
			if (!spdlog::should_log(spdlog::level::debug)) {
				return;
			}
			auto* manager = RE::BGSSaveLoadManager::GetSingleton();
			logger::debug("Character: {}: character {} (from save names), game's ID {}, display ID {}", a_when, Describe(Known()),
				manager ? FormatCharacterId(manager->currentCharacterID) : "-"s, manager ? FormatCharacterId(manager->displayCharacterID) : "-"s);
		}

		struct GameIds
		{
			std::uint32_t current;
			std::uint32_t display;
		};

		GameIds Read(const RE::BGSSaveLoadManager& a_manager)
		{
			return { a_manager.currentCharacterID, a_manager.displayCharacterID };
		}

		// The save manager listens for the race menu's name being confirmed
		// (as the menu closes, during play or in a new game's character
		// creation) and gives the player a new character ID there. The
		// game's handler runs first, unchanged; then, by IdToKeep, the
		// character's ID (from its save names) is put back, as the face-only
		// menu (which asks no name) leaves it. That one number is the only
		// thing written: it names and groups save files, and nothing in a
		// save's contents depends on it.
		using NameSink = RE::BSTEventSink<RE::RaceSexMenuEvent::NameChangedEvent>;
		using NameChanged = RE::BSEventNotifyControl (*)(NameSink*, const RE::RaceSexMenuEvent::NameChangedEvent*,
			RE::BSTEventSource<RE::RaceSexMenuEvent::NameChangedEvent>*);
		NameChanged g_nameChanged{ nullptr };

		void KeepId(RE::BGSSaveLoadManager& a_manager, GameIds a_before)
		{
			const auto after = Read(a_manager);
			const auto known = Known();
			logger::debug("Character: race menu name confirmed: game's ID {} -> {}, display ID {} -> {}, character {}", FormatCharacterId(a_before.current),
				FormatCharacterId(after.current), FormatCharacterId(a_before.display), FormatCharacterId(after.display), Describe(known));
			const auto keep = IdToKeep(known, a_before.current, after.current);
			if (!keep) {
				return;
			}
			a_manager.currentCharacterID = *keep;
			logger::info("Character: kept character {} after the race menu (the game had made it a new character, {})", FormatCharacterId(*keep),
				FormatCharacterId(after.current));
		}

		RE::BSEventNotifyControl OnNameChanged(NameSink* a_sink, const RE::RaceSexMenuEvent::NameChangedEvent* a_event,
			RE::BSTEventSource<RE::RaceSexMenuEvent::NameChangedEvent>* a_source)
		{
			auto*         manager = RE::BGSSaveLoadManager::GetSingleton();
			const GameIds before = manager ? Read(*manager) : GameIds{ 0, 0 };
			const auto    result = g_nameChanged(a_sink, a_event, a_source);
			if (manager) {
				Guarded("Character ID", [&]() { KeepId(*manager, before); });
			}
			return result;
		}
	}

	void InstallKeepIdHook()
	{
		// BGSSaveLoadManager's second vtable is its
		// BSTEventSink<NameChangedEvent>'s; entry 1 is ProcessEvent. Another
		// plugin wrapping the same entry is fine: each calls the one it
		// replaced.
		REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_BGSSaveLoadManager[1] };
		g_nameChanged = reinterpret_cast<NameChanged>(vtable.write_vfunc(0x1, &OnNameChanged));
		logger::info("Character: race menu name hook installed");
	}

	void OnPreLoad(std::string_view a_saveName)
	{
		std::scoped_lock lock(g_lock);
		g_loading = CharacterIdFromSaveName(a_saveName);
	}

	void OnLoaded(bool a_success)
	{
		{
			// A failed load may leave the game in a state where the
			// character before it isn't the one in play any more, so none is
			// known until the next load or save.
			std::scoped_lock lock(g_lock);
			g_known = a_success ? g_loading : std::nullopt;
			g_loading.reset();
		}
		LogIds(a_success ? "loaded" : "load failed");
	}

	void OnSaved(std::string_view a_saveName)
	{
		// A save the game didn't name (the console's "save MySave") keeps the
		// character known before it.
		if (const auto id = CharacterIdFromSaveName(a_saveName)) {
			std::scoped_lock lock(g_lock);
			g_known = id;
		}
		LogIds("saved");
	}

	void Forget(std::string_view a_why)
	{
		// Not the save loading: if the main menu's event comes after a load
		// has started (a mod that loads a save at startup), that load still
		// sets the character.
		{
			std::scoped_lock lock(g_lock);
			g_known.reset();
		}
		logger::debug("Character: {}: no character known", a_why);
	}
}
