#include "game_netplay.h"
#include "cache.h"
#include "game_clock.h"
#include "game_commonevent.h"
#include "game_map.h"
#include "game_maniac_js.h"
#include "game_maniac_self_variables.h"
#include "game_pictures.h"
#include "game_player.h"
#include "game_screen.h"
#include "game_strings.h"
#include "game_switches.h"
#include "game_system.h"
#include "game_variables.h"
#include "input.h"
#include "main_data.h"
#include "maniac_picture_renderer.h"
#include "maniac_string_storage.h"
#include "netplay_rollback.h"
#include "netplay_party_commands.h"
#include "netplay_party_timeline.h"
#include "netplay_party_transport.h"
#include "netplay_v2_commands.h"
#include "netplay_legacy.h"
#include "player.h"
#include "scene_map.h"
#include "spriteset_map.h"
#include "rand.h"
#include "transition.h"

#include <lcf/rpg/save.h>
#include <lcf/lsd/reader.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <variant>
#include <type_traits>

#ifdef PLAYER_WEB
#include <emscripten.h>
#elif defined(_WIN32) && defined(HAVE_NLOHMANN_JSON)
#include "netplay_lan.h"
#endif

#if defined(PLAYER_WEB) || (defined(_WIN32) && defined(HAVE_NLOHMANN_JSON))
#define PLAYER_NETPLAY
#endif

namespace {

using Audio = std::variant<lcf::rpg::Music, lcf::rpg::Sound, int>;
constexpr int confirmed_signal_bit = 128;

struct Effects {
#ifdef PLAYER_WEB
	struct Round {
		std::array<int, 2> wins;
		uint32_t maniac_seed;
		std::string rng;
	};
	std::unique_ptr<Round> round;
#endif
#if defined(_WIN32) && defined(HAVE_NLOHMANN_JSON)
	std::array<int, 2> inputs{};
#endif
	std::vector<Audio> audio;
	std::map<int, int> samples;
	std::map<int, int> picture_retirements;
	bool input_signal = false;
	int motion = 0;
	bool picture_birth = false;
	bool stop = false;
	int party_result = 0;
	bool result = false;
	std::optional<std::array<int, 2>> score;
	std::string outcome;
	std::optional<uint32_t> checkpoint;
};

struct PictureContinuationUpdate {
	Game_Netplay::PictureContinuation action;
	int x;
	int y;
	int angle;
};

struct FrameContext {
	int index;
	int seat;
	std::array<int, 2> inputs;
	bool known;
	Effects& effects;
	bool& needs_confirmation;
	std::set<int>& captured_pictures;
	std::map<int, Game_Netplay::PictureView>& picture_transforms;
	std::map<int, int>& picture_births;
	const std::map<int, int>& presented_samples;
	const std::map<int, std::pair<int, int>>& drawn_pictures;
	std::map<int, PictureContinuationUpdate> continuations;
	Game_Netplay::PartyFrame* party = nullptr;
};

FrameContext* frame = nullptr;
Game_Netplay::V2::Dispatcher v2;
bool using_v2 = false;

#ifdef PLAYER_NETPLAY

bool checkpoint_worker = false;

#ifdef PLAYER_WEB
struct CheckpointBytes {
	std::string bytes;
	size_t offset = 0;

	template<class T>
	void Write(const T& value) {
		static_assert(std::is_trivially_copyable_v<T>);
		bytes.append(reinterpret_cast<const char*>(&value), sizeof(value));
	}
	template<class T>
	bool Read(T& value) {
		static_assert(std::is_trivially_copyable_v<T>);
		if (bytes.size() - offset < sizeof(value)) return false;
		std::memcpy(&value, bytes.data() + offset, sizeof(value));
		offset += sizeof(value);
		return true;
	}
	void WriteString(std::string_view value) {
		Write(static_cast<uint32_t>(value.size()));
		bytes.append(value);
	}
	bool ReadString(std::string& value) {
		uint32_t size;
		if (!Read(size) || size > bytes.size() - offset) return false;
		value.assign(bytes, offset, size);
		offset += size;
		return true;
	}
	template<class T>
	void WriteItems(const std::vector<T>& items) {
		Write(static_cast<uint32_t>(items.size()));
		for (const auto& item : items) Write(item);
	}
	template<class T>
	bool ReadItems(std::vector<T>& items, size_t limit) {
		uint32_t count;
		if (!Read(count) || count > limit || count > (bytes.size() - offset) / sizeof(T)) return false;
		items.resize(count);
		for (auto& item : items) if (!Read(item)) return false;
		return true;
	}
	template<class V>
	void WriteMap(const std::map<int, V>& values) {
		Write(static_cast<uint32_t>(values.size()));
		for (const auto& [key, value] : values) {
			Write(key);
			if constexpr (std::is_same_v<V, std::pair<int, int>>) { Write(value.first); Write(value.second); }
			else Write(value);
		}
	}
	template<class V>
	bool ReadMap(std::map<int, V>& values) {
		uint32_t count;
		if (!Read(count) || count > 100000) return false;
		for (uint32_t i = 0; i < count; ++i) {
			int key;
			V value;
			if (!Read(key)) return false;
			if constexpr (std::is_same_v<V, std::pair<int, int>>) {
				if (!Read(value.first) || !Read(value.second)) return false;
			} else if (!Read(value)) return false;
			values.emplace(key, value);
		}
		return true;
	}
};
#endif

bool HasVisibleLivePicture(int id) {
	const auto* live = Main_Data::game_pictures->GetPicturePtr(id);
	if (!live || !live->IsOnMap() || !live->sprite || !live->sprite->IsVisible() || !live->sprite->GetBitmap())
		return false;
	const bool separate_bottom = !Player::IsPatchManiac() && Player::IsRPG2k3() && !Player::IsRPG2k3E();
	return live->data.current_top_trans != 100 || (separate_bottom && live->data.current_bot_trans != 100);
}

std::pair<int, int> PicturePosition(const lcf::rpg::SavePicture& data, int shake_x, int shake_y) {
	int x = ManiacPicture::Nearest(data.current_x);
	int y = ManiacPicture::Nearest(data.current_y);
	if (data.flags.affected_by_shake) { x += shake_x; y += shake_y; }
	if (Player::game_config.fake_resolution.Get()) { x += Player::menu_offset_x; y += Player::menu_offset_y; }
	return {x, y};
}

struct MapWorld {
	MapWorld(int seat, int presentation_buffer) : seat(seat), presentation_buffer(presentation_buffer) {}

	struct ContinuedPicture {
		Sprite_Picture::NetplayPose pose;
		int birth;
	};
	struct Projection {
		int source;
		int x;
		int y;
		int shown_x;
		int shown_y;
	};

	// Layers are shared by all frames until a tile (including an autotile
	// neighbour) is written. The revision also catches uncheckpointed writes.
	struct Terrain {
		std::vector<short> lower, upper;
	};
	mutable std::shared_ptr<const Terrain> terrain;
	mutable uint64_t revision = 0;

	struct Snapshot {
		lcf::rpg::Save map;
		Game_Pictures::NetplaySnapshot pictures;
		std::vector<int32_t> raw_switches;
		Game_Strings::Strings_t strings;
		std::vector<lcf::DBString> string_zero;
		size_t string_size;
		Game_ManiacSelfVariables::Banks self_variables;
		std::set<int> captured_pictures;
		std::map<int, Game_Netplay::PictureView> picture_transforms;
		std::map<int, int> picture_births;
		std::map<int, ContinuedPicture> continued_pictures;
		Rand::RNG rng;
		uint32_t maniac_seed;
		int32_t variable_zero;
		bool need_refresh;
		Game_Player::PanSnapshot pan;
		std::shared_ptr<const Terrain> terrain;
		std::vector<Game_Screen::Particle> particles;
		std::string script;
	};

	struct Effects : ::Effects {
		std::vector<Sprite_Picture::NetplayPose> pictures;
		std::unique_ptr<Snapshot> terminal;
	};

	Snapshot Capture() const {
		auto& strings = *Main_Data::game_strings;
		if (!terrain || revision != Game_Map::TileRevision()) {
			terrain = std::make_shared<Terrain>(Terrain{Game_Map::GetMapDataDown(), Game_Map::GetMapDataUp()});
			revision = Game_Map::TileRevision();
		}
		Snapshot state{{}, Main_Data::game_pictures->CaptureNetplay(),
			Main_Data::game_switches->GetManiacRawSaveData(), strings.GetData(), strings.GetManiacZeroSaveData(),
			strings.GetManiacVectorSize(),
			Main_Data::game_maniac_self_variables ? Main_Data::game_maniac_self_variables->GetSaveData()
				: Game_ManiacSelfVariables::Banks{},
			captured_pictures, picture_transforms, picture_births, continued_pictures, Rand::GetRNG(),
			Main_Data::maniac_random_seed, Main_Data::game_variables->GetManiacRawSlot(0), Game_Map::GetNeedRefresh(),
			Main_Data::game_player->CapturePan(), terrain, Main_Data::game_screen->GetParticles(),
			Game_ManiacJs::CaptureNetplayState()};
		Game_Map::CaptureNetplay(state.map);
		state.map.screen = Main_Data::game_screen->GetSaveData();
		state.map.system.variables = Main_Data::game_variables->GetData();
		state.map.system.switches = Main_Data::game_switches->GetData();
		return state;
	}

	void Restore(Snapshot state) {
		Main_Data::game_variables->SetData(std::move(state.map.system.variables));
		*Main_Data::game_variables->GetManiacWritable(0) = state.variable_zero;
		Main_Data::game_switches->SetData(std::move(state.map.system.switches));
		Main_Data::game_switches->SetManiacRawSaveData(state.raw_switches);
		auto& strings = *Main_Data::game_strings;
		strings.SetData(std::move(state.strings));
		strings.EnsureSize(state.string_size);
		strings.SetManiacZeroSaveData(state.string_zero);
		if (!state.self_variables.empty() && !Main_Data::game_maniac_self_variables)
			Main_Data::game_maniac_self_variables = std::make_unique<Game_ManiacSelfVariables>();
		if (Main_Data::game_maniac_self_variables)
			Main_Data::game_maniac_self_variables->MutableBanks() = std::move(state.self_variables);
		captured_pictures = std::move(state.captured_pictures);
		picture_transforms = std::move(state.picture_transforms);
		picture_births = std::move(state.picture_births);
		continued_pictures = std::move(state.continued_pictures);
		Main_Data::game_screen->SetSaveData(std::move(state.map.screen));
		Main_Data::game_pictures->RestoreNetplay(std::move(state.pictures));
		Game_Map::RestoreNetplay(state.map);
		if (terrain != state.terrain || revision != Game_Map::TileRevision()) {
			terrain = std::move(state.terrain);
			Game_Map::GetMapDataDown() = terrain->lower;
			Game_Map::GetMapDataUp() = terrain->upper;
			revision = Game_Map::TileRevision();
			auto* scene = static_cast<Scene_Map*>(Scene::Find(Scene::Map).get());
			if (scene && scene->spriteset) scene->spriteset->RefreshTerrain();
		}
		Main_Data::game_screen->RestoreNetplayWeather(std::move(state.particles));
		Game_ManiacJs::RestoreNetplayState(std::move(state.script));
		Main_Data::game_player->RestorePan(state.pan);
		Game_Map::SetNeedRefresh(state.need_refresh);
		Rand::GetRNG() = state.rng;
		Main_Data::maniac_random_seed = state.maniac_seed;
	}

