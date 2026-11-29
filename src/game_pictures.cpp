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
#include <climits>
#include <cstring>
#include <zlib.h>
#include "bitmap.h"
#include "lcf/rpg/savepicture.h"
#include "options.h"
#include "cache.h"
#include "output.h"
#include "game_map.h"
#include "game_pictures.h"
#include "game_screen.h"
#include "game_system.h"
#include "game_windows.h"
#include "player.h"
#include "main_data.h"
#include "scene.h"
#include "drawable_mgr.h"
#include "sprite_picture.h"
#include "game_runtime_patches.h"
#include "maniac_picture_renderer.h"

static int32_t SignedPictureBits(uint32_t bits) {
	int32_t result;
	std::memcpy(&result, &bits, sizeof(result));
	return result;
}

static bool IsEmpty(const lcf::rpg::SavePicture& data, int frames) {
	lcf::rpg::SavePicture empty;
	empty.ID = data.ID;
	empty.frames = frames;

	return data == empty;
}

static bool IsEmpty(const lcf::rpg::SavePicture& data) {
	return IsEmpty(data, data.frames);
}

template <bool do_effect>
void SyncCurrentToFinish(lcf::rpg::SavePicture& data) {
	data.current_x = data.finish_x;
	data.current_y = data.finish_y;
	data.current_red = data.finish_red;
	data.current_green = data.finish_green;
	data.current_blue = data.finish_blue;
	data.current_sat = data.finish_sat;
	data.current_magnify = data.finish_magnify;
	data.maniac_current_magnify_height = data.maniac_finish_magnify_height;
	data.current_top_trans = data.finish_top_trans;
	if (data.maniac_image_flags >> 24 != 1) data.current_bot_trans = data.finish_bot_trans;
	if (do_effect) {
		data.current_effect_power = data.finish_effect_power;
	}
}

Game_Pictures::Picture::Picture(lcf::rpg::SavePicture save)
	: data(std::move(save))
{
	// FIXME: Make this more accurate by checking all animating chunks values to see if they all will remain stable.
	// Write unit tests to ensure it's correct.
	// Then add it to ErasePicture()
	needs_update = !IsEmpty(data);
}

void Game_Pictures::InitGraphics() {
	for (auto& pic: pictures) {
		RequestPictureSprite(*pic);
	}
}

void Game_Pictures::SetSaveData(std::vector<lcf::rpg::SavePicture> save)
{
	pictures.clear();
	if (Player::IsPatchManiac() && save.size() > static_cast<size_t>(GetMaxPictureId())) {
		save.resize(GetMaxPictureId());
	}

	frame_counter = save.empty() ? 0 : save.back().frames;

	// Don't create pictures for empty save picture data at the end of the vector.
	int num_pictures = static_cast<int>(save.size());
	while (num_pictures > 0) {
		if (!IsEmpty(save[num_pictures - 1], frame_counter)) {
			break;
		}
		--num_pictures;
	}

	pictures.reserve(num_pictures);
	for (int i = 0; i < num_pictures; ++i) {
		pictures.push_back(std::make_shared<Picture>(std::move(save[i])));
		pictures.back()->data.maniac_picture_active = Player::IsPatchManiac();
	}
}

std::vector<lcf::rpg::SavePicture> Game_Pictures::GetSaveData() const {
	std::vector<lcf::rpg::SavePicture> save;

	auto data_size = GetMaxPictureId();
	save.reserve(data_size);

	for (auto& pic: pictures) {
		auto data = pic->OnSave();
		if (Player::IsPatchManiac()) {
			data.time_left = std::max(0, data.time_left);
			data.maniac_picture_active = true;
		}
		if (Player::IsPatchManiac() && !pic->IsCanvas() && pic->bitmap_modified && pic->sprite && pic->sprite->GetBitmap()) {
			const auto& bitmap = *pic->sprite->GetBitmap();
			const int64_t bytes = static_cast<int64_t>(bitmap.GetWidth()) * bitmap.GetHeight() * 4;
			if (bytes <= 0 || bytes > INT32_MAX) Output::Error("Mutable picture {} exceeds save image dimensions", data.ID);
			std::vector<uint8_t> pixels(static_cast<size_t>(bytes));
			// Native PNG palette expansion (0xf3650) stores pixels as BGRA.
			size_t offset = 0;
			for (int y = 0; y < bitmap.GetHeight(); ++y) {
				for (int x = 0; x < bitmap.GetWidth(); ++x) {
					const auto color = bitmap.GetManiacColorAt(x, y);
					pixels[offset++] = color.blue;
					pixels[offset++] = color.green;
					pixels[offset++] = color.red;
					pixels[offset++] = color.alpha;
				}
			}
			uLongf compressed_size = compressBound(static_cast<uLong>(bytes));
			data.maniac_image_data.resize(compressed_size);
			if (compress2(data.maniac_image_data.data(), &compressed_size, pixels.data(), static_cast<uLong>(bytes), 9) != Z_OK)
				Output::Error("Failed to compress mutable picture {}", data.ID);
			data.maniac_image_data.resize(compressed_size);
			data.name.clear();
			data.maniac_image_flags = (data.maniac_image_flags & 0x00ffffff) | 0x02000000;
			data.maniac_image_dimensions = {bitmap.GetWidth(), bitmap.GetHeight()};
		}
		save.push_back(std::move(data));
	}

	// RPG_RT Save game data always has a constant number of pictures
	// depending on the engine version. We replicate this, unless we have even
	// more pictures than that.
	while (data_size > static_cast<int>(save.size())) {
		lcf::rpg::SavePicture data;
		data.ID = static_cast<int>(save.size()) + 1;
		if (Player::IsRPG2k3E()) {
			data.frames = frame_counter;
		}
		if (!Player::IsPatchManiac()) {
			// Default the values so they are not stored in the savegame
			data.maniac_current_magnify_height = 100;
			data.maniac_finish_magnify_height = 100;
		}
		save.push_back(std::move(data));
	}

	return save;
}

Game_Pictures::NetplaySnapshot Game_Pictures::CaptureNetplay() const {
	NetplaySnapshot state{{}, frame_counter};
	for (const auto& holder : pictures) {
		const auto& picture = *holder;
		const auto bitmap = picture.sprite ? picture.sprite->GetBitmap() : BitmapRef{};
		if (!bitmap && !picture.Exists()) continue;
		state.entries.push_back({picture.data, bitmap, picture.maniac_image_chromakey,
			picture.origin, picture.position_scaled, picture.needs_update,
			picture.sprite && picture.sprite->IsVisible()});
	}
	return state;
}

void Game_Pictures::RestoreNetplay(NetplaySnapshot state) {
	frame_counter = state.frame_counter;
	auto entry = state.entries.begin();
	for (auto& holder : pictures) {
		auto& picture = *holder;
		if (entry == state.entries.end() || entry->data.ID != picture.data.ID) {
			if (!picture.Exists() && (!picture.sprite || !picture.sprite->GetBitmap())) continue;
			const int id = picture.data.ID;
			picture.Erase();
			picture.data = {};
			picture.data.ID = id;
			picture.needs_update = false;
			continue;
		}
		// Keep prepared resource pixels when switching between matching layouts.
		const bool same_layout = entry->bitmap && picture.sprite && picture.sprite->GetBitmap() == entry->bitmap &&
			picture.data.spritesheet_cols == entry->data.spritesheet_cols &&
			picture.data.spritesheet_rows == entry->data.spritesheet_rows &&
			picture.data.easyrpg_type == entry->data.easyrpg_type &&
			picture.data.name.empty() == entry->data.name.empty();
		const bool same_layer = picture.data.map_layer == entry->data.map_layer &&
			picture.data.battle_layer == entry->data.battle_layer;
		picture.data = std::move(entry->data);
		picture.maniac_image_chromakey = entry->chromakey;
		picture.origin = entry->origin;
		picture.position_scaled = entry->position_scaled;
		picture.needs_update = entry->needs_update;
		picture.request_id = {};
		if (!same_layout) picture.ResetManiacPixelLayout();
		if (entry->bitmap || picture.sprite) {
			picture.CreateSprite();
			if (!same_layout) {
				picture.sprite->SetBitmap(entry->bitmap);
				picture.sprite->OnPictureShow();
			} else if (!same_layer) {
				picture.sprite->OnPictureShow(true);
			}
			picture.sprite->SetVisible(entry->visible);
		}
		++entry;
	}
}

