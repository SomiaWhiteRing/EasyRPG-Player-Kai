#include "platform/emscripten/ui.h"
#include "platform/emscripten/interface.h"
#include "bitmap.h"
#include "output.h"
#include "player.h"
#include <algorithm>
#include <cmath>
#include <emscripten.h>
#include <sstream>

namespace {
constexpr auto pointer_warp_timeout = std::chrono::milliseconds(250);
}

WebUi::WebUi(int width, int height, const Game_Config& cfg) : BaseUi(cfg), audio(cfg.audio) {
	Bitmap::SetFormat(DynamicFormat(32, 8, 16, 8, 8, 8, 0, 8, 24, PF::Alpha));
	vChangeDisplaySurfaceResolution(width, height);
	SetFrameRateSynchronized(true);
	// Publish the engine's key names instead of duplicating its enum in JavaScript.
	for (int i = 1; i < Input::Keys::KEYS_COUNT; ++i) {
		const auto name = Input::Keys::kInputKeyNames[static_cast<Input::Keys::InputKey>(i)];
		const auto key = std::string(name);
		EM_ASM({ Module.keyNames[UTF8ToString($0)] = $1; }, key.c_str(), i);
	}
}

bool WebUi::vChangeDisplaySurfaceResolution(int width, int height) {
	main_surface = Bitmap::Create(width, height, false, 32);
	current_display_mode.width = width;
	current_display_mode.height = height;
	return bool(main_surface);
}

void WebUi::SetWindowFocus(bool value) {
	window_focused = value;
	if (!value) {
		warp_step = 0;
		mouse_read_this_step = false;
		SetPointerLockWanted(false);
		SetPointerLocked(false);
		maniac_cursor.reset();
		mouse_focus = false;
	}
}

bool WebUi::GetMouseClientSize(Point& size) const {
	// Emulate RPG_RT's client coordinate space, independent of CSS sizing.
	const int zoom = std::clamp(GetManiacWindowZoom(), 1, 4);
	size = {320 * zoom, 240 * zoom};
	return true;
}

bool WebUi::GetMouseClientPosition(Point& position) const {
	mouse_read_this_step = window_focused;
	if (!maniac_cursor) return false;
	position = *maniac_cursor;
	return true;
}

bool WebUi::SetMouseClientPosition(Point position) {
	// The browser cannot move the system pointer. Only change the position
	// visible to Maniac scripts, including a read later in this same frame.
	maniac_cursor = position;
	if (window_focused && mouse_read_this_step) {
		// Require a read+warp loop across distinct update steps, not multiple
		// operations in one event or just a game with a mouse-driven menu.
		const auto now = std::chrono::steady_clock::now();
		if (warp_step && (warp_anchor.x != position.x || warp_anchor.y != position.y
				|| now - last_warp >= pointer_warp_timeout)) {
			warp_step = 0;
			SetPointerLockWanted(false);
		}
		if (warp_step && warp_step != mouse_step) SetPointerLockWanted(true);
		warp_step = mouse_step;
		warp_anchor = position;
		last_warp = now;
	}
	return true;
}

void WebUi::Mouse(int x, int y, bool focus, bool absolute) {
	if (!focus || absolute) {
		maniac_cursor.reset();
	} else if (maniac_cursor && mouse_focus) {
		Point size;
		GetMouseClientSize(size);
		const auto relative = [](int virtual_coord, int previous, int current, int limit, long surface_size) {
			const int64_t delta = (int64_t(current) - previous) * limit / std::max(1L, surface_size);
			return static_cast<int>(std::clamp(int64_t(virtual_coord) + delta, int64_t(0), int64_t(limit - 1)));
		};
		maniac_cursor->x = relative(maniac_cursor->x, mouse_pos.x, x, size.x, GetWidth());
		maniac_cursor->y = relative(maniac_cursor->y, mouse_pos.y, y, size.y, GetHeight());
	}
	mouse_pos = {x, y};
	mouse_focus = focus;
}

void WebUi::SetPointerLockWanted(bool wanted) {
	if (pointer_lock_wanted == wanted) return;
	pointer_lock_wanted = wanted;
	EM_ASM({ postMessage({type: 'pointer-lock-intent', wanted: !!$0}); }, wanted);
}