	std::optional<Sprite_Picture::NetplayPose> CapturePicture(int id) const {
		const auto* picture = Main_Data::game_pictures->GetPicturePtr(id);
		if (!picture || !picture->sprite || !picture->sprite->IsVisible() || !picture->IsOnMap() ||
				picture->bitmap_modified || (picture->IsWindowAttached() && (picture->data.maniac_image_flags >> 24) != 1)) {
			return {};
		}
		const auto& bitmap = picture->sprite->GetBitmap();
		if (!bitmap) return {};
		auto& screen = *Main_Data::game_screen;
		auto pixels = Player::IsPatchManiac()
			? ManiacPicture::DescribeFrame(*bitmap, picture->data, screen.GetSaveData(), picture->GetManiacImageChromakey())
			: std::nullopt;
		const auto view = picture_transforms.find(id);
		std::optional<Game_Netplay::PictureView> captured_view;
		if (view != picture_transforms.end() && view->second.per_pose) captured_view = view->second;
		const auto born = picture_births.find(id);
		return Sprite_Picture::NetplayPose{picture->data, bitmap, screen.GetTone(), screen.GetFlashColor(),
			screen.GetShakeOffsetX(), screen.GetShakeOffsetY(), pixels, false, captured_view,
			born == picture_births.end() ? -1 : born->second};
	}

	void RememberOpeningPictures() {
		for (int id = 1; id <= Main_Data::game_pictures->GetMaxPictureId(); ++id) {
			if (auto pose = CapturePicture(id)) opening_pictures.push_back(std::move(*pose));
		}
	}

	void PresentPicture(Sprite_Picture::NetplayPose pose) {
		const int id = pose.data.ID;
		auto& sprite = displayed[id];
		if (!sprite) sprite = std::make_unique<Sprite_Picture>(id);
		sprite->PresentNetplay(std::move(pose));
	}

	bool IsRetired(int id, int birth) const {
		const auto retired = presented_retirements.find(id);
		return retired != presented_retirements.end() && birth <= retired->second;
	}

	void PresentContinuations() {
		for (auto& item : displayed_continuations) item.second->SetVisible(false);
		if (stopping) return;
		for (const auto& [id, continuation] : continued_pictures) {
			if (IsRetired(id, continuation.birth) || HasVisibleLivePicture(id)) continue;
			const auto born = picture_births.find(id);
			if (born != picture_births.end() && born->second > continuation.birth) continue;
			auto pose = continuation.pose;
			auto& screen = *Main_Data::game_screen;
			pose.shake_x = screen.GetShakeOffsetX();
			pose.shake_y = screen.GetShakeOffsetY();
			pose.immediate_preview = true;
			auto& sprite = displayed_continuations[id];
			if (!sprite) sprite = std::make_unique<Sprite_Picture>(id);
			sprite->PresentNetplay(std::move(pose));
		}
	}

	void Project(size_t pending_count) {
		projections.clear();
		projection_pending = pending_count;
		Game_ManiacJs::RunNetplayProjection(seat, stopping);
	}

	bool Step(int index, const std::vector<int>& inputs, bool known, Effects& effects,
			bool& needs_confirmation, bool publishable, const std::vector<int>& actual) {
		Game_Netplay::PartyFrame current{inputs, actual, index, seat + 1, known,
			needs_confirmation, effects.input_signal, effects.stop, effects.party_result};
		return Step(index, std::array<int, 2>{}, known, effects, needs_confirmation, publishable, false, &current);
	}

	bool Step(int index, std::array<int, 2> inputs, bool known, Effects& effects, bool& needs_confirmation,
			bool publishable = true, bool fast_forward = false, Game_Netplay::PartyFrame* party = nullptr) {
		#if defined(_WIN32) && defined(HAVE_NLOHMANN_JSON)
		effects.inputs = inputs;
#endif
		FrameContext context{index, seat, inputs, known, effects, needs_confirmation,
			captured_pictures, picture_transforms, picture_births, presented_samples, drawn_pictures, {}, party};
		frame = &context;
		const bool complete = Game_Map::UpdateNetplay();
		frame = nullptr;
		if (!complete) return false;
#ifdef PLAYER_WEB
		// Capture at the end of the reset tick. Rollback discards predicted
		// effects, so only Publish may expose this state to the directory.
		if (effects.round) {
			std::ostringstream rng;
			rng << Rand::GetRNG();
			effects.round->rng = rng.str();
			effects.round->maniac_seed = Main_Data::maniac_random_seed;
		}
#endif
		if (needs_confirmation || effects.picture_birth || !effects.picture_retirements.empty() ||
				!effects.audio.empty() || effects.input_signal || effects.result || effects.stop) {
			effects.motion = 0;
		}
		for (const auto& [id, update] : context.continuations) {
			switch (update.action) {
			case Game_Netplay::PictureContinuation::Capture:
				if (auto pose = CapturePicture(id)) {
					const auto birth = picture_births.find(id);
					continued_pictures.insert_or_assign(id, ContinuedPicture{std::move(*pose),
						birth == picture_births.end() ? index : birth->second});
				}
				break;
			case Game_Netplay::PictureContinuation::Move:
				if (auto picture = continued_pictures.find(id); picture != continued_pictures.end()) {
					auto& data = picture->second.pose.data;
					data.current_x = update.x;
					data.current_y = update.y;
					data.current_rotation = update.angle;
				}
				break;
			case Game_Netplay::PictureContinuation::Remove:
				continued_pictures.erase(id);
				break;
			}
		}
		if (!publishable) return true;
		if (effects.stop) effects.terminal = std::make_unique<Snapshot>(Capture());
		if (checkpoint_worker) return true;
		if (fast_forward && !effects.stop) {
			opening_pictures.clear();
			return true;
		}
		for (auto& pose : opening_pictures) {
			if (captured_pictures.count(pose.data.ID)) PresentPicture(std::move(pose));
		}
		opening_pictures.clear();
		for (int id : captured_pictures) {
			if (auto pose = CapturePicture(id)) effects.pictures.push_back(std::move(*pose));
		}
		return true;
	}

	bool Publish(int index, Effects effects, bool record = true) {
		if (party_mode) {
			// A predicted stop must never send a terminal report.
			if (effects.stop) NetplayParty::Finish(index, effects.party_result);
			record = false;
		}
#ifdef PLAYER_WEB
		if (record && effects.round) {
			const auto& round = *effects.round;
			EM_ASM({
				Module.netplay?.watchRound?.($0, $1, $2, $3, UTF8ToString($4));
			}, index + 1, round.wins[0], round.wins[1], round.maniac_seed, round.rng.c_str());
		}
		if (record && effects.checkpoint) {
			EM_ASM({ Module.netplay?.recordCheckpoint?.($0, $1 >>> 0); }, index, *effects.checkpoint);
		} else if (!checkpoint_worker && effects.checkpoint) {
			EM_ASM({
				Module.netplay?.watchCheckpoint?.($0, $1 >>> 0);
				Module.observeInputCheckpoint?.($0, $1 >>> 0);
			}, index, *effects.checkpoint);
		}
		if (record && effects.stop) {
			const auto score = effects.score.value_or(std::array<int, 2>{-1, -1});
			EM_ASM({ Module.netplay?.recordTerminal?.($0, $1, $2, UTF8ToString($3)); }, index, score[0], score[1], effects.outcome.c_str());
		}
#else
		if (record) {
			NetplayLan::RecordFrame(index, effects.inputs);
			if (effects.stop) NetplayLan::Terminal(index, effects.score.value_or(std::array<int, 2>{-1, -1}), effects.outcome);
		}
#endif
		stopping = effects.stop;
		if (stopping) PresentContinuations();
		pending_signal |= effects.input_signal;
		pending.push_back(std::move(effects));
		return stopping;
	}

	// Pace only live matches whose project marks interchangeable poses.
	// Retain a short high-water mark of the actual confirmation delay:
	// repeated jitter keeps its cushion, an isolated gap eventually expires.
	void Pace(int next, int confirmed) {
		if (stopping) return;
		const int delay = next - confirmed;
		while (!peaks.empty() && peaks.front().first <= next - 240) peaks.pop_front();
		while (!peaks.empty() && peaks.back().second <= delay) peaks.pop_back();
		peaks.emplace_back(next, delay);
		const int reserve = std::max(presentation_buffer, peaks.front().second + 2 - delay);
		const int extra = static_cast<int>(pending.size()) - 1 - reserve;
		if (!motion || next < next_catchup || extra <= 0 ||
				pending[0].motion != motion || pending[1].motion != motion) return;
		// Publish already processed the inputs, checks and recording. Only
		// coalesce the visual sample, never a sound or a picture lifetime.
		const auto& first = pending[0].pictures;
		const auto& second = pending[1].pictures;
		if (first.size() != second.size()) return;
		for (size_t i = 0; i < first.size(); ++i) {
			const auto& a = first[i];
			const auto& b = second[i];
			if (a.data.ID != b.data.ID || a.birth != b.birth || a.bitmap != b.bitmap ||
					a.data.current_top_trans != b.data.current_top_trans) return;
		}
		pending.pop_front();
		if (preview > 0) --preview;
		// Spend a large surplus during safe runs, taper off near the target.
		next_catchup = next + (extra >= 16 ? 3 : extra >= 6 ? 6 : 12);
	}

	// Bridge a short starvation with position offsets only. The game still
	// reads the last confirmed samples, and the predicted frame never owns
	// a sprite, a birth, a sound or a result.
	template<class Timeline>
	void PreviewMotion(const Timeline& timeline) {
		if (motion != 1 || stopping) {
			preview = 0;
			return;
		}
		if (advanced && !preview) return;
		const int depth = std::min(2, preview + (advanced ? 0 : 1));
		preview = 0;
		const Effects* pose = nullptr;
		for (int i = 0; i < depth; ++i) {
			const int offset = i - static_cast<int>(pending.size());
			const auto* step = offset < 0 ? &pending[i] : timeline.Preview(offset);
			if (!step || step->motion != 1) break;
			pose = step;
			++preview;
		}
		if (!pose) return;
		for (const auto& next : pose->pictures) {
			const int id = next.data.ID;
			if (projections.count(id)) continue;
			const auto sprite = displayed.find(id);
			if (sprite == displayed.end() || !sprite->second->IsVisible()) continue;
			const auto& current = *sprite->second->GetNetplayPose();
			if (next.birth != current.birth || next.bitmap != current.bitmap ||
					current.data.current_top_trans == 100 || next.data.current_top_trans == 100) continue;
			const int dx = ManiacPicture::Nearest(next.data.current_x) - ManiacPicture::Nearest(current.data.current_x);
			const int dy = ManiacPicture::Nearest(next.data.current_y) - ManiacPicture::Nearest(current.data.current_y);
			if ((!dx && !dy) || std::abs(dx) > 12 * preview || std::abs(dy) > 12 * preview) continue;
			const auto view = Game_Netplay::PictureTransform(id, next.captured_view ? &*next.captured_view : nullptr);
			projections.emplace(id, Projection{0, view.offset_x, view.offset_y,
				view.confirmed_offset_x + dx, view.confirmed_offset_y + dy});
		}
	}

