#pragma once
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

// Skins live in Data/Interface/OxygenMeter2/Skins/<Name>/skin.ini and may bring their own meter swf next to it.
// A skin without a swf of its own re-uses the meter of the original mod (Interface/oxygenMeter2.swf) with its colours and layout.
namespace Skins
{
	inline constexpr auto kRoot = "Data/Interface/OxygenMeter2/Skins";
	inline constexpr auto kDefaultName = "Default";
	inline constexpr auto kBuiltInSwf = "oxygenMeter2";  // relative to Data/Interface, no extension

	struct Skin
	{
		std::string name{ kDefaultName };
		std::string author;
		std::string swf{ kBuiltInSwf };
		bool hasColours{ false };
		std::uint32_t barColour{ 0x51CCCC };
		std::uint32_t flashColour{ 0x51CCCC };
		bool hasLayout{ false };
		float x{ 50.0f }, y{ 96.3f }, rotation{ 0.0f }, scaleX{ 75.0f }, scaleY{ 75.0f };
	};

	[[nodiscard]] inline bool NameIsSafe(const std::string& a_name)
	{
		return !a_name.empty() && a_name.find_first_of("/\\:*?\"<>|") == std::string::npos && a_name.find("..") == std::string::npos;
	}

	// Folder names that hold a skin.ini, sorted; "Default" is always first.
	[[nodiscard]] inline std::vector<std::string> List()
	{
		std::vector<std::string> names{ kDefaultName };
		std::error_code ec;
		std::vector<std::string> found;
		for (const auto& entry : std::filesystem::directory_iterator(kRoot, ec)) {
			if (entry.is_directory(ec) && std::filesystem::exists(entry.path() / "skin.ini", ec)) {
				found.push_back(entry.path().filename().string());
			}
		}
		std::sort(found.begin(), found.end());
		names.insert(names.end(), found.begin(), found.end());
		return names;
	}

	// Never fails: an unknown or broken skin gives the default one.
	[[nodiscard]] inline Skin Resolve(const std::string& a_name)
	{
		Skin skin;
		if (a_name.empty() || a_name == kDefaultName || !NameIsSafe(a_name)) {
			return skin;
		}
		const std::filesystem::path dir = std::filesystem::path(kRoot) / a_name;
		std::error_code ec;
		if (!std::filesystem::exists(dir / "skin.ini", ec)) {
			return skin;
		}

		CSimpleIniA ini;
		ini.SetUnicode();
		if (ini.LoadFile((dir / "skin.ini").c_str()) < 0) {
			return skin;
		}

		skin.name = a_name;
		skin.author = ini.GetValue("Skin", "Author", "");
		if (const char* displayName = ini.GetValue("Skin", "Name", nullptr); displayName && *displayName) {
			skin.name = displayName;
		}

		const std::string swf = ini.GetValue("Skin", "Swf", "");
		if (!swf.empty() && NameIsSafe(swf) && std::filesystem::exists(dir / (swf + ".swf"), ec)) {
			skin.swf = std::string("OxygenMeter2/Skins/") + a_name + "/" + swf;
		}

		if (ini.GetValue("Skin", "BarColour", nullptr) || ini.GetValue("Skin", "FlashColour", nullptr)) {
			skin.hasColours = true;
			skin.barColour = static_cast<std::uint32_t>(ini.GetLongValue("Skin", "BarColour", static_cast<long>(skin.barColour)));
			skin.flashColour = static_cast<std::uint32_t>(ini.GetLongValue("Skin", "FlashColour", static_cast<long>(skin.barColour)));
		}

		if (ini.GetValue("Skin", "X", nullptr) || ini.GetValue("Skin", "Y", nullptr) || ini.GetValue("Skin", "ScaleX", nullptr)) {
			skin.hasLayout = true;
			skin.x = static_cast<float>(ini.GetDoubleValue("Skin", "X", skin.x));
			skin.y = static_cast<float>(ini.GetDoubleValue("Skin", "Y", skin.y));
			skin.rotation = static_cast<float>(ini.GetDoubleValue("Skin", "Rotation", skin.rotation));
			skin.scaleX = static_cast<float>(ini.GetDoubleValue("Skin", "ScaleX", skin.scaleX));
			skin.scaleY = static_cast<float>(ini.GetDoubleValue("Skin", "ScaleY", skin.scaleY));
		}
		return skin;
	}
}
