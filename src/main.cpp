#include "Settings.h"
#include "SKSE/API.h"
#include "oxyMeter.h"
#include "Events.h"
#ifdef OXY_NG
#include "Menu.h"
#endif

const SKSE::MessagingInterface* g_messaging = nullptr;
const SKSE::LoadInterface* g_LoadInterface = nullptr;
const SKSE::QueryInterface* g_QueryInterface = nullptr;

// I've made this file very messy, I should really go through and clean it up.

static void SKSEMessageHandler(SKSE::MessagingInterface::Message* message)
{
	switch (message->type) {
	case SKSE::MessagingInterface::kDataLoaded:
		MenuOpenCloseEventHandler::Register();
		OXY_INFO("Registering oxygen meter menu.");
		oxygenMenu::Register();
#ifdef OXY_NG
		Menu::Register();
#endif
		break;
	}
}

#	ifdef OXY_NG
// the ng build generates SKSEPlugin_Version / SKSEPlugin_Query from ng.cmake
#	elif defined(SKYRIM_SUPPORT_AE)
SKSE_PLUGIN_VERSION = []() {
	SKSE::PluginVersionData v;
	v.PluginVersion(REL::Version{ Version::MAJOR, Version::MINOR, Version::PATCH });
	v.PluginName("Oxygen Meter 2");
	v.AuthorName("powerofthree and OsmosisWrench");
	v.UsesAddressLibrary();
	v.UsesNoStructs();
	v.CompatibleVersions({ SKSE::RUNTIME_SSE_LATEST });

	if constexpr (SKSE::RUNTIME_SSE_LATEST < Runtime::MIN_ADDRESS_LIBRARY_V5) {
		v.MinimumRequiredXSEVersion(REL::Version{ 2, 2, 5 });
	} else {
		v.MinimumRequiredXSEVersion(REL::Version{ 2, 3, 0 });
	}

	return v;
}();
#	else
SKSE_PLUGIN_QUERY(const SKSE::QueryInterface* a_skse, SKSE::PluginInfo* a_info)
{
	a_info->infoVersion = SKSE::PluginInfo::kVersion;
	a_info->name = "Oxygen Meter 2";
	a_info->version = Version::MAJOR;

	if (a_skse->IsEditor()) {
		OXY_CRITICAL("Loaded in editor, marking as incompatible");
		return false;
	}

	const auto ver = a_skse->RuntimeVersion();
	if (ver < SKSE::RUNTIME_SSE_1_5_39) {
		OXY_CRITICAL("Unsupported runtime version {}", ver.string());
		return false;
	}

	return true;
}
#	endif

#ifdef OXY_NG
static void InitializeLog()
{
	auto path = SKSE::log::log_directory();
	if (!path) {
		SKSE::stl::report_and_fail("Failed to find standard logging directory"sv);
	}
	*path /= "oxygenMeter2.log"sv;
	auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
	auto log = std::make_shared<spdlog::logger>("global log"s, std::move(sink));
	log->set_level(spdlog::level::info);
	log->flush_on(spdlog::level::info);
	spdlog::set_default_logger(std::move(log));
	spdlog::set_pattern("[%H:%M:%S.%e] [%t] [%l] %v"s);
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	InitializeLog();
	OXY_INFO("Oxygen Meter 2 v1.1.1 (alandtse CommonLibSSE-NG)"sv);
	SKSE::Init(a_skse);
#else
SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse, { .log = true,
						   .logName = Version::PROJECT.data() });
#endif
	
	auto runtimeVersion = a_skse->RuntimeVersion();
	OXY_INFO("Game version : {}", runtimeVersion);

#if defined(SKYRIM_SUPPORT_AE) && !defined(OXY_NG)
	if constexpr (SKSE::RUNTIME_SSE_LATEST < Runtime::MIN_ADDRESS_LIBRARY_V5)
		{
		if (runtimeVersion >= Runtime::MIN_ADDRESS_LIBRARY_V5) {
			REX::FAIL(
				"You are using a newer version of Skyrim than this version of {0} supports.\n"
				"Install the correct version of {0} for your game version.\n"
				"Runtime: {1}\n"
				"Supported: 1.6.1170 (Steam) / 1.6.1179 (GOG)",
				Version::PROJECT, runtimeVersion);
		}
	}
#endif

	Settings::GetSingleton()->Load();

	const auto messaging = SKSE::GetMessagingInterface();
	if (!messaging) {
		OXY_CRITICAL("Failed to load messaging interface! This error is fatal, plugin will not load.");
		return false;
	}
	messaging->RegisterListener(SKSEMessageHandler);

	return true;
}