	bool Present(bool sound_effects = true, bool record = true) {
		advanced = false;
		if (pending.empty()) {
			presentation_playing = false;
			return false;
		}
		if (!presentation_playing && !stopping && pending.size() < static_cast<size_t>(presentation_buffer)) return false;
		presentation_playing = true;
		auto effects = std::move(pending.front());
		pending.pop_front();
		advanced = true;
		motion = effects.motion;
		presented_samples = std::move(effects.samples);
		for (const auto& [id, birth] : effects.picture_retirements)
			presented_retirements.insert_or_assign(id, birth);
		if (!checkpoint_worker) {
			for (auto& item : displayed) item.second->SetVisible(false);
			for (auto& pose : effects.pictures) PresentPicture(std::move(pose));
		}
		auto& system = *Main_Data::game_system;
		for (const auto& effect : effects.audio) {
			if (auto* music = std::get_if<lcf::rpg::Music>(&effect)) system.BgmPlay(*music);
			else if (auto* sound = std::get_if<lcf::rpg::Sound>(&effect)) {
				if (sound_effects) system.SePlay(*sound, true);
			}
			else system.BgmFade(std::get<int>(effect));
		}
		if (effects.terminal) Restore(std::move(*effects.terminal));
#ifdef PLAYER_WEB
		if (!party_mode && record && effects.result) {
			EM_ASM({ Module.netplay?.recordResult?.(); });
		}
#endif
		return effects.stop;
	}

	void RestartPresentation() {
		pending.clear();
		displayed.clear();
		displayed_continuations.clear();
		presented_samples.clear();
		presented_retirements.clear();
		drawn_pictures.clear();
		projections.clear();
		stopping = false;
		pending_signal = false;
		presentation_playing = false;
	}

	std::set<int> captured_pictures;
	std::map<int, Game_Netplay::PictureView> picture_transforms;
	std::map<int, int> picture_births;
	std::map<int, ContinuedPicture> continued_pictures;
	std::map<int, int> presented_retirements;
	std::map<int, int> presented_samples;
	std::map<int, std::pair<int, int>> drawn_pictures;
	std::map<int, int> immediate_draws;
	std::map<int, std::unique_ptr<Sprite_Picture>> displayed;
	std::map<int, std::unique_ptr<Sprite_Picture>> displayed_continuations;
	std::map<int, Projection> projections;
	std::deque<Effects> pending;
	std::vector<Sprite_Picture::NetplayPose> opening_pictures;
	bool party_mode = false;
	bool stopping = false;
	bool pending_signal = false;
	const int seat;
	const int presentation_buffer;
	bool presentation_playing = false;
	int motion = 0;
	bool advanced = false;
	int preview = 0;
	int next_catchup = 0;
	std::deque<std::pair<int, int>> peaks;
	size_t projection_pending = 0;
};

struct Match {
	struct InputStream {
		bool live = false;
		struct Checkpoint {
			MapWorld::Snapshot state;
			std::vector<Sprite_Picture::NetplayPose> opening;
			std::map<int, int> samples;
			std::map<int, int> retirements;
			std::map<int, std::pair<int, int>> drawn;
			std::map<int, int> immediate_draws;
			lcf::rpg::Music music;
			bool music_stopping;
		};

		static Checkpoint Capture(const MapWorld& world, const lcf::rpg::Music& music, bool music_stopping) {
			return {world.Capture(), world.opening_pictures, world.presented_samples,
				world.presented_retirements, world.drawn_pictures, world.immediate_draws,
				music, music_stopping};
		}

		void SaveCheckpoint(const MapWorld& world, int index, const lcf::rpg::Music& music, bool music_stopping) {
			if (index % interval != 0 || checkpoints.count(index)) return;
			checkpoints.emplace(index, Capture(world, music, music_stopping));
			if (checkpoints.size() <= 48) return;
			// Thin older and newer checkpoints evenly, keeping frame zero.
			interval *= 2;
			for (auto it = checkpoints.begin(); it != checkpoints.end();) {
				if (it->first % interval) it = checkpoints.erase(it);
				else ++it;
			}
		}

		static void RestoreWorld(MapWorld& world, Checkpoint checkpoint) {
			world.Restore(std::move(checkpoint.state));
			world.opening_pictures = std::move(checkpoint.opening);
			world.presented_samples = std::move(checkpoint.samples);
			world.presented_retirements = std::move(checkpoint.retirements);
			world.drawn_pictures = std::move(checkpoint.drawn);
			world.immediate_draws = std::move(checkpoint.immediate_draws);
		}

#ifdef PLAYER_WEB
		static CheckpointBytes Encode(Checkpoint checkpoint) {
			auto& state = checkpoint.state;
			auto& save = state.map;
			save.system.current_music = checkpoint.music;
			save.system.music_stopping = checkpoint.music_stopping;
			auto& extra = save.easyrpg_data;
			extra.maniac_global_switch_raw = std::move(state.raw_switches);
			extra.maniac_global_variable_zero = state.variable_zero;
			extra.maniac_random_seed = state.maniac_seed;
			for (auto& bank : state.self_variables) {
				bank.string_vector_size = static_cast<int32_t>(bank.strings.size());
				bank.string_raw_bytes = ManiacStringStorage::Encode(bank.strings);
			}
			extra.maniac_self_variable_banks = std::move(state.self_variables);
			for (const auto& entry : state.pictures.entries) {
				save.pictures.push_back(entry.data);
				save.pictures.back().ID = save.pictures.size();
			}
			for (const auto& [id, continuation] : state.continued_pictures) {
				save.pictures.push_back(continuation.pose.data);
				save.pictures.back().ID = save.pictures.size();
			}
			std::ostringstream lsd, rng;
			lcf::LSD_Reader::Save(lsd, save, lcf::EngineVersion::e2k3, "UTF-8");
			rng << state.rng;
			CheckpointBytes out;
			out.WriteString(lsd.str());
			out.WriteString(rng.str());
			out.Write(state.need_refresh);
			out.Write(state.pan);
			out.WriteItems(state.terrain->lower);
			out.WriteItems(state.terrain->upper);
			out.WriteItems(state.particles);
			out.WriteString(state.script);
			out.Write(state.pictures.frame_counter);
			out.Write(static_cast<uint32_t>(state.string_size));
			out.Write(static_cast<uint32_t>(state.strings.size()));
			for (const auto& [id, value] : state.strings) { out.Write(id); out.WriteString(value); }
			out.Write(!state.string_zero.empty());
			if (!state.string_zero.empty()) out.WriteString(state.string_zero.front());
			out.Write(static_cast<uint32_t>(state.captured_pictures.size()));
			for (int id : state.captured_pictures) out.Write(id);
			out.WriteMap(state.picture_transforms);
			out.WriteMap(state.picture_births);
			out.WriteMap(checkpoint.samples);
			out.WriteMap(checkpoint.retirements);
			out.WriteMap(checkpoint.drawn);
			out.WriteMap(checkpoint.immediate_draws);
			const auto picture = [&](const lcf::rpg::SavePicture& data, const BitmapRef& bitmap, bool chromakey) {
				out.Write(bool(bitmap));
				if (!bitmap) return;
				const bool from_cache = !data.name.empty() && bitmap == Cache::Picture(data.name, chromakey);
				out.Write(from_cache);
				if (!from_cache) {
					std::ostringstream png;
					bitmap->WritePNG(png, true);
					out.WriteString(png.str());
				}
			};
			out.Write(static_cast<uint32_t>(state.pictures.entries.size()));
			for (const auto& entry : state.pictures.entries) {
				out.Write(entry.data.ID);
				out.Write(entry.chromakey.has_value() ? (*entry.chromakey ? 1 : 0) : -1);
				out.Write(entry.origin);
				out.Write(entry.position_scaled);
				out.Write(entry.needs_update);
				out.Write(entry.visible);
				picture(entry.data, entry.bitmap, entry.chromakey.value_or(entry.data.use_transparent_color));
			}
			for (const auto& [id, continuation] : state.continued_pictures) {
				const auto& pose = continuation.pose;
				out.Write(id); out.Write(continuation.birth);
				out.Write(pose.tone); out.Write(pose.flash);
				out.Write(pose.shake_x); out.Write(pose.shake_y); out.Write(pose.birth);
				out.Write(pose.maniac_pixels.has_value());
				if (pose.maniac_pixels) out.Write(*pose.maniac_pixels);
				out.Write(pose.captured_view.has_value());
				if (pose.captured_view) out.Write(*pose.captured_view);
				picture(pose.data, pose.bitmap, pose.data.use_transparent_color);
			}
			return out;
		}

