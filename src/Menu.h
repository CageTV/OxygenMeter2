#pragma once

// The settings window in SKSE Menu Framework (optional; without it OxygenMeter2.ini and the skin folders still work).
namespace Menu
{
	void Register();

	// True while the settings page is open: the meter then shows a made-up fill so it can be placed and the skin judged.
	[[nodiscard]] bool PreviewActive();
}