void WebUi::SetPointerLocked(bool locked) {
	if (pointer_locked == locked) return;
	pointer_locked = locked;
	mouse_fraction_x = mouse_fraction_y = 0;
	if (!locked) {
		maniac_cursor.reset();
		mouse_focus = false;
	}
}

void WebUi::MouseRelative(double dx, double dy) {
	if (!pointer_locked || !window_focused || !std::isfinite(dx) || !std::isfinite(dy)) return;
	if (!maniac_cursor) maniac_cursor = warp_anchor;
	Point size;
	GetMouseClientSize(size);
	const auto move = [](int position, double delta, int limit, double& fraction) {
		// A warp anchor can be at a client edge after Maniac coordinate
		// conversion. Locked movement must still work in both directions.
		const double value = std::clamp(position + delta * limit + fraction, -double(limit), 2.0 * limit);
		const int pixel = static_cast<int>(std::round(value));
		fraction = value - pixel;
		return pixel;
	};
	maniac_cursor->x = move(maniac_cursor->x, dx, size.x, mouse_fraction_x);
	maniac_cursor->y = move(maniac_cursor->y, dy, size.y, mouse_fraction_y);
	mouse_focus = true;
}

bool WebUi::ProcessEvents() {
	++mouse_step;
	mouse_read_this_step = false;
	if (warp_step && std::chrono::steady_clock::now() - last_warp >= pointer_warp_timeout) {
		warp_step = 0;
		SetPointerLockWanted(false);
	}
	RefreshFocusPolicy();
	return true;
}

bool WebUi::ConfirmManiacFileOutput() {
	return Emscripten_Interface::ConfirmManiacFileOutput();
}

bool WebUi::IsJoystickAvailable() const {
	return EM_ASM_INT({ return Module.getJoystickAvailable() === true ? 1 : 0; }) != 0;
}

void WebUi::RefreshFocusPolicy() {
	EM_ASM({ Module.paused = !!$0; }, IsFocusPaused());
}

bool WebUi::IsFocusPaused() const {
	// Shutdown must keep ticking after focus loss so the engine can exit and flush saves.
	return !Player::exit_flag && !window_focused && ShouldPauseWhenFocusLost();
}

void WebUi::UpdateDisplay() {
	EM_ASM({ Module.present($0, $1, $2, $3); }, main_surface->pixels(),
		main_surface->width(), main_surface->height(), main_surface->pitch());
}

void WebUi::vGetConfig(Game_ConfigVideo& cfg) const {
	cfg.fps.SetOptionVisible(true);
	cfg.game_resolution.SetOptionVisible(true);
	cfg.pause_when_focus_lost.SetOptionVisible(true);
}

void WebUi::ToggleFullscreen() { EM_ASM({ postMessage({type: 'fullscreen'}); }); }

bool WebUi::SetManiacWindowZoom(int zoom) {
	if (maniac_cursor) {
		const int old_scale = std::clamp(GetManiacWindowZoom(), 1, 4);
		const int new_scale = std::clamp(zoom, 1, 4);
		maniac_cursor->x = maniac_cursor->x * new_scale / old_scale;
		maniac_cursor->y = maniac_cursor->y * new_scale / old_scale;
	}
	maniac_window_zoom = zoom;
	EM_ASM({ postMessage({type: 'window-zoom', zoom: $0, width: $1, height: $2}); },
		zoom, GetWidth(), GetHeight());
	return true;
}

bool WebUi::SetManiacWindowInterpolation(bool enabled) {
	maniac_window_interpolation = enabled;
	maniac_window_interpolation_requested = true;
	EM_ASM({ postMessage({type: 'window-interpolation', enabled: !!$0}); }, enabled);
	return true;
}

bool WebUi::SetManiacWindowFit(bool enabled) {
	maniac_window_fit = enabled;
	maniac_window_fit_requested = true;
	EM_ASM({ postMessage({type: 'window-fit', enabled: !!$0, width: $1, height: $2}); },
		enabled, GetWidth(), GetHeight());
	return true;
}