		static std::optional<Checkpoint> Decode(CheckpointBytes in) {
			Checkpoint checkpoint{};
			auto& state = checkpoint.state;
			std::string lsd, rng;
			uint32_t count, size;
			auto terrain = std::make_shared<MapWorld::Terrain>();
			const size_t cells = Game_Map::GetMapDataDown().size();
			if (!in.ReadString(lsd) || !in.ReadString(rng) || !in.Read(state.need_refresh) || !in.Read(state.pan) ||
					!in.ReadItems(terrain->lower, cells) || terrain->lower.size() != cells ||
					!in.ReadItems(terrain->upper, cells) || terrain->upper.size() != cells ||
					!in.ReadItems(state.particles, 4096) || !in.ReadString(state.script) ||
					!in.Read(state.pictures.frame_counter) || !in.Read(size) || !in.Read(count) || count > 100000) return {};
			state.terrain = std::move(terrain);
			std::istringstream save_input(lsd), rng_input(rng);
			auto save = lcf::LSD_Reader::Load(save_input, "UTF-8", true);
			if (!save || !(rng_input >> state.rng)) return {};
			state.string_size = size;
			for (uint32_t i = 0; i < count; ++i) {
				int id;
				std::string value;
				if (!in.Read(id) || !in.ReadString(value)) return {};
				state.strings.emplace(id, std::move(value));
			}
			bool present;
			if (!in.Read(present)) return {};
			if (present) {
				std::string value;
				if (!in.ReadString(value)) return {};
				state.string_zero.emplace_back(value);
			}
			if (!in.Read(count) || count > 100000) return {};
			for (uint32_t i = 0; i < count; ++i) {
				int id;
				if (!in.Read(id)) return {};
				state.captured_pictures.insert(id);
			}
			if (!in.ReadMap(state.picture_transforms) || !in.ReadMap(state.picture_births) ||
					!in.ReadMap(checkpoint.samples) || !in.ReadMap(checkpoint.retirements) ||
					!in.ReadMap(checkpoint.drawn) || !in.ReadMap(checkpoint.immediate_draws)) return {};
			const auto picture = [&](const lcf::rpg::SavePicture& data, BitmapRef& bitmap, bool chromakey) {
				bool has_bitmap, from_cache;
				if (!in.Read(has_bitmap)) return false;
				if (!has_bitmap) return true;
				if (!in.Read(from_cache)) return false;
				if (from_cache) bitmap = Cache::Picture(data.name, chromakey);
				else {
					std::string png;
					if (!in.ReadString(png) || png.empty()) return false;
					bitmap = Bitmap::Create(reinterpret_cast<const uint8_t*>(png.data()), png.size());
				}
				return bool(bitmap);
			};
			if (!in.Read(count) || count > save->pictures.size()) return {};
			for (uint32_t i = 0; i < count; ++i) {
				auto& entry = state.pictures.entries.emplace_back();
				entry.data = std::move(save->pictures[i]);
				int chromakey;
				if (!in.Read(entry.data.ID) || !in.Read(chromakey) || !in.Read(entry.origin) || !in.Read(entry.position_scaled) ||
						!in.Read(entry.needs_update) || !in.Read(entry.visible)) return {};
				if (chromakey >= 0) entry.chromakey = chromakey != 0;
				if (!picture(entry.data, entry.bitmap, entry.chromakey.value_or(entry.data.use_transparent_color))) return {};
			}
			for (size_t i = count; i < save->pictures.size(); ++i) {
				int id;
				MapWorld::ContinuedPicture continuation{};
				auto& pose = continuation.pose;
				pose.data = std::move(save->pictures[i]);
				if (!in.Read(id) || !in.Read(continuation.birth) || !in.Read(pose.tone) || !in.Read(pose.flash) ||
						!in.Read(pose.shake_x) || !in.Read(pose.shake_y) || !in.Read(pose.birth) || !in.Read(present)) return {};
				if (present && !in.Read(pose.maniac_pixels.emplace())) return {};
				if (!in.Read(present)) return {};
				if (present && !in.Read(pose.captured_view.emplace())) return {};
				pose.data.ID = id;
				if (!picture(pose.data, pose.bitmap, pose.data.use_transparent_color)) return {};
				state.continued_pictures.emplace(id, std::move(continuation));
			}
			auto& extra = save->easyrpg_data;
			state.raw_switches = std::move(extra.maniac_global_switch_raw);
			state.variable_zero = extra.maniac_global_variable_zero;
			state.maniac_seed = extra.maniac_random_seed;
			Game_ManiacSelfVariables banks;
			if (!banks.SetSaveData(std::move(extra.maniac_self_variable_banks))) return {};
			state.self_variables = std::move(banks.MutableBanks());
			checkpoint.music = save->system.current_music;
			checkpoint.music_stopping = save->system.music_stopping;
			save->pictures.clear();
			state.map = std::move(*save);
			return checkpoint;
		}

#endif

		void RestoreCheckpoint(MapWorld& world, int frame) {
			const auto& checkpoint = checkpoints.at(frame);
			world.RestartPresentation();
			RestoreWorld(world, checkpoint);
			auto& system = *Main_Data::game_system;
			if (checkpoint.music_stopping) system.BgmStop();
			else system.BgmPlay(checkpoint.music);
			next = frame;
			stopped = false;
		}

#ifdef PLAYER_WEB
		void PublishWorkerCheckpoint(const MapWorld& world) {
			const auto& system = Main_Data::game_system->GetSaveData();
			auto encoded = Encode(Capture(world, system.current_music, system.music_stopping));
			EM_ASM({ Module.replayCheckpoint?.($0, HEAPU8.slice($1, $1 + $2)); },
				next, encoded.bytes.data(), encoded.bytes.size());
		}

		bool RestoreWorkerCheckpoint(MapWorld& world, int index, int minimum) {
			const int candidate = EM_ASM_INT({ return Module.findReplayCheckpoint?.($0, $1) ?? -1; }, index, minimum);
			if (candidate < 0) return false;
			const auto length = EM_ASM_INT({ return Module.replayCheckpointSize?.($0) ?? 0; }, candidate);
			if (length <= 0 || length > 16 * 1024 * 1024) return false;
			CheckpointBytes encoded{std::string(length, '\0')};
			EM_ASM({ Module.copyReplayCheckpoint($0, $1); }, candidate, encoded.bytes.data());
			auto checkpoint = Decode(std::move(encoded));
			if (!checkpoint) return false;
			checkpoints.insert_or_assign(candidate, std::move(*checkpoint));
			RestoreCheckpoint(world, candidate);
			return true;
		}
#else
		bool RestoreWorkerCheckpoint(MapWorld&, int, int) { return false; }
#endif

		std::map<int, Checkpoint> checkpoints;
		int interval = 60;
		int next = 0;
		bool stopped = false;
		std::optional<std::pair<Rand::RNG, uint32_t>> initial_rng;
	};
	Match(int id, int seed, int seat, bool continue_rng, int presentation_buffer)
		: id(id), seed(seed), seat(seat), map_id(Game_Map::GetMapId()), continue_rng(continue_rng),
		  world(seat, presentation_buffer), timeline(world, seat) {}

	~Match() {
#ifdef PLAYER_WEB
		if (!input_stream && !party) EM_ASM({ Module.netplay?.endMatch?.('match_end'); });
#endif
	}

	int id;
	int seed;
	int seat;
	int map_id;
	bool continue_rng;
	bool announced = false;
	bool peer_ready = false;
	bool started = false;
	bool terminal_presentation_pending = false;
	bool stall_exit = false;
	int peer_ahead_ticks = 0;
	std::string session;
	NetplayLegacy::Start legacy;
	std::optional<InputStream> input_stream;
#ifdef PLAYER_WEB
	// Only completed calls hand back command lists. The executing frames
	// and rollback snapshots always own their commands, even on recursion.
	std::map<int, std::vector<lcf::rpg::EventCommand>> reusable_common_commands;
	int last_buttons = 0;
	int changed_input_frame = 0;
#endif
	MapWorld world;
	Game_Netplay::Rollback<MapWorld> timeline;
	std::optional<Game_Netplay::PartyTimeline<MapWorld>> party;
	std::unique_ptr<MapWorld::Snapshot> party_initial;
	int neutral_prefix = 0;

	int VisibleFrame() const { return party ? party->VisibleFrame() : timeline.VisibleFrame(); }
};

std::unique_ptr<Match> match;
int prepare_map = 0;
int prepare_fade = 0;
bool prepare_local = false;
std::optional<uint32_t> prepare_seed;
std::map<int, Game_Netplay::PictureView> prepare_picture_transforms;
Game_Netplay::TransferFade transfer_fade;

void ClearPreparation() {
	prepare_map = 0;
	prepare_local = false;
	prepare_seed.reset();
	prepare_picture_transforms.clear();
}

void SeedRng(uint32_t seed) {
	Main_Data::maniac_random_seed = seed;
	Rand::GetRNG().seed(seed);
}

int Buttons(bool signal) {
	return (Input::IsPressed(Input::LEFT) ? 1 : 0) |
		(Input::IsPressed(Input::RIGHT) ? 2 : 0) |
		(Input::IsPressed(Input::UP) ? 4 : 0) |
		(Input::IsPressed(Input::DOWN) ? 8 : 0) |
		(Input::IsPressed(Input::DECISION) ? 16 : 0) |
		(Input::IsPressed(Input::CANCEL) ? 32 : 0) |
		(Input::IsPressed(Input::SHIFT) ? 64 : 0) |
		(signal ? confirmed_signal_bit : 0);
}

int ReadTransportState() {
#ifdef PLAYER_WEB
	return EM_ASM_INT({ return Module.netplay?.state() ?? 0; });
#else
	return NetplayLan::State();
#endif
}

struct PartyPort {
	static constexpr auto Get = NetplayParty::Get;
	static constexpr auto Ready = NetplayParty::Ready;
	static constexpr auto IsReady = NetplayParty::IsReady;
	static constexpr auto Reset = NetplayParty::Reset;
	static constexpr auto Send = NetplayParty::Send;
	static constexpr auto Receive = NetplayParty::Receive;
	static constexpr auto Zone = NetplayParty::Zone;
	static constexpr auto Pose = NetplayParty::Pose;
	static constexpr auto Position = NetplayParty::Position;
	static constexpr auto CompareExchange = NetplayParty::CompareExchange;
	static constexpr auto Shared = NetplayParty::Shared;
	static constexpr auto Hybrid = NetplayParty::Hybrid;
	static constexpr auto Extension = NetplayParty::Extension;
	static constexpr auto Inspect = NetplayParty::Inspect;

	void Close() {
		if (match && match->party) match.reset();
		NetplayParty::Close();
		Player::game_config.netplay_party_active = false;
	}

	void Open(int room, int kind, int mode, int minimum, int maximum, int role, int rules) {
		if (!match && ReadTransportState() <= 0 && Get("available")) {
			NetplayParty::Open(room, kind, mode, minimum, maximum, role, rules);
			Player::game_config.netplay_party_active = true;
		}
	}

	bool Launch() {
		if (Get("phase") != 2 || !Get("host") || Get("mode") == 2) return false;
		NetplayParty::Launch();
		return true;
	}

	bool Begin(bool v2_loaded = false) {
		const int phase = Get("phase");
		if (match || (phase != 3 && !(v2_loaded && phase == 4))) return false;
		const int count = Get("count"), seat = Get("self") - 1;
		const int id = Get("match"), seed = Get("seed"), mode = Get("mode");
		if (count < 1 || seat < -1 || seat >= count || id <= 0 || seed <= 0 ||
				mode < 0 || mode > 1 || (seat < 0) != (Get("role") != 0)) return false;
		ClearPreparation();
		match = std::make_unique<Match>(id, seed, seat, false, 1);
		match->world.party_mode = true;
		const int window = v2_loaded && mode == 1 ? std::clamp(Get("window"), 1, 8) : 60;
		const int delay = v2_loaded && mode == 0 && seat >= 0 ? std::clamp(Get("delay"), 0, 8) : 0;
		match->party.emplace(match->world, seat, count, mode == 1, window, v2_loaded ? delay + 1 : 3);
		if (!v2_loaded) NetplayParty::Loaded(match->map_id);
		// Seed exactly the negotiated number of neutral frames. The first
		// real sample is then sent at index 'delay' on the first live tick.
		match->neutral_prefix = delay;
		return true;
	}
};

void AbortParty(bool disconnect) {
	// Never return to the regular event interpreter on a speculative branch.
	if (match->party_initial) match->world.Restore(std::move(*match->party_initial));
	match.reset();
	if (disconnect) NetplayParty::Abort(8);
}

void UpdateParty() {
	const int phase = NetplayParty::Get("phase");
	if (phase == 3 && NetplayParty::Get("match") == match->id) return;
	if (phase != 4 || NetplayParty::Get("match") != match->id) {
		AbortParty(false);
		return;
	}
	if (!match->started) {
		match->party_initial = std::make_unique<MapWorld::Snapshot>(match->world.Capture());
		SeedRng(static_cast<uint32_t>(match->seed));
		match->started = true;
	}
	auto& timeline = *match->party;
	auto& world = match->world;
	std::array<int, 3> packet;
	// Bound work per tick even when a late viewer has many buffered rows.
	for (int received = 0; received < 4096 &&
			NetplayParty::TakeFrame(timeline.ConfirmedFrame() + 120, packet); ++received) {
		// Negative seat numbers are local-only, unauthoritative RTC hints.
		if (packet[0] < 0) {
			timeline.Hint(-1 - packet[0], packet[1], packet[2]);
			continue;
		}
		if (packet[0] < 1 || !timeline.Receive(packet[0] - 1, packet[1], packet[2])) {
			AbortParty(true);
			return;
		}
	}
	if (match->seat >= 0 && !NetplayParty::Get("recovering")) {
		while (match->neutral_prefix > 0) {
			const auto prefix = timeline.QueueLocal(0);
			if (!prefix) { AbortParty(true); return; }
			NetplayParty::Input(*prefix, 0);
			--match->neutral_prefix;
		}
		const int keys = Buttons(world.pending_signal);
		if (auto index = timeline.QueueLocal(keys)) {
			world.pending_signal = false;
#ifdef PLAYER_WEB
			const int buttons = keys & (confirmed_signal_bit - 1);
			if (buttons != match->last_buttons && !match->changed_input_frame)
				match->changed_input_frame = *index + 1;
			match->last_buttons = buttons;
#endif
			NetplayParty::Input(*index, keys);
		}
	}
	world.Pace(timeline.VisibleFrame() + 1, timeline.ConfirmedFrame());
	world.Present(true, false);
	if (!timeline.Update(Game_Clock::GetFrame())) {
		AbortParty(true);
		return;
	}
	// Catch up live viewers only. A replay plays at its original rate.
	if (match->seat < 0 && NetplayParty::Get("role") == 1) {
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(5);
		for (int n = 0; n < 4 && !world.stopping &&
				timeline.ReceivedFrame() - timeline.VisibleFrame() > 8 &&
				std::chrono::steady_clock::now() < deadline; ++n) {
			world.Present(false, false);
			if (!timeline.Update(Game_Clock::GetFrame())) {
				AbortParty(true);
				return;
			}
		}
	}
	if (match->seat < 0 && !world.stopping) {
		const int end = NetplayParty::Get("endFrame");
		if (end >= 0 && timeline.ConfirmedFrame() >= end) {
			AbortParty(true);
			return;
		}
	}
	world.PreviewMotion(timeline);
	world.PresentContinuations();
}
#endif

}

