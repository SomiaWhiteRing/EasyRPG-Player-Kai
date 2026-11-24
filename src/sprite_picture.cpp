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
#include <cmath>
#include <algorithm>

#include "sprite_picture.h"
#include "main_data.h"
#include "game_netplay.h"
#include "game_pictures.h"
#include "game_battle.h"
#include "game_screen.h"
#include "game_windows.h"
#include "player.h"
#include "bitmap.h"
#include "game_map.h"
#include "maniac_picture_renderer.h"

Sprite_Picture::Sprite_Picture(int pic_id, Drawable::Flags flags)
	: Sprite(flags),
	pic_id(pic_id),
	feature_spritesheet(Player::IsRPG2k3ECommands()),
	feature_priority_layers(Player::IsPatchManiac() || Player::IsMajorUpdatedVersion()),
	feature_bottom_trans(Player::IsRPG2k3() && !Player::IsRPG2k3E() && !Player::game_config.patch_powermode.Get())
{
	// Initialize Z value for legacy pictures. Will be overriden in OnPictureShow if
	// priority layers feature is enabled.
	// Battle Animations are below pictures
	SetZ(Priority_PictureOld + pic_id);
}

void Sprite_Picture::OnPictureShow(bool reuse_pixels) {
	if (!reuse_pixels && Player::IsPatchManiac() && GetBitmap()) {
		auto& picture = Main_Data::game_pictures->GetPicture(pic_id);
		picture.InitManiacPixelLayout(!picture.bitmap_modified && !picture.data.name.empty() && !picture.IsWindowAttached());
	}
	if (!reuse_pixels) {
		ResetManiacPixels();
	}
	last_spritesheet_frame = -1;
	UpdatePictureZ();
}

void Sprite_Picture::SetPictureId(int id) {
	pic_id = id;
	UpdatePictureZ();
}

void Sprite_Picture::UpdatePictureZ() {
	SetZ(Priority_PictureOld + pic_id);
	const bool is_battle = Game_Battle::IsBattleRunning();
	const auto& pic = Main_Data::game_pictures->GetPicture(pic_id);

	if (feature_priority_layers) {
		// Battle Animations are above pictures
		Drawable::Z_t priority;
		if (is_battle) {
			priority = Drawable::GetPriorityForBattleLayer(pic.data.battle_layer);
		} else {
			priority = Drawable::GetPriorityForMapLayer(pic.data.map_layer);
		}
		if (priority > 0) {
			// Small offset (10) to ensure there is space for graphics that are
			// drawn at the image position (e.g. DynRPG Text Plugin)
			SetZ(priority + pic_id * 10);
		}
	}
}