bool WebUi::SetManiacScreenMode(bool fullscreen) {
	ApplyManiacScreenMode(fullscreen);
	EM_ASM({ postMessage({type: 'screen-mode', fullscreen: !!$0, layout: !!$1, stretch: !!$2,
		width: $3, height: $4, zoom: $5}); }, fullscreen, maniac_active_fullscreen_layout,
		maniac_active_fullscreen_stretch, GetWidth(), GetHeight(), std::clamp(maniac_window_zoom, 1, 4));
	return true;
}

bool WebUi::ShowCursor(bool visible) {
	const bool previous = cursor_visible;
	cursor_visible = visible;
	EM_ASM({ postMessage({type: 'cursor', visible: !!$0}); }, visible);
	return previous;
}

bool WebUi::OpenURL(std::string_view url) {
	const auto value = std::string(url);
	EM_ASM({ postMessage({type: 'url', url: UTF8ToString($0)}); }, value.c_str());
	return true;
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void web_key(int key, int pressed) {
	if (DisplayUi && key > 0 && key < Input::Keys::KEYS_COUNT)
		DisplayUi->GetKeyStates().set(key, pressed != 0);
}

EMSCRIPTEN_KEEPALIVE void web_mouse(int x, int y, int focus, int absolute) {
	if (DisplayUi) static_cast<WebUi&>(*DisplayUi).Mouse(x, y, focus != 0, absolute != 0);
}

EMSCRIPTEN_KEEPALIVE void web_mouse_relative(double dx, double dy) {
	if (DisplayUi) static_cast<WebUi&>(*DisplayUi).MouseRelative(dx, dy);
}

EMSCRIPTEN_KEEPALIVE void web_pointer_locked(int locked) {
	if (DisplayUi) static_cast<WebUi&>(*DisplayUi).SetPointerLocked(locked != 0);
}

EMSCRIPTEN_KEEPALIVE void web_gamepad(float x, float y, float rx, float ry, float lt, float rt) {
	if (DisplayUi) static_cast<WebUi&>(*DisplayUi).Gamepad(x, y, rx, ry, lt, rt);
}

EMSCRIPTEN_KEEPALIVE void web_touch(int id, int x, int y, int pressed) {
	if (!DisplayUi) return;
	auto& fingers = DisplayUi->GetTouchInput();
	const auto finger = std::find_if(fingers.begin(), fingers.end(), [&](const auto& value) {
		return value.id == id || (pressed && value.id == -1);
	});
	if (finger == fingers.end()) return;
	if (pressed) finger->Down(id, x, y);
	else finger->Up();
}

EMSCRIPTEN_KEEPALIVE void web_focus(int focused, int fullscreen) {
	if (!DisplayUi) return;
	static_cast<WebUi&>(*DisplayUi).Fullscreen(fullscreen != 0);
	static int previous_focus = -1;
	if (previous_focus == focused) return;
	previous_focus = focused;
	static_cast<WebUi&>(*DisplayUi).SetWindowFocus(focused != 0);
	if (!focused) {
		DisplayUi->GetKeyStates().reset();
		for (auto& finger : DisplayUi->GetTouchInput()) finger.Up();
		static_cast<WebUi&>(*DisplayUi).Gamepad(0, 0, 0, 0, 0, 0);
	}
	DisplayUi->RefreshFocusPolicy();
	if (DisplayUi->ShouldPauseWhenFocusLost()) {
		if (focused) Player::Resume();
		else Player::Pause();
	}
}

EMSCRIPTEN_KEEPALIVE void web_capture() {
	if (!DisplayUi) return;
	std::ostringstream stream;
	Output::TakeScreenshot(stream);
	const auto png = stream.str();
	EM_ASM({
		const bytes = HEAPU8.slice($0, $0 + $1);
		postMessage({type: 'screenshot', bytes, width: $2, height: $3}, [bytes.buffer]);
	}, png.data(), png.size(), DisplayUi->GetWidth(), DisplayUi->GetHeight());
}

EMSCRIPTEN_KEEPALIVE void web_stop() {
	Player::exit_flag = true;
	if (DisplayUi) DisplayUi->RefreshFocusPolicy();
	else EM_ASM({ Module.paused = false; });
}
}