void Game_Netplay::SetOutcome(std::string outcome) {
	if (frame) frame->effects.outcome = std::move(outcome);
}

namespace Game_Netplay::V2 {
namespace {
struct Port {
	bool Run(const Signature& sig, const Values& in, int count, int map, int id, Values& out) {
#ifdef PLAYER_NETPLAY
		if (sig.name.substr(0, 8) != "sys has " && !using_v2 &&
				(Player::game_config.netplay_party_active || match || ReadTransportState() > 0)) {
			if (sig.kind == Kind::Wait) out[0] = -6;
			return true;
		}
		if (sig.name == "match loaded" && (match || NetplayParty::Get("phase") != 3)) {
			out[0] = -6;
			return true;
		}
		return NetplayParty::V2::Run(sig.name, in, count, map, id, out);
#else
		(void)in; (void)count; (void)map; (void)id;
		if (sig.kind == Kind::Wait) out[0] = -3;
		return true;
#endif
	}

	bool Poll(int id, Values& out) {
#ifdef PLAYER_NETPLAY
		return NetplayParty::V2::Poll(id, out);
#else
		(void)id;
		out[0] = -3;
		return true;
#endif
	}

	void Drop(int id) {
#ifdef PLAYER_NETPLAY
		NetplayParty::V2::Drop(id);
#else
		(void)id;
#endif
	}

	bool Begin(int map) {
#ifdef PLAYER_NETPLAY
		return Game_Map::GetMapId() == map && PartyPort{}.Begin(true);
#else
		(void)map;
		return false;
#endif
	}

	void Sync() {
#ifdef PLAYER_NETPLAY
		const bool active = (using_v2 && match && match->party) || v2.Busy() || NetplayParty::V2::Active();
		if (using_v2 || active) Player::game_config.netplay_party_active = active;
		using_v2 = active;
#endif
	}
};

void Write(int id, int value) {
	auto& vars = *Main_Data::game_variables;
	if (vars.IsValid(id) && vars.Get(id) != value) {
		vars.Set(id, value);
		Game_Map::SetNeedRefreshForVarChange(id);
	}
}
}

bool IsCommand(std::string_view comment) { return Recognized(comment); }

bool Execute(Event& event, std::string_view comment) {
	auto& vars = *Main_Data::game_variables;
	Call call;
	if (!Parse(comment, [&](int id) { return vars.IsValid(id); }, call)) {
		event.fault = -5;
		return false;
	}
	Port port;
	const bool ok = v2.Run(event, call, vars, Write, port, Game_Map::GetMapId(),
		frame && using_v2 ? frame->party : nullptr, frame != nullptr);
	if (call.sig->kind == Kind::Wait && !frame) port.Sync();
	return ok;
}

bool Resume(Event& event) {
	if (frame) return false;
	Port port;
	if (!v2.Resume(event, port, Write)) return false;
	port.Sync();
	return true;
}

void Cancel(Event& event) {
	if (event.pending || event.uncertain) {
		Port port;
		v2.Cancel(event, port);
		port.Sync();
	} else event.fault = 0;
}

void Pump() {
#ifdef PLAYER_NETPLAY
	if (using_v2) NetplayParty::V2::Pump();
#endif
}
}

