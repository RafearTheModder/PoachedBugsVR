#include "Patches/Patch.h"
#include "dataHandler.h"

#include "Serialization.h"

extern "C" DLLEXPORT constexpr auto SKSEPlugin_Version = []() {
	SKSE::PluginVersionData v{};
	v.PluginVersion(REL::Version{ Version::MAJOR, Version::MINOR, Version::PATCH, Version::COMMITS_SINCE_TAG });
	v.PluginName(Version::PROJECT.data());
	v.AuthorName("Rafear"sv);
	v.UsesAddressLibrary();
	v.UsesNoStructs();
	return v;
}();

extern "C" DLLEXPORT bool SKSEAPI SKSEPlugin_Query(const SKSE::QueryInterface*, SKSE::PluginInfo* a_info)
{
	a_info->name = SKSEPlugin_Version.pluginName;
	a_info->infoVersion = SKSE::PluginInfo::kVersion;
	a_info->version = SKSEPlugin_Version.pluginVersion;
	return true;
}

void InitializeLog([[maybe_unused]] spdlog::level::level_enum a_level = spdlog::level::info)
{
#ifndef NDEBUG
	auto sink = std::make_shared<spdlog::sinks::msvc_sink_mt>();

	const auto level = spdlog::level::trace;
#else
	auto path = logger::log_directory();
	if (!path) {
		SKSE::stl::report_and_fail("Could not find log directory...");
	}

	*path /= Version::PROJECT;
	*path += ".log"sv;

	auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);

	const auto level = a_level;
#endif

	auto log = std::make_shared<spdlog::logger>("global log"s, std::move(sink));
	log->set_level(level);
	log->flush_on(spdlog::level::info);

	spdlog::set_default_logger(std::move(log));
	spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%t] [%s:%#] %v");
}

extern "C" DLLEXPORT bool SKSEAPI SKSEPlugin_Load(const SKSE::LoadInterface* a_skse)
{
	InitializeLog();

	if constexpr(Version::COMMITS_SINCE_TAG > 0)
	{
		logger::info("Running Pre-Release Test Build!");
		logger::info(FMT_STRING("{} v{} Commits since version tag: {} Commit Hash: {}"),
								Version::PROJECT, Version::NAME, Version::COMMITS_SINCE_TAG, Version::COMMIT_HASH);
	}
	else
	{
		logger::info(FMT_STRING("{} v{} Commit Hash: {}"), Version::PROJECT, Version::NAME, Version::COMMIT_HASH);
	}

	if (a_skse->IsEditor()) {
		logger::critical("Loaded in editor, marking as incompatible");
		return false;
	}

	if (!REL::Module::IsVR()) {
		logger::critical("Unsupported runtime version, only VR is supported!");
		return false;
	}
	logger::info("loaded");

	SKSE::Init(a_skse);
	dataHandler::readSettings();

	Patch::InstallAllPatches();

	auto serializationInterface = SKSE::GetSerializationInterface();
	serializationInterface->SetUniqueID(Serialization::kUniqueID);
	serializationInterface->SetSaveCallback(std::addressof(Serialization::Save));
	serializationInterface->SetLoadCallback(std::addressof(Serialization::Load));

	return true;
}