int Game_Pictures::GetDefaultNumberOfPictures() {
	if (Player::IsEnglish()) {
		return 1000;
	}
	else if (Player::IsMajorUpdatedVersion()) {
		if (Player::IsPatchDynRpg() && Player::IsRPG2k3()) {
			// DynRPG only exists for RPG Maker 2003 1.08
			return 2000;
		}
		return 50;
	}
	else if (Player::IsRPG2k3Legacy()) {
		return 40;
	}
	else if (Player::IsRPG2kLegacy()) {
		return 20;
	}
	return 0;
}

int Game_Pictures::GetPictureCount() const {
	return static_cast<int>(pictures.size());
}

Game_Pictures::Picture& Game_Pictures::GetPicture(int id) {
	if (id <= 0 || (Player::IsPatchManiac() && id > GetMaxPictureId())) {
		Output::Error("Invalid Picture Access [{}]", id);
	}
	if (EP_UNLIKELY(id > static_cast<int>(pictures.size()))) {
		pictures.reserve(id);
		while (static_cast<int>(pictures.size()) < id) {
			pictures.push_back(std::make_shared<Picture>(static_cast<int>(pictures.size()) + 1));
		}
	}
	return *pictures[id - 1];
}
int Game_Pictures::GetMaxPictureId() const {
	if (Player::IsPatchManiac()) {
		return std::max(1, Main_Data::game_system->GetManiacPictureLimit());
	}
	return std::max(GetDefaultNumberOfPictures(), static_cast<int>(pictures.size()));
}

void Game_Pictures::SetManiacPictureLimit(int32_t limit) {
	Main_Data::game_system->SetManiacPictureLimit(limit);
	const int count = std::max(1, limit);
	// Clear attached windows and pending requests before destroying each tail slot.
	while (static_cast<int>(pictures.size()) > count) {
		pictures.back()->Erase();
		pictures.pop_back();
	}
	pictures.reserve(count);
	while (static_cast<int>(pictures.size()) < count) {
		pictures.push_back(std::make_shared<Picture>(static_cast<int>(pictures.size()) + 1));
	}
}

Game_Pictures::Picture* Game_Pictures::GetPicturePtr(int id) {
	return id > 0 && id <= static_cast<int>(pictures.size())
		? pictures[id - 1].get() : nullptr;
}

std::shared_ptr<Game_Pictures::Picture> Game_Pictures::GetPictureRef(int id) {
	GetPicture(id);
	return pictures[id - 1];
}

void Game_Pictures::ChangeManiacIds(int32_t operation, int32_t source, int32_t count,
	int32_t target_or_offset, bool ignore_errors) {
	GetPicture(GetMaxPictureId());
	int32_t target = operation == 0 || operation == 1 ? target_or_offset
		: SignedPictureBits(uint32_t(source) + uint32_t(target_or_offset));
	if (count <= 0 || target == source) return;
	const bool reverse = target > source;
	if (reverse) {
		source = SignedPictureBits(uint32_t(source) + uint32_t(count) - 1);
		target = SignedPictureBits(uint32_t(target) + uint32_t(count) - 1);
	}
	const auto valid = [size = pictures.size()](int32_t id) {
		return uint32_t(id) - 1 < size;
	};
	for (int32_t i = 0; i < count; ++i) {
		if (valid(target)) {
			auto& destination = pictures[target - 1];
			if (operation != 1) destination->Erase();
			if (valid(source)) {
				if (Main_Data::game_windows && (destination->IsWindowAttached() || pictures[source - 1]->IsWindowAttached()
					|| Main_Data::game_windows->HasPendingRequest(source) || Main_Data::game_windows->HasPendingRequest(target))) {
					Main_Data::game_windows->Exchange(source, target);
				}
				std::swap(pictures[source - 1], destination);
				pictures[source - 1]->data.ID = source;
				destination->data.ID = target;
				if (pictures[source - 1]->sprite) pictures[source - 1]->sprite->SetPictureId(source);
				if (destination->sprite) destination->sprite->SetPictureId(target);
			} else if (!ignore_errors) {
				Output::Error("Invalid Picture Access [{}]", source);
				return;
			}
		} else {
			if (!ignore_errors) {
				Output::Error("Invalid Picture Access [{}]", target);
				return;
			}
			if (valid(source)) pictures[source - 1]->Erase();
		}
		const uint32_t step = reverse ? uint32_t(-1) : 1;
		source = SignedPictureBits(uint32_t(source) + step);
		target = SignedPictureBits(uint32_t(target) + step);
	}
}

void Game_Pictures::OnMapChange() {
	for (auto& pic: pictures) {
		if (pic->data.flags.erase_on_map_change) {
			pic->Erase();
		}
	}
}

void Game_Pictures::OnBattleStart() {
	// Pictures are shared across scenes. Use their battle depth even when
	// their sprites finished loading on the map and are reused as-is.
	for (auto& pic: pictures) {
		if (pic->sprite) pic->sprite->UpdatePictureZ();
	}
}

void Game_Pictures::OnBattleEnd() {
	for (auto& pic: pictures) {
		if (pic->data.flags.erase_on_battle_end) {
			pic->Erase();
		} else if (pic->sprite) {
			pic->sprite->UpdatePictureZ();
		}
	}
}

bool Game_Pictures::Picture::Show(const ShowParams& params, bool reuse_pixels) {
	const bool was_maniac_text = Player::IsPatchManiac() && (data.maniac_image_flags >> 24) == 1;
	if (was_maniac_text) Erase();
	needs_update = true;
	data.maniac_picture_active = Player::IsPatchManiac();
	if (Player::IsPatchManiac()) {
		if (IsWindowAttached() && Main_Data::game_windows) Main_Data::game_windows->Erase(data.ID);
		request_id = {};
		bitmap_modified = false;
		if (!reuse_pixels) ResetManiacPixelLayout();
	}
	position_scaled = params.position_scaled;
	data.maniac_image_flags = params.maniac_image_flags;
	data.maniac_transparency_flags = params.maniac_transparency_flags;
	data.maniac_image_dimensions.clear();
	data.maniac_image_data.clear();

	data.name = params.name;
	data.use_transparent_color = params.use_transparent_color;
	data.fixed_to_map = params.fixed_to_map;
	SetNonEffectParams(params, true);

	data.effect_mode = params.effect_mode;
	if (data.effect_mode == lcf::rpg::SavePicture::Effect_none) {
		// params.effect_power seems to contain garbage here
		data.finish_effect_power = 0.0;
	} else {
		data.finish_effect_power = params.effect_power;
	}

	SyncCurrentToFinish<true>(data);
	data.start_x = data.current_x;
	data.start_y = data.current_y;
	if (data.effect_mode == lcf::rpg::SavePicture::Effect_maniac_fixed_angle) {
		data.current_effect_power = params.fixed_angle;
		data.current_rotation = params.fixed_angle;
	} else {
		data.current_rotation = 0.0;
	}
	data.current_waver = 0;
	data.time_left = 0;
	if (Player::IsPatchManiac()) data.finish_bot_trans = params.maniac_style;

	// RPG Maker 2k3 1.12
	data.frames = 0;
	data.spritesheet_rows = params.spritesheet_rows;
	data.spritesheet_cols = params.spritesheet_cols;
	data.spritesheet_play_once = params.spritesheet_play_once;
	data.spritesheet_frame = params.spritesheet_frame;
	data.spritesheet_speed = params.spritesheet_speed;
	data.maniac_spritesheet_start = params.maniac_spritesheet_start;
	data.maniac_spritesheet_end = params.maniac_spritesheet_end;
	data.maniac_spritesheet_finish = params.maniac_spritesheet_finish;
	data.map_layer = params.map_layer;
	data.battle_layer = params.battle_layer;

	if (data.map_layer == 0 && data.battle_layer == 0) {
		data.map_layer = 7;
	}

	data.flags.erase_on_map_change = (params.flags & 1) == 1;
	data.flags.erase_on_battle_end = (params.flags & 2) == 2;
	data.flags.affected_by_tint = (params.flags & 16) == 16;
	data.flags.affected_by_flash = (params.flags & 32) == 32;
	data.flags.affected_by_shake = (params.flags & 64) == 64;
	data.maniac_lifecycle_flags = static_cast<uint32_t>(params.flags);

	const auto num_frames = NumSpriteSheetFrames();

	bool result = true;

	// If an invalid frame is specified and no animation, skip loading picture data.
	if (num_frames > 0
			&& data.spritesheet_speed == 0
			&& (data.spritesheet_frame < 0 || data.spritesheet_frame >= num_frames))
	{
		if (sprite) {
			sprite->SetBitmap(nullptr);
		}
		result = false;
	}

	// Extensions
	data.easyrpg_flip = params.flip_x ? lcf::rpg::SavePicture::EasyRpgFlip_x : 0;
	data.easyrpg_flip |= params.flip_y ? lcf::rpg::SavePicture::EasyRpgFlip_y : 0;
	data.easyrpg_blend_mode = params.blend_mode;
	data.easyrpg_type = lcf::rpg::SavePicture::EasyRpgType_default;

	// Not saved as the coordinate system is directly transformed to "center"
	origin = params.origin;

	return result;
}