void Game_Netplay::Command(std::string_view comment) {
	// Never pass a new-format session through the legacy transport, including
	// the legacy global close instruction. Shutdown uses Close() directly.
	if (using_v2 && !frame) V2::Port{}.Sync();
	if (using_v2) return;
	std::istringstream args{std::string(comment)};
	std::string prefix, command;
	args >> prefix >> command;
	if (command == "party") {
#ifdef PLAYER_NETPLAY
		if ((frame && !frame->party) || (match && !match->party)) return;
		auto& vars = *Main_Data::game_variables;
		PartyPort port;
		PartyCommand(args, vars, [&](int id, int value) {
			if (vars.Get(id) != value) {
				vars.Set(id, value);
				Game_Map::SetNeedRefreshForVarChange(id);
			}
		}, port, frame ? frame->party : nullptr);
#else
		std::string operation;
		int target;
		if (args >> operation >> target && operation == "capabilities" &&
				Main_Data::game_variables->IsValid(target)) {
			Main_Data::game_variables->Set(target, 0);
			Game_Map::SetNeedRefreshForVarChange(target);
		}
#endif
		return;
	}
	if ((frame && frame->party) || (Player::game_config.netplay_party_active && command != "close")) return;
	if (command == "close" && !frame) {
		Close();
		return;
	}
#ifdef PLAYER_WEB
	if (command == "round" && frame && match && !match->input_stream) {
		int first, second;
		auto& vars = *Main_Data::game_variables;
		if (args >> first >> second && vars.IsValid(first) && vars.IsValid(second)) {
			frame->effects.round = std::make_unique<Effects::Round>();
			frame->effects.round->wins = {vars.Get(first), vars.Get(second)};
		}
		return;
	}
#endif
	if (command == "stop" && frame) {
		frame->effects.stop = true;
		if (!frame->effects.outcome.empty()) frame->effects.score = std::array{0, 0};
		int first, second;
		if (args >> first >> second) {
			auto& vars = *Main_Data::game_variables;
			if (vars.IsValid(first) && vars.IsValid(second)) frame->effects.score = std::array{vars.Get(first), vars.Get(second)};
		}
		return;
	}
	if (command == "checkpoint" && frame && frame->index % 60 == 0) {
		auto& vars = *Main_Data::game_variables;
		uint32_t digest = 2166136261u;
		int id;
		while (args >> id) {
			if (vars.IsValid(id)) digest = (digest ^ static_cast<uint32_t>(vars.Get(id))) * 16777619u;
		}
		auto rng = Rand::GetRNG();
		digest = (digest ^ rng()) * 16777619u;
		frame->effects.checkpoint = (digest ^ Main_Data::maniac_random_seed) * 16777619u;
		return;
	}
	if (command == "result_record") {
#ifdef PLAYER_WEB
		if (frame) frame->effects.result = true;
		else EM_ASM({ Module.netplay?.recordResult?.(); });
#endif
		return;
	}
	if (command == "stop_directory" && !frame) {
#ifdef PLAYER_NETPLAY
#ifdef PLAYER_WEB
		EM_ASM({ Module.netplay?.stopDirectory?.(); });
#else
		NetplayLan::StopDirectory();
#endif
#endif
		return;
	}
	if (command == "fade_transfer" && !frame) {
#ifdef PLAYER_NETPLAY
		int erase, show;
		if (args >> erase >> show && erase > 0 && show > 0) {
			int delay = 0;
			args >> delay;
			transfer_fade = {erase, show, std::max(0, delay)};
		}
#endif
		return;
	}
	if ((command == "rooms" || command == "identity" || command == "room_settings") && !frame) {
#ifdef PLAYER_NETPLAY
		int string_id;
		if (!(args >> string_id) || string_id <= 0) return;
#ifdef PLAYER_WEB
		auto* data = reinterpret_cast<char*>(EM_ASM_PTR({
			const text = $0 === 2 ? Module.netplay?.roomSettings?.() : $0 === 1 ? Module.netplay?.identity?.() : Module.netplay?.rooms();
			if (text === undefined) return 0;
			const size = lengthBytesUTF8(text) + 1;
			const buffer = _malloc(size);
			if (buffer) stringToUTF8(text, buffer, size);
			return buffer;
		}, command == "room_settings" ? 2 : command == "identity" ? 1 : 0));
		if (data) {
			Main_Data::game_strings->SetManiacRawSlot(string_id, data);
			std::free(data);
		}
#else
		const auto data = command == "room_settings" ? NetplayLan::RoomSettings() :
			command == "identity" ? NetplayLan::Identity() : NetplayLan::Rooms();
		if (!data.empty()) Main_Data::game_strings->SetManiacRawSlot(string_id, data);
#endif
#endif
		return;
	}

	int variable;
	auto& vars = *Main_Data::game_variables;
	if (!(args >> variable) || !vars.IsValid(variable)) return;
	const auto write = [&](int id, int value) {
		if (vars.Get(id) == value) return;
		vars.Set(id, value);
		Game_Map::SetNeedRefreshForVarChange(id);
	};
	if (command == "active") {
		write(variable, frame != nullptr);
		return;
	}
	if (command == "finish") {
#ifdef PLAYER_WEB
		write(variable, frame ? 0 : EM_ASM_INT({ return Module.netplay?.finishStatus?.() ?? 1; }));
#elif defined(_WIN32) && defined(HAVE_NLOHMANN_JSON)
		write(variable, frame ? 0 : NetplayLan::Finish());
#else
		write(variable, 1);
#endif
		return;
	}
#ifdef PLAYER_NETPLAY
	if (command == "route_ended") {
#ifdef PLAYER_WEB
		write(variable, EM_ASM_INT({ return Module.netplay?.takeRouteEnded?.() ? -1 : 0; }));
#else
		write(variable, NetplayLan::TakeRouteEnded() ? -1 : 0);
#endif
		return;
	}
#endif
	if (command == "seat") {
#ifdef PLAYER_NETPLAY
		write(variable, frame ? frame->seat + 1 : prepare_local ? 1 : std::max(0, ReadTransportState() - 2));
#else
		write(variable, 0);
#endif
		return;
	}
#ifdef PLAYER_NETPLAY
	if (command == "track" && (frame || prepare_map > 0)) {
		constexpr int confirmed = 1, fallback = 8, record = 16, per_pose = 32, unseen = 64;
		int last_var, flags;
		if (!(args >> last_var >> flags) || !vars.IsValid(last_var) || flags < 0 || flags > 127 ||
				(flags & 6) == 6 || ((flags & confirmed) && (flags & (fallback | unseen)))) return;
		const int first = vars.Get(variable), last = vars.Get(last_var);
		if (first <= 0 || first > last || last > Main_Data::game_pictures->GetMaxPictureId()) return;
		PictureView view;
		view.reflection = (flags & 6) >> 1;
		view.fallback = (flags & (fallback | unseen)) != 0;
		view.draw_live = (flags & record) && !(flags & (confirmed | fallback | unseen));
		view.per_pose = (flags & (per_pose | unseen)) != 0;
		view.unseen_fallback = (flags & unseen) != 0;
		for (int* offset : {&view.offset_x, &view.offset_y, &view.confirmed_offset_x, &view.confirmed_offset_y}) {
			if (!view.fallback && offset == &view.confirmed_offset_x) break;
			int offset_var;
			if (!(args >> offset_var)) break;
			if (!vars.IsValid(offset_var)) return;
			*offset = std::clamp(vars.Get(offset_var), -4096, 4096);
		}
		auto& transforms = frame ? frame->picture_transforms : prepare_picture_transforms;
		for (int id = first; id <= last; ++id) {
			if (frame) {
				if (flags & (confirmed | fallback | record | unseen)) frame->captured_pictures.insert(id);
				else frame->captured_pictures.erase(id);
			}
			if (view.reflection || view.offset_x || view.offset_y || view.fallback || view.draw_live || view.per_pose)
				transforms.insert_or_assign(id, view);
			else transforms.erase(id);
		}
		return;
	}
#endif
	if (frame) {
		if (command == "input") {
			int guest;
			if (!(args >> guest) || guest == variable || !vars.IsValid(guest)) return;
			write(variable, frame->inputs[0]);
			write(guest, frame->inputs[1]);
		} else if (command == "frame") {
			write(variable, frame->index);
		} else if (command == "known") {
			frame->needs_confirmation = !frame->known;
			write(variable, frame->known);
		} else if (command == "signal") {
			frame->effects.input_signal |= vars.Get(variable) != 0;
		} else if (command == "motion") {
			frame->effects.motion = vars.Get(variable);
		} else if (command == "sample") {
			int count;
			if (!(args >> count) || count < 1 || count > vars.GetSizeWithLimit() - variable + 1) return;
			for (int i = 0; i < count; ++i)
				frame->effects.samples.insert_or_assign(variable + i, vars.Get(variable + i));
		} else if (command == "shown") {
			int destination, count;
			if (!(args >> destination >> count) || !vars.IsValid(destination) || count < 1 ||
					count > vars.GetSizeWithLimit() - std::max(variable, destination) + 1) return;
			for (int i = 0; i < count; ++i) {
				const auto found = frame->presented_samples.find(variable + i);
				write(destination + i, found == frame->presented_samples.end() ? 0 : found->second);
			}
		} else if (command == "upcoming") {
#ifdef PLAYER_NETPLAY
			int delay, related, value;
			if (!(args >> delay >> related >> value) || !vars.IsValid(delay) || !vars.IsValid(related) ||
					!vars.IsValid(value) || delay == value) return;
			int distance = 0;
			for (const auto& queued : match->world.pending) {
				++distance;
				const auto watched = queued.samples.find(variable);
				if (watched == queued.samples.end() || watched->second == 0) continue;
				const auto other = queued.samples.find(related);
				write(delay, distance);
				write(value, other == queued.samples.end() ? 0 : other->second);
				return;
			}
			write(delay, 0);
			write(value, 0);
#endif
		} else if (command == "drawn") {
			int x, y;
			if (!(args >> x >> y) || !vars.IsValid(x) || !vars.IsValid(y) || x == y) return;
			const auto found = frame->drawn_pictures.find(vars.Get(variable));
			if (found == frame->drawn_pictures.end()) {
				write(x, 0);
				write(y, 0);
			} else {
				write(x, found->second.first);
				write(y, found->second.second);
			}
		} else if (command == "present") {
			const int picture = vars.Get(variable);
			if (picture > 0 && picture <= Main_Data::game_pictures->GetMaxPictureId()) {
				frame->captured_pictures.insert(picture);
				const auto view = frame->picture_transforms.find(picture);
				if (view != frame->picture_transforms.end()) view->second.draw_live = false;
			}
		} else if (command == "live") {
			frame->captured_pictures.erase(vars.Get(variable));
		} else if (command == "birth" || command == "retire") {
			const int picture = vars.Get(variable);
			if (picture <= 0 || picture > Main_Data::game_pictures->GetMaxPictureId()) return;
			if (command == "birth") {
				frame->effects.picture_birth = true;
				frame->picture_births.insert_or_assign(picture, frame->index);
			} else if (const auto birth = frame->picture_births.find(picture); birth != frame->picture_births.end()) {
				frame->effects.picture_retirements.insert_or_assign(picture, birth->second);
			}
		}
		return;
	}
	if (command == "available") {
#ifdef PLAYER_WEB
		write(variable, EM_ASM_INT({ return !!Module.netplay; }));
#elif defined(_WIN32) && defined(HAVE_NLOHMANN_JSON)
		std::string mode;
		args >> mode;
		write(variable, mode == "local" && NetplayLan::Available());
#else
		write(variable, 0);
#endif
	} else if (command == "state") {
#ifdef PLAYER_NETPLAY
		write(variable, ReadTransportState());
#else
		write(variable, 0);
#endif
	} else if (command == "join_result") {
#ifdef PLAYER_WEB
		write(variable, EM_ASM_INT({ return Module.netplay?.joinResult?.() ?? 0; }));
#elif defined(_WIN32) && defined(HAVE_NLOHMANN_JSON)
		write(variable, NetplayLan::JoinResult());
#else
		write(variable, 0);
#endif
	} else if (command == "online") {
#ifdef PLAYER_WEB
		write(variable, EM_ASM_INT({ return Module.netplay?.online?.() ?? -1; }));
#elif defined(_WIN32) && defined(HAVE_NLOHMANN_JSON)
		write(variable, NetplayLan::Online());
#else
		write(variable, -1);
#endif
	} else if (command == "receive") {
		int received;
		if (!(args >> received) || !vars.IsValid(received) || received == variable) return;
#ifdef PLAYER_WEB
		int value = 0;
		const bool pending = EM_ASM_INT({
			const value = Module.netplay?.receive();
			if (value === undefined) return 0;
			HEAP32[$0 >> 2] = value;
			return 1;
		}, &value);
		if (pending) write(variable, value);
		write(received, pending);
#elif defined(_WIN32) && defined(HAVE_NLOHMANN_JSON)
		const auto value = NetplayLan::Receive();
		if (value) write(variable, *value);
		write(received, value.has_value());
#else
		write(received, 0);
#endif
	}
#ifdef PLAYER_NETPLAY
	else if (command == "open") {
#ifdef PLAYER_WEB
		EM_ASM({ Module.netplay?.open($0); }, vars.Get(variable));
#else
		NetplayLan::Open(vars.Get(variable), false);
#endif
	} else if (command == "create") {
#ifdef PLAYER_WEB
		EM_ASM({ Module.netplay?.open($0, 'create'); }, vars.Get(variable));
#else
		NetplayLan::Open(vars.Get(variable), false);
#endif
	} else if (command == "join") {
		int string_id = 0;
		args >> string_id;
		const auto code = string_id > 0 ? Main_Data::game_strings->GetManiacRawSlot(string_id) : std::string_view();
#ifdef PLAYER_WEB
		EM_ASM({ Module.netplay?.open($0, 'join', $3 ? UTF8ToString($1, $2) : null); },
			vars.Get(variable), code.data(), code.size(), string_id > 0);
#else
		NetplayLan::Open(vars.Get(variable), true, code);
#endif
	} else if (command == "password") {
		int string_id;
		if (!(args >> string_id) || string_id <= 0) return;
		const auto code = Main_Data::game_strings->GetManiacRawSlot(string_id);
#ifdef PLAYER_WEB
		EM_ASM({ Module.netplay?.setPassword($0 !== 0, UTF8ToString($1, $2)); }, vars.Get(variable), code.data(), code.size());
#else
		NetplayLan::SetPassword(vars.Get(variable) != 0, code);
#endif
	} else if (command == "send") {
#ifdef PLAYER_WEB
		EM_ASM({ Module.netplay?.send($0); }, vars.Get(variable));
#else
		NetplayLan::Send(vars.Get(variable));
#endif
	} else if (command == "seed" && ReadTransportState() >= 3) {
		SeedRng(static_cast<uint32_t>(vars.Get(variable)));
	} else if (!match && ((command == "prepare" && ReadTransportState() >= 3) ||
			(command == "prepare_local" && Game_ManiacJs::HasInputFrameDriver()))) {
		ClearPreparation();
		prepare_local = command == "prepare_local";
		prepare_map = std::max(0, vars.Get(variable));
		int frames = 0;
		args >> frames;
		prepare_fade = std::max(0, frames);
		int seed;
		if (args >> seed && vars.IsValid(seed)) prepare_seed = static_cast<uint32_t>(vars.Get(seed));
		// A switch-controlled parallel event can remain suspended in the
		// previous match's intro even after the lobby map was loaded. Reset
		// only the arena's events, immediately before the new map transfer.
		int arena_switch;
		if (prepare_local && args >> arena_switch && arena_switch > 0) {
			for (auto& event : Game_Map::GetCommonEvents()) {
				if (event.GetSwitchFlag() && event.GetSwitchId() == arena_switch && event.IsWaitingBackgroundExecution(true))
					event.RestoreNetplay({});
			}
		}
	} else if (command == "start_local" && !match && prepare_local && Game_ManiacJs::HasInputFrameDriver()) {
		int seed;
		if (!(args >> seed) || !vars.IsValid(seed)) return;
		std::optional<std::pair<Rand::RNG, uint32_t>> initial_rng;
		int maniac_seed;
		if (args >> maniac_seed) {
			int rng_string;
			if (!(args >> rng_string) || !vars.IsValid(maniac_seed) || rng_string <= 0) return;
			const auto saved = Main_Data::game_strings->GetManiacRawSlot(rng_string);
			if (saved.size() > 8192) return;
			std::istringstream input{std::string(saved)};
			Rand::RNG rng;
			if (!(input >> rng) || !(input >> std::ws).eof()) return;
			initial_rng.emplace(std::move(rng), static_cast<uint32_t>(vars.Get(maniac_seed)));
		}
		match = std::make_unique<Match>(vars.Get(variable), vars.Get(seed), 0, true, 1);
		auto& stream = match->input_stream.emplace();
		stream.initial_rng = std::move(initial_rng);
		int origin;
		if (args >> origin && vars.IsValid(origin)) stream.next = std::clamp(vars.Get(origin), 0, 216000);
		if (PreparesMap(match->map_id)) match->world.picture_transforms = std::move(prepare_picture_transforms);
		ClearPreparation();
	} else if (command == "start" && !match) {
		int seed;
		if (!(args >> seed) || !vars.IsValid(seed)) return;
		std::string rng_mode;
		args >> rng_mode;
		int buffer_variable;
		const int buffer = args >> buffer_variable && vars.IsValid(buffer_variable)
			? std::clamp(vars.Get(buffer_variable), 1, 60) : 1;
		std::string stall_mode;
		args >> stall_mode;
		const int state = ReadTransportState();
		if (state >= 3 && vars.Get(variable) > 0) {
			match = std::make_unique<Match>(vars.Get(variable), vars.Get(seed), state - 3, rng_mode == "continue_rng", buffer);
			match->stall_exit = stall_mode == "stall_exit";
			match->session = Game_ManiacJs::TakeSession();
			const bool finish_sync = NetplayLegacy::ReadStart(args, vars, match->legacy);
#ifdef PLAYER_WEB
			EM_ASM({ Module.netplay?.setFinishSync?.(Boolean($0), Boolean($1)); },
				finish_sync, !match->legacy.present && !match->session.empty());
#else
			(void)finish_sync;
#endif
			if (PreparesMap(match->map_id)) match->world.picture_transforms = std::move(prepare_picture_transforms);
			ClearPreparation();
		}
	}
#endif
}

