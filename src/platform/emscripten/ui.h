#ifndef EP_WEB_UI_H
#define EP_WEB_UI_H

#include "baseui.h"
#include "platform/emscripten/audio.h"
#include <chrono>
#include <cstdint>
#include <optional>

// The browser owns the window; mixing runs independently in the audio Worker.
class WebUi final : public BaseUi {
public:
	WebUi(int width, int height, const Game_Config& cfg);
	bool ProcessEvents() override;
	void RefreshFocusPolicy() override;
	bool IsFocusPaused() const override;
	void SetWindowFocus(bool value);
	bool HasInputFocus() const override { return window_focused; }
	bool IsJoystickAvailable() const override;
	bool ConfirmManiacFileOutput() override;
	void UpdateDisplay() override;
	bool vChangeDisplaySurfaceResolution(int width, int height) override;
	void vGetConfig(Game_ConfigVideo& cfg) const override;
	void ToggleFullscreen() override;
	bool SetManiacWindowZoom(int zoom) override;
	bool SetManiacWindowInterpolation(bool enabled) override;
	bool SetManiacWindowFit(bool enabled) override;
	bool SetManiacScreenMode(bool fullscreen) override;
	bool ShowCursor(bool visible) override;
	bool OpenURL(std::string_view url) override;
	AudioInterface& GetAudio() override { return audio; }
	bool GetMouseClientSize(Point& size) const override;
	bool GetMouseClientPosition(Point& position) const override;
	bool SetMouseClientPosition(Point position) override;
	void Mouse(int x, int y, bool focus, bool absolute);
	void MouseRelative(double dx, double dy);
	void SetPointerLocked(bool locked);
	void Fullscreen(bool value) { SetIsFullscreen(value); }
	void Gamepad(float x, float y, float rx, float ry, float lt, float rt) {
		analog_input.primary = {x, y}; analog_input.secondary = {rx, ry};
		analog_input.trigger_left = lt; analog_input.trigger_right = rt;
	}
private:
	void SetPointerLockWanted(bool wanted);
	WebAudio audio;
	bool window_focused = true;
	// Separate from mouse_pos: browser UI and normal absolute hit-testing
	// still use the physical input, not the repositioned Maniac cursor.
	std::optional<Point> maniac_cursor;
	// Only runtime polling plus repeated warps to the same anchor indicates
	// mouse-look. Absolute readers and one-off pointer placement are not opt-ins.
	mutable bool mouse_read_this_step = false;
	bool pointer_lock_wanted = false;
	bool pointer_locked = false;
	uint64_t mouse_step = 1;
	uint64_t warp_step = 0;
	Point warp_anchor = {};
	std::chrono::steady_clock::time_point last_warp;
	double mouse_fraction_x = 0;
	double mouse_fraction_y = 0;
};
#endif
