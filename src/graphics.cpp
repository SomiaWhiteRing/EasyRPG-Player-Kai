/*
 * This file is part of EasyRPG Player.
 *
 * EasyRPG Player is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * EasyRPG Player is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with EasyRPG Player. If not, see <http://www.gnu.org/licenses/>.
 */

// Headers
#include <memory>
#include <sstream>
#include <chrono>

#include "graphics.h"
#include "cache.h"
#include "player.h"
#include "fps_overlay.h"
#include "message_overlay.h"
#include "transition.h"
#include "scene.h"
#include "drawable_mgr.h"
#include "baseui.h"
#include "game_clock.h"
#include "main_data.h"
#include "game_maniac_js.h"
#include "game_netplay.h"
#include "game_screen.h"

using namespace std::chrono_literals;

namespace Graphics {
	void UpdateTitle();

	std::shared_ptr<Scene> current_scene;

	std::unique_ptr<MessageOverlay> message_overlay;
	std::unique_ptr<FpsOverlay> fps_overlay;

	std::string window_title_key;
}

void Graphics::Init() {
	Scene::Push(std::make_shared<Scene>());
	UpdateSceneCallback();

	message_overlay = std::make_unique<MessageOverlay>();
	fps_overlay = std::make_unique<FpsOverlay>();
}

void Graphics::Quit() {
	fps_overlay.reset();
	message_overlay.reset();

	Cache::ClearAll();

	Scene::PopUntil(Scene::Null);
	Scene::Pop();
}

void Graphics::Update() {
	fps_overlay->SetDrawFps(DisplayUi->RenderFps());

	//Update Graphics:
	if (fps_overlay->Update()) {
		UpdateTitle();
	}
}

void Graphics::UpdateTitle() {
	if (DisplayUi->IsFullscreen()) {
		return;
	}

#ifdef __EMSCRIPTEN__
	return;
#else
	std::string fps;
	if (DisplayUi->ShowFpsOnTitle()) {
		fps += fps_overlay->GetFpsString();
	}

	if (window_title_key == (Player::game_title + fps)) {
		return;
	}

	std::stringstream title;
	if (!Player::game_title.empty()) {
		title << Player::game_title << " - ";
	}
	title << GAME_TITLE;

	if (DisplayUi->ShowFpsOnTitle()) {
		title << " - " << fps;
	}

	DisplayUi->SetTitle(title.str());

	window_title_key = (Player::game_title + fps);
#endif
}

void Graphics::Draw(Bitmap& dst) {
	dst.ResetManiacPresentation();
	auto& transition = Transition::instance();

	auto min_z = std::numeric_limits<Drawable::Z_t>::min();
	auto max_z = std::numeric_limits<Drawable::Z_t>::max();
	if (transition.IsActive()) {
		min_z = transition.GetZ();
	} else if (transition.IsErasedNotActive()) {
		min_z = transition.GetZ() + 1;
		dst.Clear();
	}
	const bool terminal_frame = min_z == std::numeric_limits<Drawable::Z_t>::min() &&
		Game_Netplay::HasPendingTerminalPresentation();
	LocalDraw(dst, min_z, max_z, terminal_frame);
	if (terminal_frame) Game_Netplay::CompleteTerminalPresentation();
#ifdef HAVE_ANDROID_MOVIE_PLAYER
	if (Main_Data::game_screen) Main_Data::game_screen->DrawMovie(dst);
#endif
}

void Graphics::LocalDraw(Bitmap& dst, Drawable::Z_t min_z, Drawable::Z_t max_z, bool terminal_frame) {
	auto& drawable_list = DrawableMgr::GetLocalList();

	if (!drawable_list.empty() && min_z == std::numeric_limits<Drawable::Z_t>::min()) {
		current_scene->DrawBackground(dst);
	}

	auto* screen = Main_Data::game_screen.get();
	Drawable::Z_t zoom_z = 0;
	if (Player::IsPatchManiac() && screen && current_scene) {
		const int layer = screen->GetSaveData().maniac_zoom_layer;
		if (current_scene->type == Scene::Map) {
			zoom_z = Drawable::GetPriorityForMapLayer(layer);
		} else if (current_scene->type == Scene::Battle) {
			zoom_z = Drawable::GetPriorityForBattleLayer(layer);
		}
	}
	// Pictures assigned to a layer are drawn before that layer's zoom pass.
	if (zoom_z != 0) zoom_z += (1ULL << z_offset) - 1;
	const auto draw = [&](Drawable::Z_t first, Drawable::Z_t last) {
		if (zoom_z != 0 && first <= zoom_z && zoom_z <= last) {
			drawable_list.Draw(dst, first, zoom_z);
			screen->DrawZoom(dst);
			drawable_list.Draw(dst, zoom_z + 1, last);
		} else {
			drawable_list.Draw(dst, first, last);
		}
	};
	if (Player::game_config.netplay_enabled && min_z == std::numeric_limits<Drawable::Z_t>::min()) {
		draw(min_z, std::min(max_z, static_cast<Drawable::Z_t>(Priority_Window) - 1));
		Game_ManiacJs::DrawNetplayOverlay(dst, false);
		if (max_z >= Priority_Window) {
			draw(Priority_Window, max_z);
			Game_ManiacJs::DrawNetplayOverlay(dst, true, terminal_frame);
		}
	} else {
		draw(min_z, max_z);
	}
}

std::shared_ptr<Scene> Graphics::UpdateSceneCallback() {
	auto prev_scene = current_scene;
	current_scene = Scene::instance;

	if (current_scene) {
		if (prev_scene) {
			prev_scene->Suspend(current_scene->type);
			current_scene->TransferDrawablesFrom(*prev_scene);
		}
		DrawableMgr::SetLocalList(&current_scene->GetDrawableList());
	} else {
		DrawableMgr::SetLocalList(nullptr);
	}

	return prev_scene;
}

MessageOverlay& Graphics::GetMessageOverlay() {
	return *message_overlay;
}