void Game_Netplay::Close() {
	Game_ManiacJs::TakeSession();
	v2.Reset();
	using_v2 = false;
#ifdef PLAYER_NETPLAY
	NetplayParty::V2::Reset();
	NetplayParty::Close();
	Player::game_config.netplay_party_active = false;
	const bool local = prepare_local || (match && match->input_stream);
#ifdef PLAYER_WEB
	if (!local) EM_ASM({ Module.netplay?.endMatch?.('closed'); });
#endif
	match.reset();
	ClearPreparation();
	transfer_fade = {};
#ifdef PLAYER_WEB
	if (!local) EM_ASM({ Module.netplay?.close(); });
#else
	if (!local) NetplayLan::Close();
#endif
#endif
}

bool Game_Netplay::InMatch() {
#ifdef PLAYER_NETPLAY
	return match != nullptr;
#else
	return false;
#endif
}

bool Game_Netplay::InLiveMatch() {
#ifdef PLAYER_NETPLAY
	return match && !match->input_stream;
#else
	return false;
#endif
}

bool Game_Netplay::TakeLocalInputChange() {
#ifdef PLAYER_WEB
	// Project reads the current visible frame on the upcoming map tick.
	// Waiting for that frame avoids drawing the old pose on key-down.
	if (match && match->changed_input_frame &&
			match->VisibleFrame() + (match->party ? 1 : 0) >= match->changed_input_frame) {
		match->changed_input_frame = 0;
		return true;
	}
#endif
	return false;
}

std::vector<lcf::rpg::EventCommand>* Game_Netplay::ReusableCommonCommands(int id) {
#ifdef PLAYER_WEB
	if (frame && match && (!match->input_stream || match->input_stream->live))
		return &match->reusable_common_commands[id];
#endif
	return nullptr;
}

bool Game_Netplay::TakeCatchUpTick() {
#ifdef PLAYER_NETPLAY
	// The other player has already sent our next input frame for a sustained
	// run. Recover lost clock time only where the next pose can be coalesced.
	if (match && match->peer_ahead_ticks >= 24) {
		const auto& world = match->world;
		if (!world.stopping && world.motion && !world.pending.empty() &&
				world.pending.front().motion == world.motion) {
			match->peer_ahead_ticks = 0;
			return true;
		}
	}
#endif
	return false;
}

bool Game_Netplay::HasPendingTerminalPresentation() {
#ifdef PLAYER_NETPLAY
	return match && match->terminal_presentation_pending;
#else
	return false;
#endif
}

void Game_Netplay::CompleteTerminalPresentation() {
#ifdef PLAYER_NETPLAY
	if (HasPendingTerminalPresentation()) match.reset();
#endif
}

bool Game_Netplay::WaitingForInput() {
#ifdef PLAYER_NETPLAY
	return match && !match->world.stopping &&
		(match->party ? match->party->WaitingForInput() : match->stall_exit && match->timeline.WaitingForInput());
#else
	return false;
#endif
}


Game_Netplay::TransferFade Game_Netplay::TakeTransferFade() {
#ifdef PLAYER_NETPLAY
	return std::exchange(transfer_fade, {});
#else
	return {};
#endif
}

bool Game_Netplay::PreparesMap(int map_id) {
#ifdef PLAYER_NETPLAY
	return prepare_map > 0 && prepare_map == map_id;
#else
	return false;
#endif
}

bool Game_Netplay::UpdatePreparation(MapUpdateAsyncContext& actx) {
#ifdef PLAYER_NETPLAY
	if (!PreparesMap(Game_Map::GetMapId())) return false;
	if (!prepare_local && ReadTransportState() < 3) {
		ClearPreparation();
		return false;
	}
	if (prepare_seed) {
		SeedRng(*prepare_seed);
		prepare_seed.reset();
	}
	// The broadcaster has already finished preparing its arena. Run the
	// same event ticks, including RNG consumption, behind the waiting screen.
	int ticks = 1;
#ifdef PLAYER_WEB
	if (prepare_local && EM_ASM_INT({ return Number(Module.netplay?.skipOpening?.() ?? false); }))
		ticks = 6;
#endif
	do {
		if (!Game_Map::UpdateNetplay(actx)) return true;
	} while (prepare_local && !match && --ticks > 0);
	if (match) match->world.RememberOpeningPictures();
	auto& transition = Transition::instance();
	if (prepare_fade > 0 && transition.IsErasedNotActive()) {
		transition.InitShow(Transition::TransitionFadeIn, Scene::instance.get(), prepare_fade);
	}
	return true;
#else
	(void)actx;
	return false;
#endif
}