void Sprite_Picture::Draw(Bitmap& dst) {
	const bool confirmed = netplay_pose && !netplay_pose->immediate_preview;
	const auto* captured_view = confirmed && netplay_pose->captured_view ? &*netplay_pose->captured_view : nullptr;
	const auto view = Game_Netplay::PictureTransform(pic_id, captured_view);
	const auto reflection = view.reflection;
	const int offset_x = view.offset_x + (confirmed ? view.confirmed_offset_x : 0);
	const int offset_y = view.offset_y + (confirmed ? view.confirmed_offset_y : 0);
	if (netplay_pose) {
		if (confirmed && !Game_Netplay::UsesConfirmedPicture(pic_id, captured_view, netplay_pose->birth)) return;
		const auto& pose = *netplay_pose;
		const auto& data = pose.data;
		if (pose.maniac_pixels && maniac_prepared) {
			if (data.current_top_trans == 100.0) return;
			int x = ManiacPicture::Nearest(data.current_x), y = ManiacPicture::Nearest(data.current_y);
			if (data.flags.affected_by_shake) { x += pose.shake_x; y += pose.shake_y; }
			if (Player::game_config.fake_resolution.Get()) { x += Player::menu_offset_x; y += Player::menu_offset_y; }
			x += offset_x;
			y += offset_y;
			Game_Netplay::RecordPictureDraw(pic_id, x, y, !confirmed);
			if (reflection == 2) x = dst.GetWidth() - x;
			ManiacPicture::Draw(dst, *maniac_prepared, data, x, y, pose.maniac_pixels->back(), reflection == 1);
		} else if (!Player::IsPatchManiac()) {
			DrawStandard(dst, data, static_cast<int32_t>(static_cast<uint32_t>(data.spritesheet_cols) *
					static_cast<uint32_t>(data.spritesheet_rows)),
				pose.tone, pose.flash, pose.shake_x, pose.shake_y, reflection, offset_x, offset_y);
		}
		return;
	}
	if (Game_Netplay::UsesConfirmedPicture(pic_id) || Game_Netplay::HidesLivePicture(pic_id)) return;
	const auto& pic = Main_Data::game_pictures->GetPicture(pic_id);
	const auto& data = pic.data;

	auto& bitmap = GetBitmap();

	if (!bitmap) {
		return;
	}

	if (pic.IsWindowAttached() && data.maniac_image_flags >> 24 != 1) PaintAttachedWindow(*bitmap);

	const bool is_battle = Game_Battle::IsBattleRunning();

	if (is_battle ? !pic.IsOnBattle() : !pic.IsOnMap()) {
		return;
	}
	if (Player::IsPatchManiac()) {
		// Native passes match the entire layer value. An unknown positive
		// layer still updates its picture state, but belongs to no draw pass.
		if ((is_battle ? GetPriorityForBattleLayer(data.battle_layer) : GetPriorityForMapLayer(data.map_layer)) == 0) return;
		if (data.current_top_trans == 100.0 || static_cast<uint32_t>(data.spritesheet_frame) >= static_cast<uint32_t>(pic.NumSpriteSheetFrames())) return;
		Rect frame = bitmap->GetRect();
		UpdateManiacPixels();
		auto prepared = GetPreparedBitmap(frame);
		if (!prepared) return;
		int x = ManiacPicture::Nearest(data.current_x), y = ManiacPicture::Nearest(data.current_y);
		if (data.flags.affected_by_shake) {
			x += Main_Data::game_screen->GetShakeOffsetX();
			y += Main_Data::game_screen->GetShakeOffsetY();
		}
		if (Player::game_config.fake_resolution.Get()) { x += Player::menu_offset_x; y += Player::menu_offset_y; }
		x += offset_x;
		y += offset_y;
		Game_Netplay::RecordPictureDraw(pic_id, x, y, true);
		if (reflection == 2) x = dst.GetWidth() - x;
		ManiacPicture::Draw(dst, *prepared, data, x, y, pic.GetManiacImageChromakey(), reflection == 1);
		return;
	}

	auto& screen = *Main_Data::game_screen;
	DrawStandard(dst, data, pic.NumSpriteSheetFrames(), screen.GetTone(), screen.GetFlashColor(),
		screen.GetShakeOffsetX(), screen.GetShakeOffsetY(), reflection, offset_x, offset_y);
}

void Sprite_Picture::PresentNetplay(NetplayPose pose) {
	const auto& data = pose.data;
	const auto priority = feature_priority_layers ? GetPriorityForMapLayer(data.map_layer) : 0;
	SetZ(priority > 0 ? priority + data.ID * 10 : Priority_PictureOld + data.ID);
	if (!netplay_pose || pose.bitmap != netplay_pose->bitmap ||
			data.spritesheet_cols != netplay_pose->data.spritesheet_cols ||
			data.spritesheet_rows != netplay_pose->data.spritesheet_rows) {
		SetBitmap(pose.bitmap);
		SetSrcRect(pose.bitmap->GetRect());
		last_spritesheet_frame = -1;
	}
	if (pose.maniac_pixels && (!netplay_pose || pose.bitmap != netplay_pose->bitmap ||
			pose.maniac_pixels != netplay_pose->maniac_pixels)) {
		maniac_prepared = ManiacPicture::Prepare(pose.bitmap, *pose.maniac_pixels, std::move(maniac_prepared), true);
	}
	if (netplay_pose) *netplay_pose = std::move(pose);
	else netplay_pose = std::make_unique<NetplayPose>(std::move(pose));
	SetVisible(!Player::IsPatchManiac() || priority > 0);
}

