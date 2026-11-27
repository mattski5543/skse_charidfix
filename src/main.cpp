// Plugin entry point: sets up the log, reads the settings, installs the hook,
// and tells CharacterId which character is in play from SKSE's messages
// (game loaded, saved, new game) and the main menu opening.

#include "CharacterId.h"
#include "Config.h"
#include "Util.h"

namespace
{
	// SKSE passes the save name as a (not necessarily null-terminated) char
	// buffer of dataLen bytes for PreLoadGame and SaveGame.
	std::string_view SaveNameFrom(const SKSE::MessagingInterface::Message* a_msg)
	{
		if (!a_msg->data || a_msg->dataLen == 0) {
			return {};
		}
		return { static_cast<const char*>(a_msg->data), a_msg->dataLen };
	}

	// The main menu opening ends whatever game was being played.
	class MainMenuSink : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		static MainMenuSink* GetSingleton()
		{
			static MainMenuSink sink;
			return &sink;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
		{
			charidfix::Guarded("Main menu", [&]() {
				if (a_event && a_event->opening && std::string_view(a_event->menuName.c_str()) == RE::MainMenu::MENU_NAME) {
					charidfix::character::Forget("main menu");
				}
			});
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	void HandleSKSEMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		using M = SKSE::MessagingInterface;
		switch (a_msg->type) {
		case M::kPreLoadGame:
			{
				const auto save = SaveNameFrom(a_msg);
				logger::debug("SKSE message: PreLoadGame (save '{}')", save);
				charidfix::character::OnPreLoad(save);
			}
			break;
		case M::kPostLoadGame:
			// For PostLoadGame SKSE stores the success flag in the pointer value itself.
			charidfix::character::OnLoaded(a_msg->data != nullptr);
			break;
		case M::kSaveGame:
			{
				const auto save = SaveNameFrom(a_msg);
				logger::debug("SKSE message: SaveGame (save '{}')", save);
				charidfix::character::OnSaved(save);
			}
			break;
		case M::kNewGame:
			charidfix::character::Forget("new game");
			break;
		case M::kDataLoaded:
			// The hook relies on the character being forgotten at the main
			// menu, so it's only installed with that in place.
			if (auto* ui = RE::UI::GetSingleton()) {
				ui->AddEventSink<RE::MenuOpenCloseEvent>(MainMenuSink::GetSingleton());
				charidfix::character::InstallKeepIdHook();
			} else {
				logger::error("No UI to watch the main menu with; the fix is off");
			}
			break;
		default:
			break;
		}
	}

	void OnSKSEMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		charidfix::Guarded("SKSE message", [&]() { HandleSKSEMessage(a_msg); });
	}

	void InitializeLog(std::string_view a_pluginName)
	{
		// No log folder, a Documents path the ANSI code page can't hold
		// (path::string() throws), or a file that can't be opened (the sink
		// throws): run without a log rather than fail to load.
		std::shared_ptr<spdlog::sinks::sink> sink;
		if (auto path = logger::log_directory()) {
			*path /= std::format("{}.log", a_pluginName);

			// Keep the previous session's log (CharacterIDFix.1.log): what
			// went wrong is often only noticed after a restart. If it can't
			// be moved, this session's lines go after it instead.
			std::error_code ec;
			auto            previous = *path;
			previous.replace_extension(".1.log");
			if (std::filesystem::exists(*path, ec)) {
				std::filesystem::rename(*path, previous, ec);
			}
			try {
				sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), !ec);
			} catch (const std::exception&) {
			}
		}
		if (!sink) {
			sink = std::make_shared<spdlog::sinks::null_sink_mt>();
		}
		auto log = std::make_shared<spdlog::logger>("global"s, std::move(sink));

		// Everything until the settings are read (bDebugLog, see
		// SKSEPluginLoad), and every line flushed so a crash never eats the
		// last messages.
		log->set_level(spdlog::level::trace);
		log->flush_on(spdlog::level::trace);

		spdlog::set_default_logger(std::move(log));
		spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%t] [%s:%#] %v"s);
	}

	// Built for SE and AE only; VR is turned away in SKSEPluginLoad.
	std::string_view RuntimeName()
	{
		return REL::Module::IsAE() ? "AE"sv : "SE"sv;
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	const auto plugin = SKSE::PluginDeclaration::GetSingleton();
	const auto name = plugin->GetName();
	InitializeLog(name);
	// The version plus the beta number of a test build (CMakeLists).
	logger::info("{} v{} loading", name, CHARIDFIX_DISPLAY_VERSION);

	// Skyrim VR (1.4.x) isn't supported: it's built without it, and would
	// fail later on an Address Library lookup with a misleading error.
	if (a_skse->RuntimeVersion() < REL::Version(1, 5, 0)) {
		logger::critical("Skyrim VR ({}) isn't supported; {} is off", a_skse->RuntimeVersion().string("."sv), name);
		return false;
	}

	// log = false: by default SKSE::Init sets up its own logger, which reopens
	// (truncates) our log file and replaces our level and pattern.
	SKSE::Init(a_skse, { .log = false });

	const auto skseVersion = a_skse->SKSEVersion();
	logger::info("Game runtime: {} ({})", a_skse->RuntimeVersion().string("."sv), RuntimeName());
	logger::info("SKSE version: {}.{}.{}", (skseVersion >> 24) & 0xFF, (skseVersion >> 16) & 0xFF, (skseVersion >> 4) & 0xFFF);

	charidfix::Guarded("Config", []() { charidfix::config::Load(); });
	// The normal log has what a bug report needs; bDebugLog adds the detail.
	spdlog::default_logger()->set_level(charidfix::config::Get().debugLog ? spdlog::level::trace : spdlog::level::info);

	const auto messaging = SKSE::GetMessagingInterface();
	if (!messaging || !messaging->RegisterListener(OnSKSEMessage)) {
		logger::critical("Failed to register the SKSE messaging listener; {} is off", name);
		return false;
	}

	logger::info("{} loaded", name);
	return true;
}