bool Game_Pictures::Show(int id, const ShowParams& params) {
	auto& pic = GetPicture(id);
	const bool reuse = Player::IsPatchManiac() && !params.name.empty() && pic.data.name == params.name
		&& !pic.bitmap_modified && !pic.IsWindowAttached()
		&& pic.sprite && pic.sprite->GetBitmap() && !pic.IsRequestPending()
		&& pic.data.spritesheet_cols == params.spritesheet_cols && pic.data.spritesheet_rows == params.spritesheet_rows
		&& pic.data.spritesheet_frame == params.spritesheet_frame && pic.data.spritesheet_speed == params.spritesheet_speed;
	if (pic.Show(params, reuse)) {
		if (reuse) {
			pic.sprite->OnPictureShow(true);
			pic.sprite->SetVisible(true);
			pic.ApplyOrigin(false);
			pic.sprite->UpdateManiacPixels();
			return true;
		}
		RequestPictureSprite(pic);
		return true;
	}
	return false;
}

void Game_Pictures::ChangeFile(int id, std::string name) {
	ChangeFile(GetPicture(id), std::move(name));
}

void Game_Pictures::ChangeFile(Picture& picture, std::string name) {
	if (Player::IsPatchManiac() && !name.empty() && name == picture.data.name
		&& picture.sprite && picture.sprite->GetBitmap()) return;
	if (picture.IsWindowAttached() && Main_Data::game_windows) Main_Data::game_windows->Erase(picture.data.ID);
	picture.ResetManiacPixelLayout();
	if (name.empty()) { picture.Erase(); return; }
	picture.request_id = {};
	picture.bitmap_modified = false;
	picture.data.easyrpg_type = lcf::rpg::SavePicture::EasyRpgType_default;
	picture.data.maniac_image_flags &= 255;
	picture.data.maniac_image_dimensions.clear();
	picture.data.maniac_image_data.clear();
	picture.data.name = std::move(name);
	picture.needs_update = true;
	if (picture.sprite) picture.sprite->SetVisible(false);
	RequestPictureSprite(picture, false);
}

void Game_Pictures::Picture::Move(const MoveParams& params) {
	const bool ignore_position = Player::IsLegacy() && data.fixed_to_map;
	auto effective = params;
	if (Player::IsPatchManiac() && (params.maniac_options & 2)) {
		// Native relative moves add to targets, not to interpolated values.
		const auto add_target = [](int32_t target, int32_t delta) {
			return static_cast<int32_t>(static_cast<uint32_t>(target) + static_cast<uint32_t>(delta));
		};
		effective.position_x += data.finish_x;
		effective.position_y += data.finish_y;
		effective.magnify_width = add_target(data.finish_magnify, params.magnify_width);
		effective.magnify_height = add_target(data.maniac_finish_magnify_height, params.magnify_height);
		effective.top_trans = add_target(data.finish_top_trans, params.top_trans);
	}
	// RGB targets are absolute even for relative moves; keep-RGBs is separate.
	if (Player::IsPatchManiac() && (params.maniac_options & 4)) {
		effective.red = data.finish_red;
		effective.green = data.finish_green;
		effective.blue = data.finish_blue;
		effective.saturation = data.finish_sat;
	}
	SetNonEffectParams(effective, !ignore_position);
	if (Player::IsPatchManiac() && params.maniac_style_mask) {
		// Native chunk 35 is a style word for text pictures. Move 0x3c6f0
		// preserves the font-size byte and the selected blend/flip nibbles.
		const uint32_t previous = static_cast<uint32_t>(data.finish_bot_trans);
		data.finish_bot_trans = (previous & ~params.maniac_style_mask) | (params.maniac_style & params.maniac_style_mask);
	}
	if (Player::IsPatchManiac()) {
		if (params.maniac_options & 64) {
			data.time_left = std::max(1, data.time_left);
		} else if (params.duration < 0) {
			const int32_t frames = static_cast<int32_t>(0u - static_cast<uint32_t>(params.duration));
			data.time_left = frames < 0 ? params.duration : frames;
		} else {
			const int32_t frames = static_cast<int32_t>(static_cast<uint32_t>(params.duration) * (DEFAULT_FPS / 10u));
			// 06d8c0 only interpolates ordinary attributes when remaining > 0.
			data.time_left = std::max(1, frames);
		}
	} else if (params.duration < 0) {
		data.time_left = -params.duration;
	} else {
		data.time_left = params.duration * DEFAULT_FPS / 10;
	}

	// Not saved as the coordinate system is directly transformed to "center"
	origin = params.origin;
	position_scaled = Player::IsPatchManiac() && (params.maniac_options & 256);
	ApplyOrigin(true);
	if (Player::IsPatchManiac()) {
		// 06c230 dispatches on the two low mode bits, but update uses the
		// complete mode. Angle writes the double target, leaving chunk46 alone.
		if (!(params.maniac_options & 8)) {
			const int previous = data.effect_mode & 3;
			const int next = params.effect_mode & 3;
			if (next == 3) {
				data.effect_mode = params.effect_mode;
				const double difference = std::abs(params.fixed_angle - data.current_rotation);
				if (difference > 180.0) data.current_rotation += data.current_rotation < difference ? 360.0 : -360.0;
				data.current_effect_power = params.fixed_angle;
			} else if (next == 0) {
				if (previous == 1) data.effect_mode = 0;
				else if (previous == 2) data.finish_effect_power = 0;
				else if (previous == 3) data.current_effect_power = 0;
			} else if (next == previous) {
				data.finish_effect_power = params.effect_power;
			} else {
				data.effect_mode = params.effect_mode;
				data.current_effect_power = params.effect_power;
				data.finish_effect_power = params.effect_power;
			}
		}
		needs_update = true;
		return;
	}

	// Note that data.effect_mode doesn't necessarily reflect the
	// last effect set. Possible states are:
	//
	// * effect_mode == lcf::rpg::SavePicture::Effect_none && finish_effect_power == 0
	//   Picture has not had an effect set since Show.
	// * effect_mode == lcf::rpg::SavePicture::Effect_none && finish_effect_power != 0
	//   Picture was set to no effect; previously, it was rotating.
	// * effect_mode == lcf::rpg::SavePicture::Effect_wave && finish_effect_power == 0
	//   Picture was set to no effect; previously, it was wavering.
	// * effect_mode == lcf::rpg::SavePicture::Effect_rotation
	//   Picture was set to rotate.
	// * effect_mode == lcf::rpg::SavePicture::Effect_wave && finish_effect_power != 0
	//   Picture was set to waver.

	bool started_with_no_effect =
		data.effect_mode == lcf::rpg::SavePicture::Effect_none && data.finish_effect_power == 0.0;
	if (Player::IsRPG2k() && started_with_no_effect) {
		// Possibly a bug(?) in RM2k: if Show Picture command has no
		// effect, a Move Picture command cannot add one
		return;
	}

	if (data.effect_mode == lcf::rpg::SavePicture::Effect_none && params.effect_mode == lcf::rpg::SavePicture::Effect_none) {
		// Nothing to do
	} else if (data.effect_mode == params.effect_mode) {
		data.finish_effect_power = params.effect_power;
	} else if (data.effect_mode == lcf::rpg::SavePicture::Effect_rotation && params.effect_mode == lcf::rpg::SavePicture::Effect_none) {
		data.effect_mode = lcf::rpg::SavePicture::Effect_none;
	} else if (data.effect_mode == lcf::rpg::SavePicture::Effect_wave && params.effect_mode == lcf::rpg::SavePicture::Effect_none) {
		data.finish_effect_power = 0;
	} else {
		data.effect_mode = params.effect_mode;
		data.current_effect_power = params.effect_power;
		data.finish_effect_power = params.effect_power;
	}
	if (params.effect_mode == lcf::rpg::SavePicture::Effect_maniac_fixed_angle) {
		data.current_effect_power = params.fixed_angle;
		if (Player::IsPatchManiac()) {
			// The fixed-angle Move branch writes only the double target; chunk46
			// retains its previous raw integer even when the effect mode changes.
			const double difference = std::abs(params.fixed_angle - data.current_rotation);
			if (difference > 180.0) data.current_rotation += data.current_rotation < difference ? 360.0 : -360.0;
		}
	}

	data.easyrpg_flip = params.flip_x ? lcf::rpg::SavePicture::EasyRpgFlip_x : 0;
	data.easyrpg_flip |= params.flip_y ? lcf::rpg::SavePicture::EasyRpgFlip_y : 0;
	data.easyrpg_blend_mode = params.blend_mode;
	if (data.maniac_image_flags >> 24 == 1) {
		const uint32_t style = static_cast<uint32_t>(data.finish_bot_trans);
		data.easyrpg_flip = ((style & 0x1000) ? lcf::rpg::SavePicture::EasyRpgFlip_x : 0)
			| ((style & 0x2000) ? lcf::rpg::SavePicture::EasyRpgFlip_y : 0);
		data.easyrpg_blend_mode = (style & 0xf00) == 0x100 ? static_cast<int>(Bitmap::BlendMode::Multiply)
			: (style & 0xf00) == 0x200 ? static_cast<int>(Bitmap::BlendMode::Additive)
			: (style & 0xf00) == 0x300 ? static_cast<int>(Bitmap::BlendMode::Overlay) : 0;
	}
}

