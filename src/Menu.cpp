#include "PCH.h"
#include "Menu.h"
#include "Settings.h"
#include "Skins.h"
#include "oxyMeter.h"

#include "SKSEMenuFramework.h"

namespace Menu
{
	namespace
	{
		using namespace ImGuiMCP;

		int previewFrames{ 0 };  // set by the page every frame it is drawn, counted down by the HUD element
		bool unlocked{ false };  // the on-screen frame can be dragged
		bool dragging{ false };

		std::vector<std::string> skinNames{ Skins::kDefaultName };
		std::chrono::steady_clock::time_point nextScan{};

		void RefreshSkins()
		{
			const auto now = std::chrono::steady_clock::now();
			if (now >= nextScan) {
				skinNames = Skins::List();
				nextScan = now + std::chrono::seconds(2);
			}
		}

		ImVec4 ToColour(std::uint32_t a_rgb)
		{
			return ImVec4(((a_rgb >> 16) & 0xFF) / 255.0f, ((a_rgb >> 8) & 0xFF) / 255.0f, (a_rgb & 0xFF) / 255.0f, 1.0f);
		}

		bool ColourControl(const char* a_label, std::uint32_t& a_rgb)
		{
			float c[3] = { ((a_rgb >> 16) & 0xFF) / 255.0f, ((a_rgb >> 8) & 0xFF) / 255.0f, (a_rgb & 0xFF) / 255.0f };
			if (ColorEdit3(a_label, c)) {
				const auto to8 = [](float v) { return static_cast<std::uint32_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
				a_rgb = (to8(c[0]) << 16) | (to8(c[1]) << 8) | to8(c[2]);
				return true;
			}
			return false;
		}

		void __stdcall RenderPage()
		{
			previewFrames = 4;
			RefreshSkins();
			auto* s = Settings::GetSingleton();
			bool changed = false;

			TextWrapped("While this page is open the meter is shown at 65%% so you can place it and judge a skin. Changes are saved to Data/SKSE/Plugins/OxygenMeter2.ini.");

			SeparatorText("Position");
			Checkbox("Move the meter with the mouse (drag its frame on the screen)", &unlocked);
			changed |= SliderFloat("Horizontal position (%)", &s->widget_xpos, 0.0f, 100.0f, "%.1f");
			changed |= SliderFloat("Vertical position (%)", &s->widget_ypos, 0.0f, 100.0f, "%.1f");
			changed |= SliderFloat("Rotation (degrees)", &s->widget_rotation, -180.0f, 180.0f, "%.0f");
			if (Button("Lay flat")) {
				s->widget_rotation = 0.0f;
				changed = true;
			}
			SameLine();
			if (Button("Stand up")) {
				s->widget_rotation = 90.0f;
				changed = true;
			}
			SameLine();
			if (Button("Flip fill direction")) {
				s->widget_rotation = s->widget_rotation >= 90.0f || s->widget_rotation <= -90.0f ? 0.0f : 180.0f;
				changed = true;
			}
			changed |= SliderFloat("Width (%)", &s->widget_xscale, 10.0f, 300.0f, "%.0f");
			changed |= SliderFloat("Height (%)", &s->widget_yscale, 10.0f, 300.0f, "%.0f");

			SeparatorText("Look");
			changed |= ColourControl("Bar colour", s->widget_colour);
			changed |= ColourControl("Flash colour", s->widget_flashcolour);
			changed |= SliderFloat("Flash when air is below (%)", &s->flashWhenBelow, 0.0f, 100.0f, "%.0f");
			changed |= Checkbox("Fade out when drowning", &s->fadeWhenDrowning);

			SeparatorText("Skin");
			const auto current = Skins::Resolve(s->skin);
			if (BeginCombo("Skin", s->skin.c_str())) {
				for (const auto& name : skinNames) {
					const bool selected = name == s->skin;
					if (Selectable(name.c_str(), selected) && !selected) {
						s->skin = name;
						changed = true;
					}
				}
				EndCombo();
			}
			if (!current.author.empty()) {
				Text("by %s", current.author.c_str());
			}
			if (current.hasColours || current.hasLayout) {
				changed |= Checkbox("Use the skin's own colours and layout", &s->useSkinLayout);
			}
			TextWrapped("Skins are folders in Data/Interface/OxygenMeter2/Skins. A folder with a skin.ini is a skin: copy one and change the colours, or add your own meter swf. The guide is SKINS.txt in the mod.");

			if (Button("Reset position and look")) {
				const Settings defaults;
				s->widget_xpos = defaults.widget_xpos;
				s->widget_ypos = defaults.widget_ypos;
				s->widget_rotation = defaults.widget_rotation;
				s->widget_xscale = defaults.widget_xscale;
				s->widget_yscale = defaults.widget_yscale;
				s->widget_colour = defaults.widget_colour;
				s->widget_flashcolour = defaults.widget_flashcolour;
				changed = true;
			}

			if (changed) {
				s->MarkChanged();
			}
		}

		// Drawn every frame by the framework: the draggable frame around the meter while the page is open and the move option is on.
		void __stdcall RenderHud()
		{
			const bool pageOpen = previewFrames > 0;
			if (previewFrames > 0) {
				--previewFrames;
			}
			if (!pageOpen || !unlocked) {
				dragging = false;
				return;
			}

			const auto bounds = oxygenMenu::GetBounds();
			if (!bounds) {
				return;
			}

			auto* io = GetIO();
			const float W = io->DisplaySize.x;
			const float H = io->DisplaySize.y;
			const float x0 = bounds->xMin / bounds->movieWidth * W;
			const float x1 = bounds->xMax / bounds->movieWidth * W;
			const float y0 = bounds->yMin / bounds->movieHeight * H;
			const float y1 = bounds->yMax / bounds->movieHeight * H;

			const ImVec2 m = io->MousePos;
			const float pad = 10.0f;
			const bool inside = m.x >= x0 - pad && m.x <= x1 + pad && m.y >= y0 - pad && m.y <= y1 + pad;

			if (!dragging && inside && IsMouseClicked(0) && !io->WantCaptureMouse) {
				dragging = true;
			}
			if (dragging) {
				if (IsMouseDown(0)) {
					auto* s = Settings::GetSingleton();
					s->widget_xpos += io->MouseDelta.x / W * 100.0f;
					s->widget_ypos += io->MouseDelta.y / H * 100.0f;
					s->MarkChanged();
				} else {
					dragging = false;
				}
			}

			auto* dl = GetForegroundDrawList();
			const bool active = dragging || inside;
			const ImU32 col = active ? IM_COL32(255, 220, 110, 242) : IM_COL32(255, 255, 255, 115);
			ImDrawListManager::AddRect(dl, ImVec2(x0 - 5, y0 - 5), ImVec2(x1 + 5, y1 + 5), col, 3.0f, 0, 1.5f);
		}
	}

	bool PreviewActive()
	{
		return previewFrames > 0;
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			OXY_INFO("SKSE Menu Framework is not installed; settings come from OxygenMeter2.ini only"sv);
			return;
		}
		SKSEMenuFramework::SetSection("Oxygen Meter 2");
		SKSEMenuFramework::AddSectionItem("Settings", RenderPage);
		SKSEMenuFramework::AddHudElement(RenderHud);
		OXY_INFO("Registered with SKSE Menu Framework {}"sv, SKSEMenuFramework::GetMenuFrameworkVersion());
	}
}
