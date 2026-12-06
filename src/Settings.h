#pragma once
#include <algorithm>
#include <chrono>
#include <string>

// Oxygen Meter 2 settings. OxygenMeter2.ini keeps its original sections and keys, so settings from the original mod carry over; the [Skin] section is new.
class Settings
{
public:
	[[nodiscard]] static Settings* GetSingleton()
	{
		static Settings singleton;
		return std::addressof(singleton);
	}

	static void get_hex_value(CSimpleIniA& a_ini, std::uint32_t& a_value, const char* a_section, const char* a_key, const char* a_comment)
	{
		a_value = static_cast<std::uint32_t>(
			a_ini.GetLongValue(a_section, a_key, static_cast<long>(a_value)));
		a_ini.SetLongValue(a_section, a_key, static_cast<long>(a_value), a_comment, true);
	}

	static constexpr auto path = L"Data/SKSE/Plugins/OxygenMeter2.ini";

	void Load()
	{
		CSimpleIniA ini;
		ini.SetUnicode();

		ini.LoadFile(path);

		ini::get_value(ini, fadeWhenDrowning, "Settings", "Fade out when drowning", ";Oxygen meter fades out when you run out of oxygen and your health starts decreasing");
		ini::get_value(ini, flashWhenBelow, "Settings", "Flash meter when air level below", ";Oxygen meter starts to flash when under this percentage of total air, default is 50");
		get_hex_value(ini, widget_colour, "Colour", "Widget Bar Colour",";The colour of the widget bar, default is 0x51CCCC");
		get_hex_value(ini, widget_flashcolour, "Colour", "Widget Flash Colour",";The colour of the flash effect around the widget, default is 0x51CCCC");
		ini::get_value(ini, widget_xpos, "Position", "Widget X Position", ";The X Position for the widget as a percentage, default is 50.0");
		ini::get_value(ini, widget_ypos, "Position", "Widget Y Position", ";The Y Position for the widget as a percentage, default is 96.3");
		ini::get_value(ini, widget_rotation, "Position", "Widget Rotation", ";The rotation for the widget, default is 0.000000");
		ini::get_value(ini, widget_xscale, "Position", "Widget X scale", ";The X scale of the widget, default is 75.000000");
		ini::get_value(ini, widget_yscale, "Position", "Widget Y scale", ";The Y scale of the widget, default is 75.000000");

		std::string skinValue = skin;
		ini::get_value(ini, skinValue, "Skin", "Skin", ";Name of the skin folder under Data/Interface/OxygenMeter2/Skins, or Default for the meter of the original mod");
		skin = skinValue;
		ini::get_value(ini, useSkinLayout, "Skin", "Use the skin's colours and layout", ";When on, the colours and position the skin's skin.ini defines replace the values above");

		Clamp();
		ini.SaveFile(path);
	}

	void Save() const
	{
		CSimpleIniA ini;
		ini.SetUnicode();
		ini.LoadFile(path);
		ini.SetBoolValue("Settings", "Fade out when drowning", fadeWhenDrowning);
		ini.SetDoubleValue("Settings", "Flash meter when air level below", flashWhenBelow);
		ini.SetLongValue("Colour", "Widget Bar Colour", static_cast<long>(widget_colour), nullptr, true);
		ini.SetLongValue("Colour", "Widget Flash Colour", static_cast<long>(widget_flashcolour), nullptr, true);
		ini.SetDoubleValue("Position", "Widget X Position", widget_xpos);
		ini.SetDoubleValue("Position", "Widget Y Position", widget_ypos);
		ini.SetDoubleValue("Position", "Widget Rotation", widget_rotation);
		ini.SetDoubleValue("Position", "Widget X scale", widget_xscale);
		ini.SetDoubleValue("Position", "Widget Y scale", widget_yscale);
		ini.SetValue("Skin", "Skin", skin.c_str());
		ini.SetBoolValue("Skin", "Use the skin's colours and layout", useSkinLayout);
		ini.SaveFile(path);
	}

	void Clamp()
	{
		widget_xpos = std::clamp(widget_xpos, 0.0f, 100.0f);
		widget_ypos = std::clamp(widget_ypos, 0.0f, 100.0f);
		widget_rotation = std::clamp(widget_rotation, -360.0f, 360.0f);
		widget_xscale = std::clamp(widget_xscale, 5.0f, 500.0f);
		widget_yscale = std::clamp(widget_yscale, 5.0f, 500.0f);
		flashWhenBelow = std::clamp(flashWhenBelow, 0.0f, 100.0f);
	}

	// Something changed in the menu: the HUD re-applies layout, colours and skin, and the ini is written shortly after (not on every mouse-move frame).
	void MarkChanged()
	{
		Clamp();
		++version;
		saveDue = std::chrono::steady_clock::now() + std::chrono::milliseconds(600);
		savePending = true;
	}

	void FlushIfDue()
	{
		if (savePending && std::chrono::steady_clock::now() >= saveDue) {
			savePending = false;
			Save();
		}
	}

	bool fadeWhenDrowning{ false };
	float flashWhenBelow{ 50.0f };
	std::uint32_t widget_colour{ 0x51CCCC };
	std::uint32_t widget_flashcolour{ 0x51CCCC };
	float widget_xpos{ 50.0f };
	float widget_ypos{ 96.3f };
	float widget_rotation{ 0.0f };
	float widget_xscale{ 75.0f };
	float widget_yscale{ 75.0f };
	std::string skin{ "Default" };
	bool useSkinLayout{ false };

	std::uint32_t version{ 1 };  // bumped on every change

private:
	bool savePending{ false };
	std::chrono::steady_clock::time_point saveDue{};
};