void Game_Pictures::Move(int id, const MoveParams& params) {
	auto& pic = GetPicture(id);
	pic.Move(params);
}

void Game_Pictures::Picture::Erase() {
	ResetManiacPixelLayout();
	bitmap_modified = false;
	data.maniac_image_flags &= 255;
	data.maniac_image_dimensions.clear();
	data.maniac_image_data.clear();
	request_id = {};
	data.name.clear();
	if (sprite) {
		sprite->SetBitmap(nullptr);
		sprite->ResetManiacPixels();
	}
	if (IsWindowAttached()) {
		Main_Data::game_windows->Erase(data.ID);
	}
	data.easyrpg_type = lcf::rpg::SavePicture::EasyRpgType_default;
}

void Game_Pictures::Erase(int id) {
	auto* pic = GetPicturePtr(id);
	if (EP_LIKELY(pic)) {
		pic->Erase();
	}
}

void Game_Pictures::EraseAll() {
	for (auto& pic: pictures) {
		pic->Erase();
	}
}

bool Game_Pictures::Picture::Exists() const {
	// Incompatible with the Yume2kki edge-case that uses empty filenames
	return !data.name.empty() || !IsNormalPicture() || (bitmap_modified && sprite && sprite->GetBitmap());
}

void Game_Pictures::Picture::CreateSprite() {
	if (!sprite) {
		sprite = std::make_unique<Sprite_Picture>(data.ID, Drawable::Flags::Shared);
	}
}

bool Game_Pictures::Picture::IsRequestPending() const {
	return request_id != nullptr || (Player::IsPatchManiac() && Main_Data::game_windows
		&& Main_Data::game_windows->HasPendingRequest(data.ID));
}

void Game_Pictures::Picture::MakeRequestImportant() const {
	if (Player::IsPatchManiac() && Main_Data::game_windows && Main_Data::game_windows->HasPendingRequest(data.ID)) return;
	FileRequestAsync* request = AsyncHandler::RequestFile("Picture", data.name);
	request->SetImportantFile(true);
}

void Game_Pictures::RequestPictureSprite(Picture& pic, bool apply_origin) {
	if (Player::IsPatchManiac() && pic.data.maniac_image_flags >> 24 == 1) {
		Main_Data::game_windows->RestoreManiacTextPicture(pic);
		return;
	}
	const auto& name = pic.data.name;
	if (name.empty()) {
		if (Player::IsPatchManiac() && pic.data.maniac_image_flags >> 24 == 2 && !pic.bitmap_modified)
			pic.RestoreModifiedBitmap();
		else if (Player::IsPatchManiac() && !pic.bitmap_modified) pic.LoadCanvas();
		return;
	}

	FileRequestAsync* request = AsyncHandler::RequestFile("Picture", name);
	request->SetGraphicFile(true);
	pic.request_id = request->Bind(&Game_Pictures::OnPictureSpriteReady, this, apply_origin);
	request->Start();
}

void Game_Pictures::Picture::OnPictureSpriteReady(bool apply_origin) {
	bitmap_modified = false;
	data.maniac_image_flags &= 255;
	data.maniac_image_dimensions.clear();
	data.maniac_image_data.clear();
	auto bitmap = Cache::Picture(data.name, data.use_transparent_color);
	maniac_image_chromakey = data.use_transparent_color;
	if (Player::IsPatchManiac()) data.maniac_image_dimensions = {bitmap->GetWidth(), bitmap->GetHeight()};

	sprite->SetBitmap(bitmap);
	sprite->OnPictureShow();
	sprite->SetVisible(true);

	if (apply_origin) ApplyOrigin(false);
	if (Player::IsPatchManiac()) sprite->UpdateManiacPixels();
}

