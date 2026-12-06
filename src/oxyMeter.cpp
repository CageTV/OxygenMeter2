#pragma once
#include <chrono>
#include "oxyMeter.h"
#include "Settings.h"
#include "Skins.h"
#ifdef OXY_NG
#include "Menu.h"
#endif

oxygenMenu::oxygenMenu()
{
	auto scaleformManager = RE::BSScaleformManager::GetSingleton();

	inputContext = Context::kNone;
	depthPriority = 0;

	menuFlags.set(RE::UI_MENU_FLAGS::kAlwaysOpen);
	menuFlags.set(RE::UI_MENU_FLAGS::kRequiresUpdate);
	menuFlags.set(RE::UI_MENU_FLAGS::kAllowSaving);

	if (uiMovie) {
		uiMovie->SetMouseCursorCount(0);  // disable input
	}

	active_skin = Skins::Resolve(Settings::GetSingleton()->skin);
	skin_version = Settings::GetSingleton()->version;
	loaded_swf = active_skin.swf;
	reload_requested = false;
	applied_version = 0;  // push layout and colours into the new movie

	scaleformManager->LoadMovieEx(this, loaded_swf, [](RE::GFxMovieDef* a_def) -> void {
		a_def->SetState(RE::GFxState::StateType::kLog,
			RE::make_gptr<Logger>().get());
	});
}

RE::GPtr<oxygenMenu> oxygenMenu::GetOxygenMenu()
{
	auto ui = RE::UI::GetSingleton();
	return ui ? ui->GetMenu<oxygenMenu>(oxygenMenu::MENU_NAME) : nullptr;
}

struct detail
{
	static float get_total_breath_time()
	{
		const auto gamesetting = RE::GameSettingCollection::GetSingleton();
		const auto mult = gamesetting ? gamesetting->GetSetting("fActorSwimBreathMult") : nullptr;
		const auto base = gamesetting ? gamesetting->GetSetting("fActorSwimBreathBase") : nullptr;
		if (!mult || !base) {
			return 0.0f;
		}
		return (50.0f * mult->GetFloat()) + base->GetFloat();
	}

	static float get_remaining_breath(RE::AIProcess* a_process)
	{
		auto high = a_process ? a_process->high : nullptr;
		return high ? high->breathTimer : 20.0f;
	}

	static std::optional<double> get_player_breath_pct()
	{
		const auto player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return std::nullopt;
		}

		// the parent cell is null while a save loads or the player changes cell; IsPointSubmergedMoreThan dereferences it (the crash reported on the Nexus bug tab)
		const auto cell = player->GetParentCell();
		if (!cell) {
			return std::nullopt;
		}

#ifdef OXY_NG
		// MagicTarget / ActorValueOwner are secondary bases of Actor: calling through the plain pointer uses a fixed offset that is wrong on some runtimes
		// (1.7.104 crashed in IsInvulnerable), the As...() accessors pick the offset of the running game
		const bool invulnerable = player->AsMagicTarget()->IsInvulnerable();
		const float waterBreathing = player->AsActorValueOwner()->GetActorValue(RE::ActorValue::kWaterBreathing);
#else
		const bool invulnerable = player->IsInvulnerable();
		const float waterBreathing = player->GetActorValue(RE::ActorValue::kWaterBreathing);
#endif
		if (!player->IsPointSubmergedMoreThan(player->GetPosition(), cell, 0.875f) || invulnerable || waterBreathing > 0.0001f) {
			return std::nullopt;
		}

		float totalBreathTime = detail::get_total_breath_time();
		if (totalBreathTime <= 0.0f) {
			return std::nullopt;
		}
		float remainingBreath = detail::get_remaining_breath(
#ifdef OXY_NG
			player->GetActorRuntimeData().currentProcess
#else
			player->currentProcess
#endif
		);

		return (remainingBreath / totalBreathTime) * 100.0;
	}
};

void oxygenMenu::Register()
{
	auto ui = RE::UI::GetSingleton();
	if (ui) {
		ui->Register(MENU_NAME, Creator);
		OXY_INFO("Menu Registered.");
	}
}

void oxygenMenu::Show()
{
	auto msgQ = RE::UIMessageQueue::GetSingleton();
	if (msgQ) {
		msgQ->AddMessage(oxygenMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kShow, nullptr);
	}
}

void oxygenMenu::Hide()
{
	auto msgQ = RE::UIMessageQueue::GetSingleton();
	if (msgQ) {
		msgQ->AddMessage(oxygenMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kHide, nullptr);
	}
}

namespace
{
	struct Effective
	{
		std::uint32_t barColour, flashColour;
		float x, y, rotation, scaleX, scaleY;
	};