bool Sprite_Picture::RefreshStandard(int target_width, const lcf::rpg::SavePicture& data, int frames,
		const Tone& screen_tone, const Color& flash, int shake_x, int shake_y,
		int reflection, int offset_x, int offset_y) {
	const auto& bitmap = GetBitmap();
	// RPG Maker 2k3 1.12: Spritesheets
	if (feature_spritesheet
			&& frames > 1
			&& last_spritesheet_frame != data.spritesheet_frame)
	{
		last_spritesheet_frame = data.spritesheet_frame;

		const int sw = bitmap->GetWidth() / data.spritesheet_cols;
		const int sh = bitmap->GetHeight() / data.spritesheet_rows;
		const int sx = sw * ((data.spritesheet_frame) % data.spritesheet_cols);
		const int sy = sh * ((data.spritesheet_frame) / data.spritesheet_cols % data.spritesheet_rows);

		SetSrcRect(Rect{ sx, sy, sw, sh });
	}

	int x = data.current_x;
	int y = data.current_y;
	if (data.flags.affected_by_shake) {
		x -= shake_x;
		y -= shake_y;
	}

	if (Player::game_config.fake_resolution.Get()) {
		if (data.fixed_to_map) {
			// If the picture scrolls with the map, apply the black border if the map is too small
			int offset_x = 0;
			int map_width = Game_Map::GetTilesX() * TILE_SIZE;
			if (map_width < Player::screen_width) {
				offset_x += (Player::screen_width - map_width) / 2;
			}
			SetX(x + offset_x);

			int offset_y = 0;
			int map_height = Game_Map::GetTilesY() * TILE_SIZE;
			if (map_height < Player::screen_height) {
				offset_y += (Player::screen_height - map_height) / 2;
			}
			SetY(y + offset_y);
		} else {
			// If the picture doesn't scroll with the map, simulate the 340x240 screen
			SetX(x + Player::menu_offset_x);
			SetY(y + Player::menu_offset_y);
		}
	} else {
		SetX(x);
		SetY(y);
	}
	const int draw_x = GetX() + offset_x;
	const int draw_y = GetY() + offset_y;
	if (reflection || offset_x) SetX(reflection ? target_width - draw_x : draw_x);
	if (offset_y) SetY(draw_y);

	SetZoomX(data.current_magnify / 100.0);
	SetZoomY(data.current_magnify / 100.0);
	if (Player::IsPatchManiac()) {
		SetZoomY(data.maniac_current_magnify_height / 100.0);
	}

	auto sr = GetSrcRect();
	SetOx(sr.width / 2);
	SetOy(sr.height / 2);

	if (data.effect_mode == lcf::rpg::SavePicture::Effect_maniac_fixed_angle) {
		SetAngle(data.current_rotation * (2 * M_PI) / 360);
	} else if (data.effect_mode != lcf::rpg::SavePicture::Effect_wave) {
		SetAngle(data.current_rotation * (2 * M_PI) / 256);
	} else {
		SetAngle(0.0);
	}
	SetWaverPhase(data.effect_mode == lcf::rpg::SavePicture::Effect_wave ? data.current_waver * (2 * M_PI) / 256 : 0.0);
	SetWaverDepth(data.effect_mode == lcf::rpg::SavePicture::Effect_wave ? data.current_effect_power * 2 : 0);

	// Only older versions of RPG_RT apply the effects of current_bot_trans chunk.
	const auto top_trans = data.current_top_trans;
	const auto bottom_trans = feature_bottom_trans ? data.current_bot_trans : top_trans;

	SetOpacity(
		(int)(255 * (100 - top_trans) / 100),
		(int)(255 * (100 - bottom_trans) / 100));

	if (bottom_trans != top_trans) {
		SetBushDepth(GetHeight() / 2);
	} else {
		SetBushDepth(0);
	}

	auto tone = Tone((int) (data.current_red * 128 / 100),
			(int) (data.current_green * 128 / 100),
			(int) (data.current_blue * 128 / 100),
			(int) (data.current_sat * 128 / 100));
	if (data.flags.affected_by_tint) {
		tone = Blend(tone, screen_tone);
	}
	SetTone(tone);

	if (data.flags.affected_by_flash) {
		SetFlashEffect(flash);
	} else {
		SetFlashEffect(Color());
	}

	SetFlipX(bool(data.easyrpg_flip & lcf::rpg::SavePicture::EasyRpgFlip_x) != (reflection == 1));
	SetFlipY((data.easyrpg_flip & lcf::rpg::SavePicture::EasyRpgFlip_y) == lcf::rpg::SavePicture::EasyRpgFlip_y);
	SetBlendType(data.easyrpg_blend_mode);

	// Don't draw anything if zoom is at zero, helps avoid a glitchy rotated sprite in the top left corner
	if (GetZoomX() <= 0.0 || GetZoomY() <= 0.0) {
		return false;
	}

	return true;
}

void Sprite_Picture::PaintAttachedWindow(Bitmap& bitmap) {
	const auto* window = Main_Data::game_windows->GetWindowPtr(pic_id);
	if (window && window->window) {
		window->window->Draw(bitmap);
		SetDirty(true);
		ResetManiacPixels();
	}
}