BitmapRef Game_Pictures::Picture::GetMutableBitmap(bool flatten_spritesheet) {
	if (!sprite || !sprite->GetBitmap()) return {};
	auto bitmap = sprite->GetBitmap();
	if (Player::IsPatchManiac() && maniac_image_width <= 0) InitManiacPixelLayout(false);
	// Preserve both the last processed frame and an initially hidden picture's
	// zero allocation before a command detaches and changes the resource.
	if (Player::IsPatchManiac()) GetManiacReadBitmap(true);
	const bool flatten = flatten_spritesheet && (data.spritesheet_cols > 1 || data.spritesheet_rows > 1);
	if (!bitmap_modified || flatten) {
		// Pictures loaded from Cache may share this image with other pictures.
		Rect source = bitmap->GetRect();
		if (flatten) {
			if (data.spritesheet_cols <= 0 || data.spritesheet_rows <= 0) return {};
			const int width = bitmap->GetWidth() / data.spritesheet_cols;
			const int height = bitmap->GetHeight() / data.spritesheet_rows;
			const int64_t x = static_cast<int64_t>(data.spritesheet_frame % data.spritesheet_cols) * width;
			const int64_t y = static_cast<int64_t>(data.spritesheet_frame / data.spritesheet_cols) * height;
			if (width <= 0 || height <= 0 || x < 0 || y < 0 || x + width > bitmap->GetWidth() || y + height > bitmap->GetHeight()) return {};
			source = Rect(static_cast<int>(x), static_cast<int>(y), width, height);
		}
		auto copy = Bitmap::Create(source.width, source.height, true);
		for (int y = 0; y < source.height; ++y) for (int x = 0; x < source.width; ++x)
			copy->SetManiacColorAt(x, y, bitmap->GetManiacColorAt(source.x + x, source.y + y));
		bitmap = std::move(copy);
		bitmap_modified = true;
	}
	if (maniac_processed && maniac_processed->IsReadOnly()) {
		auto processed = Bitmap::Create(maniac_image_width, maniac_image_height, true);
		processed->CopyManiacPixels(0, 0, *maniac_processed, maniac_processed->GetRect());
		maniac_processed = std::move(processed);
	}
	maniac_resource_shared = false;
	if (flatten) {
		maniac_frame_width = bitmap->GetWidth();
		maniac_frame_height = bitmap->GetHeight();
		data.spritesheet_cols = data.spritesheet_rows = 1;
		data.spritesheet_frame = data.spritesheet_speed = data.frames = 0;
		data.spritesheet_play_once = false;
		data.maniac_spritesheet_start = data.maniac_spritesheet_end = data.maniac_spritesheet_finish = 0;
	}
	if (IsWindowAttached() && Main_Data::game_windows) Main_Data::game_windows->Erase(data.ID);
	data.name.clear();
	data.maniac_image_flags = (data.maniac_image_flags & 0x00ffffff) | 0x02000000;
	data.easyrpg_type = lcf::rpg::SavePicture::EasyRpgType_default;
	sprite->SetBitmap(bitmap);
	return bitmap;
}

void Game_Pictures::Picture::RestoreModifiedBitmap() {
	const auto& dimensions = data.maniac_image_dimensions;
	if (dimensions.size() != 2 || dimensions[0] <= 0 || dimensions[1] <= 0 || dimensions[0] > INT32_MAX / 4) {
		Output::Warning("Mutable picture {} has invalid saved dimensions", data.ID);
		return;
	}
	const int64_t bytes = static_cast<int64_t>(dimensions[0]) * dimensions[1] * 4;
	if (bytes > INT32_MAX || data.maniac_image_data.empty()) {
		Output::Warning("Mutable picture {} has invalid saved image storage", data.ID);
		return;
	}
	std::vector<uint8_t> pixels(static_cast<size_t>(bytes));
	uLongf decoded_size = static_cast<uLongf>(bytes);
	if (uncompress(pixels.data(), &decoded_size, data.maniac_image_data.data(), static_cast<uLong>(data.maniac_image_data.size())) != Z_OK
			|| decoded_size != static_cast<uLongf>(bytes)) {
		Output::Warning("Mutable picture {} has invalid compressed pixels", data.ID);
		return;
	}
	auto bitmap = Bitmap::Create(dimensions[0], dimensions[1], true);
	for (int y = 0; y < dimensions[1]; ++y) for (int x = 0; x < dimensions[0]; ++x) {
		const size_t offset = (static_cast<size_t>(y) * dimensions[0] + x) * 4;
		bitmap->SetManiacColorAt(x, y, Color(pixels[offset + 2], pixels[offset + 1], pixels[offset], pixels[offset + 3]));
	}
	CreateSprite();
	sprite->SetBitmap(bitmap);
	sprite->OnPictureShow();
	sprite->SetVisible(true);
	bitmap_modified = true;
	data.easyrpg_type = lcf::rpg::SavePicture::EasyRpgType_default;
	data.current_bot_trans = 0.0; // Chunk 0x12 held dimensions, not bottom transparency.
	ApplyOrigin(false);
	if (Player::IsPatchManiac()) sprite->UpdateManiacPixels();
}

void Game_Pictures::OnPictureSpriteReady(FileRequestResult* result, bool apply_origin) {
	// The binding moves with the object when 3017 swaps slots.
	for (auto& pic : pictures) {
		if (pic->request_id && *pic->request_id == result->request_id) {
			pic->request_id = nullptr;
			pic->CreateSprite();
			pic->OnPictureSpriteReady(apply_origin);
			return;
		}
	}
}

void Game_Pictures::Picture::ResetManiacPixelLayout() {
	maniac_image_width = maniac_image_height = maniac_frame_width = maniac_frame_height = 0;
	maniac_resource_shared = false;
	maniac_processed.reset();
}

void Game_Pictures::Picture::InitManiacPixelLayout(bool resource_shared) {
	ResetManiacPixelLayout();
	if (!sprite || !sprite->GetBitmap()) return;
	const auto& raw = *sprite->GetBitmap();
	if (data.spritesheet_cols <= 0 || data.spritesheet_rows <= 0) return;
	maniac_frame_width = raw.GetWidth() / data.spritesheet_cols;
	maniac_frame_height = raw.GetHeight() / data.spritesheet_rows;
	maniac_image_width = resource_shared ? maniac_frame_width : raw.GetWidth();
	maniac_image_height = resource_shared ? maniac_frame_height : raw.GetHeight();
	maniac_resource_shared = resource_shared;
	if (!resource_shared && maniac_image_width > 0 && maniac_image_height > 0) {
		maniac_processed = Bitmap::Create(maniac_image_width, maniac_image_height, true);
		if (maniac_processed) maniac_processed->Clear();
	}
}

void Game_Pictures::Picture::RecordManiacProcessedFrame(const BitmapRef& frame) {
	if (frame->GetWidth() > maniac_image_width || frame->GetHeight() > maniac_image_height)
		Output::Error("Maniac picture {} frame exceeds processed allocation", data.ID);
	// Resource pictures expose the same prepared frame to drawing and pixel
	// queries. Mutable kind2 allocations must retain pixels outside this frame.
	if (maniac_resource_shared && frame->GetWidth() == maniac_image_width && frame->GetHeight() == maniac_image_height) {
		maniac_processed = frame;
		return;
	}
	if (!maniac_processed) return;
	// Native e40c0 writes this frame to origin0; the rest of a kind2 full
	// allocation keeps its earlier/zero pixels. Display still uses Sprite's frame.
	maniac_processed->CopyManiacPixels(0, 0, *frame, frame->GetRect());
}

BitmapRef Game_Pictures::Picture::GetManiacReadBitmap(bool processed) {
	if (processed && sprite) {
		sprite->MaterializeManiacPixels();
		// Hidden/invalid first frames expose the original zero-filled allocation.
		if (!maniac_processed && maniac_image_width > 0 && maniac_image_height > 0) {
			maniac_processed = Bitmap::Create(maniac_image_width, maniac_image_height, true);
			maniac_processed->Clear();
		}
	}
	return processed ? maniac_processed : sprite ? sprite->GetBitmap() : BitmapRef();
}

Color Game_Pictures::Picture::ReadManiacPixel(const Bitmap& source, bool processed, int x, int y) const {
	if (data.spritesheet_cols <= 0) return {};
	const int stride = processed ? maniac_image_width : source.GetWidth();
	int64_t offset = int64_t(y) * stride + x;
	if (!processed || !maniac_resource_shared) {
		offset += int64_t(data.spritesheet_frame / data.spritesheet_cols) * maniac_frame_height * stride
			+ int64_t(data.spritesheet_frame % data.spritesheet_cols) * maniac_frame_width;
	}
	const int64_t capacity = int64_t(source.GetWidth()) * source.GetHeight();
	// Native addresses pixels linearly. A frame X offset can pass image width
	// yet still name an allocated next-row word; do not reject that valid word.
	if (offset < 0 || offset >= capacity || source.GetWidth() <= 0) return {};
	return source.GetManiacColorAt(static_cast<int>(offset % source.GetWidth()), static_cast<int>(offset / source.GetWidth()));
}