bool Game_Netplay::UpdateMap() {
#ifdef PLAYER_NETPLAY
	if (!match) return false;
	if (match->map_id != Game_Map::GetMapId()) {
		Close();
		return false;
	}
	if (match->input_stream) {
		auto& stream = *match->input_stream;
		auto& world = match->world;
		if (stream.initial_rng) {
			Rand::GetRNG() = std::move(stream.initial_rng->first);
			Main_Data::maniac_random_seed = stream.initial_rng->second;
			stream.initial_rng.reset();
		}
#ifdef PLAYER_WEB
		checkpoint_worker = EM_ASM_INT({ return Number(!!Module.replayCheckpoint); });
		if (checkpoint_worker) {
			world.opening_pictures.clear();
			const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(11);
			while (!stream.stopped && std::chrono::steady_clock::now() < deadline) {
				const auto plan = Game_ManiacJs::ReadInputFramePlan(stream.next, false, true);
				if (plan.inputs.empty()) { stream.stopped = true; break; }
				for (const auto& inputs : plan.inputs) {
					MapWorld::Effects effects;
					bool needs_confirmation = false;
					if (!world.Step(stream.next, inputs, true, effects, needs_confirmation) ||
							world.Publish(stream.next++, std::move(effects), false)) {
						stream.stopped = true;
						break;
					}
					world.Present(false, false);
					if (stream.next % (stream.next < 1200 ? 15 : 60) == 0) stream.PublishWorkerCheckpoint(world);
					if (std::chrono::steady_clock::now() >= deadline) break;
				}
			}
			if (stream.stopped) EM_ASM({ Module.replayCheckpointDone?.(); });
			return true;
		}
#endif
		const auto save_checkpoint = [&] {
			const auto& system = Main_Data::game_system->GetSaveData();
			stream.SaveCheckpoint(world, stream.next, system.current_music, system.music_stopping);
		};
		auto plan = Game_ManiacJs::ReadInputFramePlan(stream.next, stream.stopped);
		// A spectator can enter the map before the players finish their
		// opening. Install their confirmed RNG just before the first input.
		if (!plan.initial_rng.empty()) {
			std::istringstream input(plan.initial_rng);
			Rand::RNG rng;
			if (!(input >> rng) || !(input >> std::ws).eof()) return false;
			Rand::GetRNG() = std::move(rng);
			Main_Data::maniac_random_seed = plan.maniac_seed;
		}
		// Live streams are forward-only. There is no seek UI, so don't copy the
		// map, pictures and event stacks into the replay's rewind cache.
		stream.live = stream.live || plan.live;
		if (!stream.live && stream.checkpoints.empty()) save_checkpoint();
		if (plan.close) {
			match.reset();
			if (plan.transfer[0] > 0) {
				Main_Data::game_player->ReserveTeleport(plan.transfer[0], plan.transfer[1], plan.transfer[2], -1,
					TeleportTarget::eParallelTeleport);
				transfer_fade = {6, 6, 0};
				return true;
			}
			return false;
		}
		if (!stream.live && plan.restart) stream.RestoreCheckpoint(world, 0);
		if (!stream.live && plan.seek >= 0) {
			// Restore before the target so its normal step produces all visible effects.
			const auto checkpoint = std::prev(stream.checkpoints.upper_bound(plan.seek));
			const int minimum = stream.next <= plan.seek ? std::max(stream.next, checkpoint->first) : checkpoint->first;
			if (!stream.RestoreWorkerCheckpoint(world, plan.seek, minimum) &&
					(stream.next > plan.seek || checkpoint->first > stream.next))
				stream.RestoreCheckpoint(world, checkpoint->first);
		}
		// Bound each silent batch by work time as well as by the script's frame count.
		const bool fast_forward = stream.live && plan.silent;
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(fast_forward ? 12 : 6);
		int steps = 0;
		for (const auto& inputs : plan.inputs) {
			if (stream.stopped) break;
			if (plan.silent && steps >= 2 && std::chrono::steady_clock::now() >= deadline) break;
			MapWorld::Effects effects;
			bool needs_confirmation = false;
			if (!world.Step(stream.next, inputs, true, effects, needs_confirmation, true, fast_forward)) {
				stream.stopped = true;
				break;
			}
			stream.stopped = world.Publish(stream.next++, std::move(effects), false);
			world.Present(!plan.silent, false);
			if (!stream.stopped && !stream.live) save_checkpoint();
			++steps;
		}
		world.Project(0);
		world.PresentContinuations();
		return true;
	}
	if (match->world.stopping) {
		if (match->party) {
			const int phase = NetplayParty::Get("phase");
			if (phase == 4) return true;
			if (phase != 5 || NetplayParty::Get("match") != match->id) {
				AbortParty(false);
				return true;
			}
		}
		if (!match->terminal_presentation_pending) {
			match->terminal_presentation_pending = match->world.Present();
			if (!match->party) match->world.Project(match->world.pending.size());
		}
		return true;
	}
	if (match->party) {
		UpdateParty();
		return true;
	}
	if (ReadTransportState() != match->seat + 3) {
		match.reset();
		return true;
	}
	if (!match->announced) {
#ifdef PLAYER_WEB
		EM_ASM({ Module.netplay.send($0, -1, $1); }, match->id, match->seed);
#else
		NetplayLan::SendFrame(match->id, -1, match->seed);
#endif
		match->announced = true;
	}
	std::array<int32_t, 3> packet;
#ifdef PLAYER_WEB
	while (EM_ASM_INT({
		const packet = Module.netplay.receiveFrame();
		if (!packet) return 0;
		const offset = $0 >> 2;
		HEAP32[offset] = packet[0];
		HEAP32[offset + 1] = packet[1];
		HEAP32[offset + 2] = packet[2];
		return 1;
	}, packet.data())) {
#else
	while (NetplayLan::ReceiveFrame(packet)) {
#endif
		if (packet[0] != match->id) continue;
		const bool accepted = packet[1] == -1
			? !match->peer_ready && packet[2] == match->seed
			: match->peer_ready && packet[2] >= 0 && packet[2] <= (127 | confirmed_signal_bit) &&
				match->timeline.Receive(packet[1], packet[2]);
		if (!accepted) {
			Close();
			return true;
		}
		match->peer_ready = true;
	}
#ifdef PLAYER_WEB
	const bool finish_aborted = EM_ASM_INT({
		return Number(Module.netplay?.progress?.($0, $1, $2, $3, $4, $5, $6, $7) ?? false);
	}, match->id, match->timeline.VisibleFrame(), match->timeline.ConfirmedFrame(),
		match->timeline.ReceivedFrame(), match->timeline.WaitingForInput(),
		match->world.pending.size(), match->peer_ready, match->timeline.ReplayFrame());
	if (finish_aborted) {
		match.reset();
		return true;
	}
#endif
	if (!match->peer_ready) return true;
	if (WaitingForInput() && Input::IsTriggered(Input::CANCEL)) {
#ifdef PLAYER_WEB
		EM_ASM({ Module.netplay?.endMatch?.('user_cancel'); });
#endif
		Close();
		return true;
	}
	if (!match->started) {
		if (!match->continue_rng) SeedRng(static_cast<uint32_t>(match->seed));
#ifdef PLAYER_WEB
		if (EM_ASM_INT({ return Number(Module.netplay?.recording?.() ?? false); })) {
			std::ostringstream rng;
			rng << Rand::GetRNG();
			const auto state = rng.str();
			const auto& projection = match->legacy.values;
			EM_ASM({
				Module.netplay.recordStart($0, $1, $2, $3, $4, $5, $6, UTF8ToString($7),
					$8 < 0 ? undefined : Boolean($8), UTF8ToString($9));
			}, match->id, match->seed, match->map_id, projection[0], projection[1], projection[2],
				Main_Data::maniac_random_seed, state.c_str(),
				match->legacy.flag ? static_cast<int>(*match->legacy.flag) : -1, match->session.c_str());
		}
#else
		std::ostringstream rng;
		rng << Rand::GetRNG();
		NetplayLan::StartRecording(match->id, match->seed, match->map_id, match->legacy,
			Main_Data::maniac_random_seed, rng.str(), match->session,
			Main_Data::game_variables->GetData());
#endif
	}
	match->started = true;
	if (match->world.presentation_buffer > 1 && match->timeline.CommitReady()) {
		match->terminal_presentation_pending = match->world.Present();
		match->world.Project(match->world.pending.size());
		return true;
	}
	const int input = Buttons(match->world.pending_signal);
	if (auto index = match->timeline.QueueLocal(input)) {
		match->world.pending_signal = false;
#ifdef PLAYER_WEB
		const int buttons = input & (confirmed_signal_bit - 1);
		if (buttons != match->last_buttons && !match->changed_input_frame)
			match->changed_input_frame = *index;
		match->last_buttons = buttons;
		EM_ASM({ Module.netplay.send($0, $1, $2); }, match->id, *index, input);
#else
		NetplayLan::SendFrame(match->id, *index, input);
#endif
	}
	// Event projections read the confirmed pose that will be drawn on this tick.
	match->world.Pace(match->timeline.VisibleFrame() + 1, match->timeline.ConfirmedFrame());
	match->world.Present();
	const auto pending_count = match->world.pending.size();
	if (!match->timeline.Update(Game_Clock::GetFrame())) Close();
	else {
		const auto& timeline = match->timeline;
		if (timeline.ReceivedFrame() > timeline.VisibleFrame() && timeline.ConfirmedFrame() == timeline.VisibleFrame())
			++match->peer_ahead_ticks;
		else
			match->peer_ahead_ticks = 0;
		match->world.Project(pending_count);
		match->world.PreviewMotion(match->timeline);
		match->world.PresentContinuations();
	}
	return true;
#else
	return false;
#endif
}

bool Game_Netplay::UsesConfirmedPicture(int id, const PictureView* captured_view, int birth) {
#ifdef PLAYER_NETPLAY
	if (!match) return false;
	if (!captured_view && match->world.captured_pictures.count(id) == 0) return false;
	const auto projection = match->world.projections.find(id);
	if (projection != match->world.projections.end() && projection->second.source)
		return projection->second.source == 2;
	if (captured_view && captured_view->unseen_fallback) {
		const auto& world = match->world;
		const auto drawn = world.immediate_draws.find(id);
		if (birth >= 0 && (world.IsRetired(id, birth) ||
				(drawn != world.immediate_draws.end() && drawn->second >= birth))) return false;
		const auto view = world.picture_transforms.find(id);
		return world.stopping || view == world.picture_transforms.end() ||
			!view->second.unseen_fallback || !HasVisibleLivePicture(id);
	}
	if (captured_view && !captured_view->fallback) return !captured_view->draw_live;
	if (!captured_view) {
		const auto view = match->world.picture_transforms.find(id);
		if (view == match->world.picture_transforms.end()) return true;
		if (view->second.draw_live) return false;
		if (!view->second.fallback) return true;
		if (view->second.unseen_fallback && match->world.stopping) return true;
	}
	return !HasVisibleLivePicture(id);
#else
	(void)id;
	(void)captured_view;
	(void)birth;
	return false;
#endif
}

Game_Netplay::PictureView Game_Netplay::PictureTransform(int id, const PictureView* captured_view) {
	PictureView view = captured_view ? *captured_view : PictureView{};
#ifdef PLAYER_NETPLAY
	const auto& transforms = match ? match->world.picture_transforms : prepare_picture_transforms;
	if (!captured_view && !transforms.empty() && (match || PreparesMap(Game_Map::GetMapId()))) {
		const auto it = transforms.find(id);
		if (it != transforms.end()) view = it->second;
	}
	if (match) {
		const auto projection = match->world.projections.find(id);
		if (projection != match->world.projections.end()) {
			const auto& value = projection->second;
			view.offset_x = value.x;
			view.offset_y = value.y;
			view.confirmed_offset_x = value.shown_x;
			view.confirmed_offset_y = value.shown_y;
		}
	}
#else
	(void)id;
#endif
	return view;
}

bool Game_Netplay::HidesLivePicture(int id) {
#ifdef PLAYER_NETPLAY
	if (match) {
		const auto& world = match->world;
		const auto birth = world.picture_births.find(id);
		return birth != world.picture_births.end() && world.IsRetired(id, birth->second);
	}
#else
	(void)id;
#endif
	return false;
}

void Game_Netplay::ContinuePicture(int id, PictureContinuation action, int x, int y, int angle) {
	if (frame && id > 0 && id <= Main_Data::game_pictures->GetMaxPictureId()) {
		frame->continuations.insert_or_assign(id, PictureContinuationUpdate{action, x, y, angle});
	}
}

int Game_Netplay::ProjectionSample(int id, bool shown) {
#ifdef PLAYER_NETPLAY
	if (match) {
		if (!shown) return Main_Data::game_variables->Get(id);
		const auto& samples = match->world.presented_samples;
		const auto sample = samples.find(id);
		if (sample != samples.end()) return sample->second;
	}
#else
	(void)id;
	(void)shown;
#endif
	return 0;
}

std::pair<int, int> Game_Netplay::UpcomingSample(int id, int related) {
#ifdef PLAYER_NETPLAY
	if (match) {
		size_t distance = 0;
		for (const auto& queued : match->world.pending) {
			if (++distance > match->world.projection_pending) break;
			const auto sample = queued.samples.find(id);
			if (sample == queued.samples.end() || sample->second == 0) continue;
			const auto other = queued.samples.find(related);
			return {static_cast<int>(distance), other == queued.samples.end() ? 0 : other->second};
		}
	}
#else
	(void)id;
	(void)related;
#endif
	return {};
}

std::optional<std::pair<int, int>> Game_Netplay::ProjectionPosition(int id, int source) {
#ifdef PLAYER_NETPLAY
	if (match) {
		const auto& world = match->world;
		if (source == 0) {
			if (const auto* picture = Main_Data::game_pictures->GetPicturePtr(id)) {
				const auto& screen = *Main_Data::game_screen;
				return PicturePosition(picture->data, screen.GetShakeOffsetX(), screen.GetShakeOffsetY());
			}
		} else if (source == 1) {
			const auto shown = world.displayed.find(id);
			if (shown != world.displayed.end() && shown->second->IsVisible()) {
				const auto& pose = *shown->second->GetNetplayPose();
				if (pose.data.current_top_trans != 100) return PicturePosition(pose.data, pose.shake_x, pose.shake_y);
			}
		} else if (source == 2) {
			const auto drawn = world.drawn_pictures.find(id);
			if (drawn != world.drawn_pictures.end()) return drawn->second;
		}
	}
#else
	(void)id;
	(void)source;
#endif
	return {};
}

void Game_Netplay::ProjectPictures(int first, int last, int source, int x, int y, int shown_x, int shown_y) {
#ifdef PLAYER_NETPLAY
	if (match && first > 0 && first <= last && last <= Main_Data::game_pictures->GetMaxPictureId() &&
			source >= 0 && source <= 2) {
		for (int id = first; id <= last; ++id)
			match->world.projections.insert_or_assign(id, MapWorld::Projection{source, x, y, shown_x, shown_y});
	}
#else
	(void)first;
	(void)last;
	(void)source;
	(void)x;
	(void)y;
	(void)shown_x;
	(void)shown_y;
#endif
}

void Game_Netplay::RecordPictureDraw(int id, int x, int y, bool immediate) {
#ifdef PLAYER_NETPLAY
	if (match) {
		auto& world = match->world;
		world.drawn_pictures.insert_or_assign(id, std::pair{x, y});
		const auto view = world.picture_transforms.find(id);
		if (immediate && view != world.picture_transforms.end() && view->second.unseen_fallback)
			world.immediate_draws.insert_or_assign(id, match->VisibleFrame());
	}
#else
	(void)id;
	(void)x;
	(void)y;
	(void)immediate;
#endif
}

bool Game_Netplay::QueueAudio(const lcf::rpg::Music& music) {
	if (!frame) return false;
	frame->effects.audio.emplace_back(music);
	return true;
}

bool Game_Netplay::QueueAudio(const lcf::rpg::Sound& sound) {
	if (!frame) return false;
	frame->effects.audio.emplace_back(sound);
	return true;
}

bool Game_Netplay::QueueAudio(int fadeout) {
	if (!frame) return false;
	frame->effects.audio.emplace_back(fadeout);
	return true;
}