bool Sprite_Picture::RefreshPictureState() {
	const auto& picture = Main_Data::game_pictures->GetPicture(pic_id);
	if (!GetBitmap() || (Game_Battle::IsBattleRunning() ? !picture.IsOnBattle() : !picture.IsOnMap())) return false;
	if (picture.IsWindowAttached() && picture.data.maniac_image_flags >> 24 != 1) PaintAttachedWindow(*GetBitmap());
	auto& screen = *Main_Data::game_screen;
	return RefreshStandard(Player::screen_width, picture.data, picture.NumSpriteSheetFrames(), screen.GetTone(),
		screen.GetFlashColor(), screen.GetShakeOffsetX(), screen.GetShakeOffsetY(), 0, 0, 0);
}

void Sprite_Picture::DrawStandard(Bitmap& dst, const lcf::rpg::SavePicture& data, int frames,
		const Tone& tone, const Color& flash, int shake_x, int shake_y,
		int reflection, int offset_x, int offset_y) {
	if (!RefreshStandard(dst.GetWidth(), data, frames, tone, flash, shake_x, shake_y, reflection, offset_x, offset_y)) return;
	if (data.current_top_trans != 100 || (feature_bottom_trans && data.current_bot_trans != 100)) {
		Game_Netplay::RecordPictureDraw(pic_id, reflection ? dst.GetWidth() - GetX() : GetX(), GetY(),
			!netplay_pose || netplay_pose->immediate_preview);
	}
	Sprite::Draw(dst);
}

void Sprite_Picture::UpdateManiacPixels() {
	if (!Player::IsPatchManiac()) return;
	auto& picture = Main_Data::game_pictures->GetPicture(pic_id);
	const bool initialize = picture.maniac_image_width <= 0 && GetBitmap();
	if (initialize)
		picture.InitManiacPixelLayout(!picture.bitmap_modified && !picture.data.name.empty() && !picture.IsWindowAttached());
	if (picture.data.current_top_trans == 100.0) return;
	const auto& bitmap = GetBitmap();
	if (!bitmap) return;
	const auto state = ManiacPicture::DescribeFrame(*bitmap, picture.data,
		Main_Data::game_screen->GetSaveData(), picture.GetManiacImageChromakey());
	if (!state) return;
	if (!maniac_prepared || maniac_source != bitmap || maniac_prepare_state != *state || maniac_source_revision != bitmap->GetManiacRevision()) {
		maniac_source = bitmap;
		maniac_prepare_state = *state;
		maniac_source_revision = bitmap->GetManiacRevision();
		maniac_pixels_pending = true;
	}
	// Resource pixels are immutable until GetMutableBitmap detaches them. Keep
	// this tick's exact frame/effects for reads, even if an event changes them
	// before the next draw. Mutable images must retain their historical pixels.
	if (!picture.maniac_resource_shared) MaterializeManiacPixels();
}

void Sprite_Picture::MaterializeManiacPixels() const {
	if (!maniac_pixels_pending) return;
	auto& picture = Main_Data::game_pictures->GetPicture(pic_id);
	maniac_prepared = ManiacPicture::Prepare(maniac_source, maniac_prepare_state,
		maniac_prepared, picture.maniac_resource_shared);
	maniac_pixels_pending = false;
	if (maniac_prepared) picture.RecordManiacProcessedFrame(maniac_prepared);
}

void Sprite_Picture::ResetManiacPixels() {
	maniac_source.reset();
	maniac_prepared.reset();
	maniac_pixels_pending = false;
}

BitmapRef Sprite_Picture::GetPreparedBitmap(Rect& rect) const {
	if (!Player::IsPatchManiac()) return Sprite::GetPreparedBitmap(rect);
	MaterializeManiacPixels();
	if (maniac_prepared) rect = maniac_prepared->GetRect();
	return maniac_prepared;
}

int Sprite_Picture::GetFrameWidth() const {
	const auto& pic = Main_Data::game_pictures->GetPicture(pic_id);
	const auto& data = pic.data;

	auto& bitmap = GetBitmap();
	assert(bitmap);

	if ((feature_spritesheet || Player::IsPatchManiac()) && pic.NumSpriteSheetFrames() > 1 && data.spritesheet_cols > 0) {
		return bitmap->GetWidth() / data.spritesheet_cols;
	} else {
		return bitmap->GetWidth();
	}
}

int Sprite_Picture::GetFrameHeight() const {
	const auto& pic = Main_Data::game_pictures->GetPicture(pic_id);
	const auto& data = pic.data;

	auto& bitmap = GetBitmap();
	assert(bitmap);

	if ((feature_spritesheet || Player::IsPatchManiac()) && pic.NumSpriteSheetFrames() > 1 && data.spritesheet_rows > 0) {
		return bitmap->GetHeight() / data.spritesheet_rows;
	} else {
		return bitmap->GetHeight();
	}
}