void Game_Pictures::Picture::ClearManiacTileRect(const Rect& rect) {
	if (!sprite || !sprite->GetBitmap()) return;
	auto& raw = *sprite->GetBitmap();
	const int left = std::max(0, rect.x), top = std::max(0, rect.y);
	const int right = static_cast<int>(std::min<int64_t>(maniac_image_width, int64_t(rect.x) + rect.width));
	const int bottom = static_cast<int>(std::min<int64_t>(maniac_image_height, int64_t(rect.y) + rect.height));
	if (right <= left || bottom <= top) return;
	const int64_t capacity = int64_t(raw.GetWidth()) * raw.GetHeight();
	for (int y = top; y < bottom; ++y) {
		for (int x = left; x < right; ++x) {
			const int64_t offset = int64_t(y) * maniac_image_width + x;
			if (offset < capacity) raw.SetManiacColorAt(static_cast<int>(offset % raw.GetWidth()), static_cast<int>(offset / raw.GetWidth()), Color(0,0,0,0));
			if (maniac_processed) maniac_processed->SetManiacColorAt(x, y, Color(0,0,0,0));
		}
	}
}

void Game_Pictures::Picture::CopyManiacTilePart(int x, int y, const Bitmap& source,
	const Rect& source_rect, bool skip_alpha_zero) {
	if (!sprite || !sprite->GetBitmap()) return;
	auto& raw = *sprite->GetBitmap();
	const int64_t capacity = int64_t(raw.GetWidth()) * raw.GetHeight();
	for (int row = 0; row < source_rect.height; ++row) {
		const int64_t dy = int64_t(y) + row, sy = int64_t(source_rect.y) + row;
		if (dy < 0 || dy >= maniac_image_height || sy < 0 || sy >= source.GetHeight()) continue;
		for (int col = 0; col < source_rect.width; ++col) {
			const int64_t dx = int64_t(x) + col, sx = int64_t(source_rect.x) + col;
			if (dx < 0 || dx >= maniac_image_width || sx < 0 || sx >= source.GetWidth()) continue;
			const auto pixel = source.GetManiacColorAt(static_cast<int>(sx), static_cast<int>(sy));
			if (skip_alpha_zero && pixel.alpha == 0) continue;
			const int64_t offset = dy * maniac_image_width + dx;
			if (offset < capacity) raw.SetManiacColorAt(static_cast<int>(offset % raw.GetWidth()), static_cast<int>(offset / raw.GetWidth()), pixel);
		}
	}
}

void Game_Pictures::Picture::ApplyOrigin(bool is_move) {
	if (origin == 0 || !sprite || !sprite->GetBitmap()) {
		return;
	}

	double x;
	double y;

	if (is_move) {
		x = data.finish_x;
		y = data.finish_y;
	} else {
		x = data.current_x;
		y = data.current_y;
	}

	double width = sprite->GetFrameWidth();
	double height = sprite->GetFrameHeight();
	if (Player::IsPatchManiac()) {
		// 214de8: positive half truncates; the negative half includes the
		// odd pixel. These asymmetric offsets also apply to text pictures.
		static constexpr uint8_t offsets[16] = {0, 5, 7, 13, 15, 1, 3, 4, 12, 0, 0, 0, 0, 0, 0, 0};
		if (position_scaled) {
			width = static_cast<int32_t>(static_cast<uint32_t>(width) * static_cast<uint32_t>(data.finish_magnify)) / 100;
			height = static_cast<int32_t>(static_cast<uint32_t>(height) * static_cast<uint32_t>(data.maniac_finish_magnify_height)) / 100;
		}
		const auto half = [](int size, int mode) {
			return mode == 1 ? size / 2 : mode == 3 ? -size / 2 - (size & 1) : 0;
		};
		const auto offset = offsets[static_cast<unsigned>(origin) & 15];
		// The low two bits describe Y and the high two bits describe X.
		x += half(static_cast<int>(width), (offset >> 2) & 3);
		y += half(static_cast<int>(height), offset & 3);
	} else {

	switch (origin) {
		case 1:
			// Top-Left
			x += width / 2;
			y += height / 2;
			break;
		case 2:
			// Bottom-Left
			x += (width / 2);
			y -= (height / 2);
			break;
		case 3:
			// Top-Right
			x -= (width / 2);
			y += (height / 2);
			break;
		case 4:
			// Bottom-Right
			x -= (width / 2);
			y -= (height / 2);
			break;
		case 5:
			// Top
			y += (height / 2);
			break;
		case 6:
			// Bottom
			y -= (height / 2);
			break;
		case 7:
			// Left
			x += (width / 2);
			break;
		case 8:
			// Right
			x -= (width / 2);
			break;
	}
	}

	x = std::floor(x);
	y = std::floor(y);

	if (!is_move) {
		data.current_x = x;
		data.current_y = y;
		data.start_x = x;
		data.start_y = y;
	}
	data.finish_x = x;
	data.finish_y = y;

	// Origin was applied, prevent applying again in later calls
	origin = 0;
}

void Game_Pictures::Picture::OnMapScrolled(int dx16, int dy16) {
	if (data.fixed_to_map && IsOnMap()) {
		// Instead of modifying the Ox/Oy offset the real position is altered
		// based on map scroll because of savegame compatibility with RPG_RT

		auto dx = static_cast<double>(dx16) / TILE_SIZE;

		data.finish_x = data.finish_x - dx;
		data.current_x = data.current_x - dx;
		data.start_x = data.start_x - dx;

		auto dy = static_cast<double>(dy16) / TILE_SIZE;

		data.finish_y = data.finish_y - dy;
		data.current_y = data.current_y - dy;
		data.start_y = data.start_y - dy;
	}
}

void Game_Pictures::OnMapScrolled(int dx, int dy) {
	for (auto& pic: pictures) {
		pic->OnMapScrolled(dx, dy);
	}
}

void Game_Pictures::Picture::AttachWindow(const Window_Base& window) {
	data.easyrpg_type = lcf::rpg::SavePicture::EasyRpgType_window;
	if (Player::IsPatchManiac() && data.maniac_image_flags >> 24 == 1) {
		data.maniac_image_dimensions = {window.GetWidth(), window.GetHeight()};
	}

	CreateSprite();

	auto bmp = std::make_shared<Bitmap>(window.GetWidth(), window.GetHeight(), data.use_transparent_color);
	bmp->SetId(fmt::format("Window:addr={},w={},h={}", (void*)&window, window.GetWidth(), window.GetHeight()));

	sprite->SetBitmap(bmp);
	maniac_image_chromakey = data.use_transparent_color;
	sprite->OnPictureShow();
	sprite->SetVisible(true);

	ApplyOrigin(false);
}