	// The values in the settings, or the skin's own when the player asked for them and the skin defines them.
	Effective GetEffective(const Skins::Skin& a_skin)
	{
		const auto settings = Settings::GetSingleton();
		Effective e{ settings->widget_colour, settings->widget_flashcolour, settings->widget_xpos, settings->widget_ypos,
			settings->widget_rotation, settings->widget_xscale, settings->widget_yscale };
		if (settings->useSkinLayout) {
			if (a_skin.hasColours) {
				e.barColour = a_skin.barColour;
				e.flashColour = a_skin.flashColour;
			}
			if (a_skin.hasLayout) {
				e.x = a_skin.x;
				e.y = a_skin.y;
				e.rotation = a_skin.rotation;
				e.scaleX = a_skin.scaleX;
				e.scaleY = a_skin.scaleY;
			}
		}
		return e;
	}

	constexpr double kPreviewPercent = 65.0;
}

// pass the breath meter percents to the scaleform menu using invokes, and tell the menu when to show or hide itself (as in within the scaleform, not the IMenu kHide flag)
void oxygenMenu::Update()
{
	const auto settings = Settings::GetSingleton();
	settings->FlushIfDue();

	const auto ui = RE::UI::GetSingleton();
	RE::GPtr<RE::IMenu> oxygenMeter = ui ? ui->GetMenu(oxygenMenu::MENU_NAME) : nullptr;
	if (!oxygenMeter || !oxygenMeter->uiMovie)
		return;

	// A skin with a different swf: close the menu and open it again, the constructor loads the new one.
	if (skin_version != settings->version) {
		skin_version = settings->version;
		active_skin = Skins::Resolve(settings->skin);
		if (active_skin.swf != loaded_swf && !reload_requested) {
			reload_requested = true;
			OXY_INFO("Skin changed to {} ({}), reloading the menu"sv, active_skin.name, active_skin.swf);
			Hide();
			Show();
			return;
		}
	}

#ifdef OXY_NG
	preview_active = Menu::PreviewActive();
#endif

	const bool fadeWhenDrowning{ settings->fadeWhenDrowning };
	const float flashWhenBelow{ settings->flashWhenBelow };
	auto fillPct = preview_active ? std::optional<double>(kPreviewPercent) : detail::get_player_breath_pct();

	RE::GFxValue MenuEnabled;
	oxygenMeter->uiMovie->GetVariable(&MenuEnabled, "main.MenuEnabled");
	if (!MenuEnabled.GetBool() || applied_version != settings->version) {
		ApplyLayout(oxygenMeter);
		ApplyColour(oxygenMeter);
		oxygenMeter->uiMovie->SetVariable("main.MenuEnabled", true);
		applied_version = settings->version;
	}

	if (fillPct) {
		SetMenuVisibilityMode(MenuVisibilityMode::kVisible);

		const RE::GFxValue currentBreathAmount = *fillPct;

		if (!holding_breath) {
			holding_breath = true;
		}

		if (drowning && fadeWhenDrowning) {
			oxygenMeter->uiMovie->Invoke("main.doFadeOut", nullptr, &currentBreathAmount, 1);
			return;
		}
		
		if (*fillPct <= flashWhenBelow) {
			oxygenMeter->uiMovie->Invoke("main.doFlash", nullptr, nullptr, 0);
		}

		oxygenMeter->uiMovie->Invoke("main.doShow", nullptr, nullptr, 0);
		oxygenMeter->uiMovie->Invoke("main.setMeterPercent", nullptr, &currentBreathAmount, 1);

		if (*fillPct == 0.0) {
			drowning = true;
		}

	} else {
		static std::chrono::time_point<std::chrono::steady_clock> start;
		static bool fading{ false };

		if (holding_breath || drowning) {
			holding_breath = false;
			drowning = false;
			const RE::GFxValue refill = 100;
			oxygenMeter->uiMovie->Invoke("main.updateMeterPercent", nullptr, &refill, 1);
			oxygenMeter->uiMovie->Invoke("main.doFadeOut", nullptr, nullptr, 0);
			start = std::chrono::steady_clock::now();
			fading = true;
		}

		if (fading && ((std::chrono::steady_clock::now() - start) > 1s || !(want_visible || preview_active)))
		{
			SetMenuVisibilityMode(MenuVisibilityMode::kHidden);
			fading = false;
		}
	}

}