void Game_Pictures::Picture::LoadCanvas() {
	if (data.maniac_image_data.empty()) {
		return;
	}

	// Size is stored in the (unused in later 2k3) current_bot_trans, wtf?
	std::array<uint32_t, 2> dim;
	std::memcpy(dim.data(), &data.current_bot_trans, 8);

	// Image data is a compressed buffer (deflate)
	auto& compressed = data.maniac_image_data;
	z_stream strm{};
	strm.next_in = const_cast<Bytef*>(compressed.data());
	strm.avail_in = static_cast<uInt>(compressed.size());

	if (inflateInit(&strm) != Z_OK) {
		Output::Warning("LoadCanvas (Pic {}}: inflateInit failed", data.ID);
		return;
	}

	std::vector<unsigned char> output;
	const size_t CHUNK_SIZE = 16384;
	unsigned char temp[CHUNK_SIZE];

	int ret;
	do {
		strm.next_out = temp;
		strm.avail_out = CHUNK_SIZE;

		ret = inflate(&strm, Z_NO_FLUSH);

		if (ret != Z_OK && ret != Z_STREAM_END) {
			inflateEnd(&strm);
			Output::Warning("LoadCanvas (Pic {}}: inflate failed (err={})", data.ID, ret);
			return;
		}

		size_t bytes_produced = CHUNK_SIZE - strm.avail_out;
		output.insert(output.end(), temp, temp + bytes_produced);
	} while (ret != Z_STREAM_END);

	inflateEnd(&strm);

	if (output.size() != dim[0] * dim[1] * 4) {
		Output::Warning("LoadCanvas (Pic {}): Wrong buffer size", data.ID);
		return;
	}

	// Convert from Maniac Patch format to our screen format
	auto format = format_B8G8R8A8_a().format();
	auto bmp = Bitmap::Create(output.data(), dim[0], dim[1], dim[0] * 4, format);
	CreateSprite();
	sprite->SetBitmap(Bitmap::Create(*bmp, bmp->GetRect()));
	data.maniac_image_data = {}; // Save memory
	data.easyrpg_type = lcf::rpg::SavePicture::EasyRpgType_canvas;
	sprite->OnPictureShow();
	sprite->SetVisible(true);
}

lcf::rpg::SavePicture Game_Pictures::Picture::OnSave() const {
	auto save_data = data;

	if (IsCanvas()) {
		// Write compressed image data into the savefile
		auto& bitmap = *sprite->GetBitmap();

		// Convert from our screen format to Maniac Patch format
		auto format = format_B8G8R8A8_a().format();
		auto bmp_out = Bitmap::Create(nullptr, bitmap.width(), bitmap.height(), bitmap.width() * 4, format);
		bmp_out->Blit(0, 0, bitmap, bitmap.GetRect(), Opacity::Opaque());

		// Compress
		z_stream strm{};
		strm.next_in = reinterpret_cast<Bytef*>(bmp_out->pixels());
		strm.avail_in = static_cast<uInt>(bmp_out->pitch() * bmp_out->height());

		if (deflateInit(&strm, Z_DEFAULT_COMPRESSION) != Z_OK) {
			Output::Warning("LoadCanvas (Pic {}}: deflateInit failed", data.ID);
			return {};
		}

		std::vector<unsigned char> output;
		const size_t CHUNK_SIZE = 16384;
		unsigned char temp[CHUNK_SIZE];

		int ret;
		do {
			strm.next_out = temp;
			strm.avail_out = CHUNK_SIZE;

			ret = deflate(&strm, Z_FINISH);

			if (ret != Z_OK && ret != Z_STREAM_END) {
				deflateEnd(&strm);
				Output::Warning("LoadCanvas (Pic {}}: deflate failed", data.ID);
				return {};
			}

			size_t bytes_produced = CHUNK_SIZE - strm.avail_out;
			output.insert(output.end(), temp, temp + bytes_produced);
		} while (ret != Z_STREAM_END);

		deflateEnd(&strm);

		// Save the data
		save_data.maniac_image_data = output;

		std::array<uint32_t, 2> dim;
		dim[0] = bitmap.width();
		dim[1] = bitmap.height();
		std::memcpy(&save_data.current_bot_trans, dim.data(), 8);
	}

	return save_data;
}

bool Game_Pictures::Picture::IsNormalPicture() const {
	return data.easyrpg_type == lcf::rpg::SavePicture::EasyRpgType_default;
}

void Game_Pictures::Picture::AttachManiacTextBitmap(const BitmapRef& bitmap) {
	if (!bitmap) return;
	request_id = {};
	CreateSprite();
	data.easyrpg_type = lcf::rpg::SavePicture::EasyRpgType_window;
	data.maniac_image_dimensions = {bitmap->GetWidth(), bitmap->GetHeight()};
	data.maniac_image_data.clear();
	bitmap_modified = false;
	maniac_image_chromakey = data.use_transparent_color;
	sprite->SetBitmap(bitmap);
	sprite->OnPictureShow();
	sprite->SetVisible(true);
	needs_update = true;
	sprite->UpdateManiacPixels();
}

bool Game_Pictures::Picture::IsWindowAttached() const {
	return data.easyrpg_type == lcf::rpg::SavePicture::EasyRpgType_window;
}

bool Game_Pictures::Picture::IsCanvas() const {
	return data.easyrpg_type == lcf::rpg::SavePicture::EasyRpgType_canvas;
}

void Game_Pictures::Picture::Update(bool is_battle, bool prepare_pixels) {
	if ((is_battle && !IsOnBattle()) || (!is_battle && !IsOnMap())) {
		return;
	}
	if (Player::IsPatchManiac()) {
		if (!needs_update) {
			if (prepare_pixels && sprite) sprite->UpdateManiacPixels();
			return;
		}
		if (data.spritesheet_speed != 0 && static_cast<uint32_t>(data.spritesheet_speed) <= static_cast<uint32_t>(data.frames)) {
			data.spritesheet_frame = static_cast<int32_t>(static_cast<uint32_t>(data.spritesheet_frame) + 1u);
			data.frames = 0;
			if (static_cast<uint32_t>(data.spritesheet_frame) > static_cast<uint32_t>(data.maniac_spritesheet_end)) {
				data.spritesheet_frame = data.maniac_spritesheet_start;
				if (data.maniac_spritesheet_finish == 1) Erase();
			}
		}
		const int remaining = data.time_left;
		const double weight = remaining > 0 ? 1.0 / remaining : 1.0;
		const auto interpolate = [weight](double value, double target) { return value + (target - value) * weight; };
		if (remaining >= 0) {
			if (remaining > 0) {
				data.current_x = interpolate(data.current_x, data.finish_x);
				data.current_y = interpolate(data.current_y, data.finish_y);
				data.current_magnify = interpolate(data.current_magnify, data.finish_magnify);
				data.maniac_current_magnify_height = interpolate(data.maniac_current_magnify_height, data.maniac_finish_magnify_height);
				data.current_top_trans = interpolate(data.current_top_trans, data.finish_top_trans);
				data.current_red = interpolate(data.current_red, data.finish_red);
				data.current_green = interpolate(data.current_green, data.finish_green);
				data.current_blue = interpolate(data.current_blue, data.finish_blue);
				data.current_sat = interpolate(data.current_sat, data.finish_sat);
			}
			--data.time_left;
		}
		const int power = ManiacPicture::Truncate(data.current_effect_power);
		if (data.effect_mode == 0 && power > 0) {
			const int revolution = 256 / power;
			const double angle = data.current_rotation;
			if (revolution < data.time_left || angle > 0.0) {
				// The native store at 06db5b targets power, not angle.
				data.current_effect_power = angle - std::trunc(angle / 256.0) * 256.0 + data.current_effect_power;
				if (revolution >= data.time_left && angle >= 256.0) data.current_rotation = 0;
			}
		} else if (data.effect_mode == 1) {
			data.current_effect_power = interpolate(data.current_effect_power, data.finish_effect_power);
			data.current_rotation += data.current_effect_power;
		} else if (data.effect_mode == 2) {
			data.current_waver = static_cast<int32_t>(static_cast<uint32_t>(data.current_waver) + 8u);
			data.current_effect_power = interpolate(data.current_effect_power, data.finish_effect_power);
		} else if (data.effect_mode == 3) {
			data.current_rotation = interpolate(data.current_rotation, data.current_effect_power);
		}
		data.frames = static_cast<int32_t>(static_cast<uint32_t>(data.frames) + 1u);
		if (prepare_pixels && sprite) sprite->UpdateManiacPixels();
		return;
	}

	if (Player::IsRPG2k3ECommands()) {
		++data.frames;
	}

	if (!needs_update) {
		return;
	}

	if (data.time_left > 0) {
		--data.time_left;
	}

	auto interpolate = [dt=static_cast<double>(data.time_left + 1)](double current, double finish) {
		return (finish - current) / dt + current;
	};

	if (data.time_left <= 0) {
		SyncCurrentToFinish<false>(data);
	} else {
		data.current_x = interpolate(data.current_x, data.finish_x);
		data.current_y = interpolate(data.current_y, data.finish_y);
		data.current_red = interpolate(data.current_red, data.finish_red);
		data.current_green = interpolate(data.current_green, data.finish_green);
		data.current_blue = interpolate(data.current_blue, data.finish_blue);
		data.current_sat = interpolate(data.current_sat, data.finish_sat);
		data.current_magnify = interpolate(data.current_magnify, data.finish_magnify);
		data.maniac_current_magnify_height = interpolate(data.maniac_current_magnify_height, data.maniac_finish_magnify_height);
		data.current_top_trans = interpolate(data.current_top_trans, data.finish_top_trans);
		if (data.maniac_image_flags >> 24 != 1) data.current_bot_trans = interpolate(data.current_bot_trans, data.finish_bot_trans);
	}

	// When a move picture disables rotation effect, we continue rotating
	// until one full revolution is done. There is a bug in RPG_RT where this
	// only happens when the current rotation and power is positive. We emulate this for now.
	if (data.effect_mode == lcf::rpg::SavePicture::Effect_none && data.current_effect_power > 0) {
		// RPG_RT calculates this and compares it against remaining time.
		const auto et = 256 / static_cast<int>(data.current_effect_power);

		if (et < data.time_left || data.current_rotation > 0.0) {
			data.current_rotation = std::fmod(data.current_rotation, 256.0);
			data.current_rotation += data.current_effect_power;
			if (et >= data.time_left && data.current_rotation >= 256.0) {
				data.current_rotation = 0;
			}
		}
	}

	if (data.effect_mode != lcf::rpg::SavePicture::Effect_none
			&& data.effect_mode != lcf::rpg::SavePicture::Effect_maniac_fixed_angle) {
		data.current_effect_power = interpolate(data.current_effect_power, data.finish_effect_power);
	}

	// Update rotation
	if (data.effect_mode == lcf::rpg::SavePicture::Effect_rotation) {
		if (!RuntimePatches::PowerMode2003::ApplyPictureRotation(data)) {
			data.current_rotation += data.current_effect_power;
		}
	}

	// Update waver phase
	if (data.effect_mode == lcf::rpg::SavePicture::Effect_wave) {
		data.current_waver += 8;
	}

	// Update fixed angle
	if (data.effect_mode == lcf::rpg::SavePicture::Effect_maniac_fixed_angle) {
		data.current_rotation = interpolate(data.current_rotation, data.current_effect_power);
	}

	// RPG Maker 2k3 1.12: Animated spritesheets
	if (Player::IsRPG2k3ECommands()
			&& data.spritesheet_speed > 0
			&& data.frames > data.spritesheet_speed)
	{
		data.frames = 1;
		data.spritesheet_frame = data.spritesheet_frame + 1;

		if (data.spritesheet_frame >= data.spritesheet_rows * data.spritesheet_cols) {
			data.spritesheet_frame = 0;
			if (data.spritesheet_play_once && !data.name.empty()) {
				Erase();
			}
		}
	}
}

void Game_Pictures::Update(bool is_battle, bool prepare_pixels) {
	++frame_counter;
	for (auto& pic: pictures) {
		pic->Update(is_battle, prepare_pixels);
	}
}

Game_Pictures::ShowParams Game_Pictures::Picture::GetShowParams() const {
	Game_Pictures::ShowParams params;
	params.position_x = data.finish_x;
	params.position_y = data.finish_y;
	params.magnify_width = data.finish_magnify;
	params.magnify_height = data.maniac_finish_magnify_height;
	params.top_trans = data.finish_top_trans;
	params.bottom_trans = data.finish_bot_trans;
	params.red = data.finish_red;
	params.green = data.finish_green;
	params.blue = data.finish_blue;
	params.saturation = data.finish_sat;
	params.effect_mode = data.effect_mode;
	params.effect_power = data.finish_effect_power;
	params.fixed_angle = data.current_effect_power;
	params.maniac_style = static_cast<uint32_t>(data.finish_bot_trans);
	params.name = data.name;
	params.spritesheet_cols = data.spritesheet_cols;
	params.spritesheet_rows = data.spritesheet_rows;
	params.spritesheet_frame = data.spritesheet_frame;
	params.spritesheet_speed = data.spritesheet_speed;
	params.maniac_spritesheet_start = data.maniac_spritesheet_start;
	params.maniac_spritesheet_end = data.maniac_spritesheet_end;
	params.maniac_spritesheet_finish = data.maniac_spritesheet_finish;
	params.maniac_image_flags = data.maniac_image_flags;
	params.maniac_transparency_flags = data.maniac_transparency_flags;
	params.map_layer = data.map_layer;
	params.battle_layer = data.battle_layer;
	params.flags = static_cast<int32_t>(data.maniac_lifecycle_flags & ~127u);
	for (size_t i = 0; i < data.flags.flags.size(); ++i) {
		params.flags |= data.flags.flags[i] << i;
	}
	params.spritesheet_play_once = data.spritesheet_play_once;
	params.use_transparent_color = data.use_transparent_color;
	params.fixed_to_map = data.fixed_to_map;
	return params;
}

void Game_Pictures::Picture::SetNonEffectParams(const Params& params, bool set_positions) {
	if (set_positions) {
		data.finish_x = params.position_x;
		data.finish_y = params.position_y;
	}
	data.finish_magnify = params.magnify_width;
	data.maniac_finish_magnify_height = params.magnify_height;
	data.finish_top_trans = params.top_trans;
	if (!Player::IsPatchManiac()) data.finish_bot_trans = params.bottom_trans;
	data.finish_red = params.red;
	data.finish_green = params.green;
	data.finish_blue = params.blue;
	data.finish_sat = params.saturation;
}


int Game_Pictures::Picture::NumSpriteSheetFrames() const {
	return static_cast<int32_t>(static_cast<uint32_t>(data.spritesheet_cols) * static_cast<uint32_t>(data.spritesheet_rows));
}

void Game_Pictures::MovePicture(int src_id, int dst_id) {
	if (src_id == dst_id) {
		return;
	}

	// Delete the destination, then swap
	if (dst_id > 0) {
		auto& dst_pic = GetPicture(dst_id);
		dst_pic.Erase();
	}

	SwapPicture(src_id, dst_id);
}

void Game_Pictures::SwapPicture(int id1, int id2) {
	if (id1 == id2 || (id1 <= 0 && id2 <= 0)) {
		return;
	}

	auto max_id = std::max(id1, id2);
	GetPicture(max_id); // Preallocate to ensure references are stable

	Picture bad_pic{0}; // Sentinel when one of the pictures is invalid

	auto* src_pic = &bad_pic;
	auto* dst_pic = &bad_pic;

	if (id1 > 0) {
		src_pic = &GetPicture(id1);
	} else {
		bad_pic = Picture(id1);
	}

	if (id2 > 0) {
		dst_pic = &GetPicture(id2);
	} else {
		bad_pic = Picture(id2);
	}

	// Handle Window Data (String Pictures)
	if (src_pic->IsWindowAttached() || dst_pic->IsWindowAttached()) {
		Main_Data::game_windows->SwapWindow(id1, id2);
	}

	std::swap(src_pic->data.ID, dst_pic->data.ID);
	if (id2 <= 0) src_pic->sprite.reset();
	if (id1 <= 0) dst_pic->sprite.reset();

	// Cancel pending requests and restart them
	if (src_pic->IsRequestPending()) {
		RequestPictureSprite(*src_pic);
	}

	if (dst_pic->IsRequestPending()) {
		RequestPictureSprite(*dst_pic);
	}

	std::swap(*src_pic, *dst_pic);
	if (id1 > 0 && src_pic->sprite) src_pic->sprite->SetPictureId(id1);
	if (id2 > 0 && dst_pic->sprite) dst_pic->sprite->SetPictureId(id2);
}