// apply location, rotations and scale settings to menu.
void oxygenMenu::ApplyLayout(RE::GPtr<RE::IMenu> oxygenMeter)
{
	if (!oxygenMeter || !oxygenMeter->uiMovie)
		return;

	auto def = oxygenMeter->uiMovie->GetMovieDef();
	if (!def)
		return;

	const auto e = GetEffective(active_skin);
	const RE::GFxValue widget_xpos = (e.x / 100.0) * def->GetWidth();
	const RE::GFxValue widget_ypos = (e.y / 100.0) * def->GetHeight();
	const RE::GFxValue widget_rotation = e.rotation;
	const RE::GFxValue widget_xscale = e.scaleX;
	const RE::GFxValue widget_yscale = e.scaleY;
	RE::GFxValue posArray[5]{ widget_xpos, widget_ypos, widget_rotation, widget_xscale, widget_yscale };
	oxygenMeter->uiMovie->Invoke("main.setLocation", nullptr, posArray, 5);
}

void oxygenMenu::ApplyColour(RE::GPtr<RE::IMenu> oxygenMeter)
{
	if (!oxygenMeter || !oxygenMeter->uiMovie)
		return;

	const auto e = GetEffective(active_skin);
	const RE::GFxValue bar_colour = e.barColour;
	const RE::GFxValue flash_colour = e.flashColour;
	RE::GFxValue colourArray[2]{ bar_colour, flash_colour };
	oxygenMeter->uiMovie->Invoke("main.setBarAndFlashColor", nullptr, colourArray, 2);
}

// The meter's frame in movie coordinates, for the drag handle in the settings window.
std::optional<oxygenMenu::Bounds> oxygenMenu::GetBounds()
{
	const auto ui = RE::UI::GetSingleton();
	RE::GPtr<RE::IMenu> menu = ui ? ui->GetMenu(oxygenMenu::MENU_NAME) : nullptr;
	if (!menu || !menu->uiMovie)
		return std::nullopt;

	const auto def = menu->uiMovie->GetMovieDef();
	if (!def)
		return std::nullopt;

	RE::GFxValue root;
	RE::GFxValue result;
	if (!menu->uiMovie->GetVariable(&root, "_root") || !menu->uiMovie->Invoke("main.getBounds", &result, &root, 1) || !result.IsObject())
		return std::nullopt;

	RE::GFxValue xMin, yMin, xMax, yMax;
	if (!result.GetMember("xMin", &xMin) || !result.GetMember("yMin", &yMin) || !result.GetMember("xMax", &xMax) || !result.GetMember("yMax", &yMax))
		return std::nullopt;

	Bounds b{ static_cast<float>(xMin.GetNumber()), static_cast<float>(yMin.GetNumber()), static_cast<float>(xMax.GetNumber()),
		static_cast<float>(yMax.GetNumber()), static_cast<float>(def->GetWidth()), static_cast<float>(def->GetHeight()) };
	if (b.movieWidth <= 0.0f || b.movieHeight <= 0.0f)
		return std::nullopt;
	return b;
}

// Every time a new frame of the menu is rendered call the update function.
void oxygenMenu::AdvanceMovie(float a_interval, std::uint32_t a_currentTime)
{
	oxygenMenu::Update();
	RE::IMenu::AdvanceMovie(a_interval, a_currentTime);
}

RE::UI_MESSAGE_RESULTS oxygenMenu::ProcessMessage(RE::UIMessage& a_message)
{
	using Type = RE::UI_MESSAGE_TYPE;

	switch (*a_message.type) {
	case Type::kShow:
		OnOpen();
		return RE::IMenu::ProcessMessage(a_message);
	case Type::kHide:
		OnClose();
		return RE::IMenu::ProcessMessage(a_message);
	default:
		return RE::IMenu::ProcessMessage(a_message);
	}
}

bool oxygenMenu::IsOpen() const
{
	return _bIsOpen;
}

void oxygenMenu::OnOpen() 
{
	// The advance movie process will handle showing the meter when appropriate
	oxygenMenu::SetMenuVisibilityMode(oxygenMenu::MenuVisibilityMode::kHidden);
	_bIsOpen = true;
}

void oxygenMenu::OnClose() 
{
	want_visible = false;
	_bIsOpen = false;
}

void oxygenMenu::SetMenuVisibilityMode(MenuVisibilityMode a_mode)
{
	auto menu = GetOxygenMenu();
	if (menu) {
		auto _view = menu->uiMovie;

		if (_view) {
			switch (a_mode) {
			case MenuVisibilityMode::kHidden:
				if (menu->_menuVisibilityMode == MenuVisibilityMode::kVisible) {
					_view->SetVisible(false);
					menu->_menuVisibilityMode = a_mode;
				}
				break;

			case MenuVisibilityMode::kVisible:
				if (menu->_menuVisibilityMode == MenuVisibilityMode::kHidden && (want_visible || preview_active)) {
					_view->SetVisible(true);
					menu->_menuVisibilityMode = a_mode;
				}
				break;
			}
		}
	}
}

