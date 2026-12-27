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
#include "game_constants.h"
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <fstream>
#include <memory>
#include <unordered_map>

#ifdef _WIN32
#  include "platform/windows/utils.h"
#  include <windows.h>
#elif defined(__EMSCRIPTEN__)
#  include <emscripten.h>
#endif

#include "async_handler.h"
#include "audio.h"
#include "cache.h"
#include "rand.h"
#include "cmdline_parser.h"
#include "game_dynrpg.h"
#include "filefinder.h"
#include "font.h"
#include "filefinder_rtp.h"
#include "fileext_guesser.h"
#include "filesystem_hook.h"
#include "game_actors.h"
#include "game_battle.h"
#include "game_destiny.h"
#include "game_map.h"
#include "game_enemyparty.h"
#include "game_ineluki.h"
#include "game_party.h"
#include "game_player.h"
#include "game_switches.h"
#include "game_screen.h"
#include "game_pictures.h"
#include "game_system.h"
#include "game_variables.h"
#include "game_strings.h"
#include "game_maniac_self_variables.h"
#include "game_netplay.h"
#include "maniac_original_save.h"
#include "maniac_patch.h"
#include "game_targets.h"
#include "game_windows.h"
#include "graphics.h"
#include <lcf/inireader.h>
#include "input.h"
#include <lcf/ldb/chunks.h>
#include <lcf/ldb/reader.h>
#include <lcf/lmt/reader.h>
#include <lcf/lmu/reader.h>
#include <lcf/lsd/reader.h>
#include "main_data.h"
#include "output.h"
#include "player.h"
#include <lcf/reader_lcf.h>
#include <lcf/reader_util.h>
#include "scene_battle.h"
#include "scene_logo.h"
#include "scene_map.h"
#include "utils.h"
#include "version.h"
#include "game_quit.h"
#include "scene_settings.h"
#include "scene_title.h"
#include "instrumentation.h"
#include "transition.h"
#include <lcf/scope_guard.h>
#include <lcf/log_handler.h>
#include "baseui.h"
#include "game_clock.h"
#include "message_overlay.h"
#include "audio_midi.h"
#include "game_message.h"

#if defined(__ANDROID__) && !defined(USE_LIBRETRO)
#include "platform/android/android.h"
#endif

#ifndef __EMSCRIPTEN__
// This is not used on Emscripten.
#include "exe_reader.h"
#endif

using namespace std::chrono_literals;

namespace Player {
	int screen_width = SCREEN_TARGET_WIDTH;
	int screen_height = SCREEN_TARGET_HEIGHT;
	int menu_offset_x = (screen_width - MENU_WIDTH) / 2;
	int menu_offset_y = (screen_height - MENU_HEIGHT) / 2;
	int message_box_offset_x = (screen_width - MENU_WIDTH) / 2;
	bool has_custom_resolution = false;
	int exit_code = EXIT_SUCCESS;
	bool exit_flag = false;
	bool reset_flag = false;
	uint8_t debug_flag;
	uint8_t maniac_testplay_selector = 0;
	bool maniac_rshift_message = false;
	bool startup_debug_flag;
	bool hide_title_flag;
	bool skip_logo_flag;
	int load_game_id;
	int party_x_position;
	int party_y_position;
	std::vector<int> party_members;
	int start_map_id;
	bool no_rtp_flag;
	std::string rtp_path;
	bool no_audio_flag;
	bool is_easyrpg_project;
	std::string encoding;
	std::string escape_symbol;
	uint32_t escape_char;
	std::string game_title;
	std::string game_title_original;
	bool shared_game_and_save_directory = false;
	std::shared_ptr<Meta> meta;
	FileExtGuesser::RPG2KFileExtRemap fileext_map;
	std::string startup_language;
	Translation translation;
	int frames;
	std::string replay_input_path;
	std::string record_input_path;
	std::string command_line;
	int rng_seed = -1;
	Game_ConfigPlayer player_config;
	Game_ConfigGame game_config;

	int frame_draw_accumulator = 0;
	int frame_draw_percentage = 100;

#ifdef __EMSCRIPTEN__
	std::string emscripten_game_name;
#endif
	Game_Clock::time_point last_auto_screenshot;
}

namespace {
	std::vector<std::string> arguments;

	// Overwritten by --encoding
	std::string forced_encoding;

	int DetectEncodingFromCurrentDirectory() {
		auto gamefs = FileFinder::Root().Create("");
		if (!FileFinder::IsRPG2kProject(gamefs)) {
			std::cerr << "Not an RPG Maker 2000/2003 project in the current directory" << std::endl;
			FileFinder::Quit();
			return EXIT_FAILURE;
		}
		FileFinder::SetGameFilesystem(gamefs);
		std::cout << Player::GetEncoding(true) << std::endl;
		FileFinder::Quit();
		return EXIT_SUCCESS;
	}

	// A glyph query only needs System.font_id. Skip event lists, graphics and
	// the rest of the database instead of decoding them on every process start.
	bool ReadDefaultFont(std::istream& input, bool& mincho) {
		lcf::LcfReader reader(input);
		reader.Seek(0, lcf::LcfReader::FromEnd);
		auto end = reader.Tell();
		reader.Seek(0);
		if (!reader.IsOk() || reader.ReadInt() != 11) return false;
		std::string header;
		reader.ReadString(header, 11);
		if (header != "LcfDataBase") return false;

		bool in_system = false;
		while (reader.IsOk() && reader.Tell() < end) {
			int id = reader.ReadInt();
			if (!id) break;
			int size = reader.ReadInt();
			if (!reader.IsOk() || size < 0 || reader.Tell() > end ||
					static_cast<uint32_t>(size) > end - reader.Tell()) return false;
			if (!in_system && id == lcf::LDB_Reader::ChunkDatabase::system) {
				in_system = true;
				end = reader.Tell() + size;
			} else if (in_system && id == lcf::LDB_Reader::ChunkSystem::font_id) {
				auto next = reader.Tell() + size;
				mincho = reader.ReadInt() == lcf::rpg::System::Font_mincho;
				return reader.IsOk() && reader.Tell() == next;
			} else {
				reader.Seek(size, lcf::LcfReader::FromCurrent);
			}
		}
		// Gothic is the LCF default when the field is omitted.
		mincho = false;
		return in_system && reader.IsOk();
	}

	bool ServeGlyphs(bool mincho) {
		// Missing-glyph probes are normal and must not fill a caller's stderr pipe.
		Output::SetLogLevel(LogLevel::Error);
		std::cout << "KAI-GLYPH-STREAM-1 " << Player::encoding << ' ' << mincho << '\n' << std::flush;
		std::string line;
		while (std::getline(std::cin, line)) {
			std::istringstream request(line);
			int size;
			if (!(request >> size) || (size != 8 && size != 10 && size != 12)) return false;
			if (!Font::WriteGlyphMasks(request, std::cout, mincho, size == 12 ? 0 : size)) return false;
			// A blank line terminates one complete table, including empty tables.
			if (!(std::cout << '\n' << std::flush)) return false;
		}
		return std::cin.eof();
	}

	// Report only local, unambiguous font selections. A page may inherit either
	// slot when another event can change the database default.
	bool WriteMessageFontSlots(const FilesystemView& fs, std::ostream& out) {
		auto input = fs.OpenFile("RPG_RT.ldb");
		auto db = input ? lcf::LDB_Reader::Load(input) : nullptr;
		if (!db) return false;
		const char db_slot = db->system.font_id == lcf::rpg::System::Font_mincho ? '1' : '0';
		bool can_switch = false;
		std::ostringstream pages;
		auto scan = [&](const std::string& source, int event, int page, const auto& commands) {
			using Code = lcf::rpg::EventCommand::Code;
			char slot = '?';
			std::string slots;
			for (const auto& cmd : commands) {
				auto code = static_cast<Code>(cmd.code);
				if (code == Code::ChangeSystemGraphics) {
					char selected = '?';
					if (cmd.parameters.size() >= 2)
						selected = cmd.parameters[1] == lcf::rpg::System::Font_mincho ? '1' : '0';
					bool variable = cmd.parameters.size() > 3 && (cmd.parameters[2] == 1 || cmd.parameters[2] == 2);
					if (variable)
						slot = selected == db_slot ? db_slot : '?';
					else
						slot = cmd.string.empty() ? db_slot : selected;
					can_switch |= slot != db_slot;
				} else if (code == Code::ShowMessage || code == Code::END) {
					// RPGRewriter marks inserted pages and removed messages with parameter 1374.
					bool marked = !cmd.parameters.empty() && cmd.parameters.front() == 1374;
					if ((code == Code::ShowMessage && !marked) || (code == Code::END && marked))
						slots += slot;
				} else if (code == Code::Label || code == Code::Loop || code == Code::CallEvent ||
						code == Code::CallCommonEvent || code == Code::EasyRpg_TriggerEventAt || code == Code::EnemyEncounter ||
						code == Code::Maniac_CallCommand || code == Code::Maniac_JavaScript ||
						(cmd.code >= 20000 && code != Code::ShowMessage_2 && code != Code::Comment_2)) {
					slot = '?';
				}
				if (code == Code::Maniac_CallCommand || code == Code::Maniac_JavaScript) can_switch = true;
			}
			if (slots.find_first_of("01") != std::string::npos)
				pages << source << ' ' << event << ' ' << page << ' ' << slots << '\n';
		};
		for (const auto& event : db->commonevents) scan("Common", event.ID, 0, event.event_commands);
		for (const auto& troop : db->troops)
			for (const auto& page : troop.pages) scan("Troop", troop.ID, page.ID, page.event_commands);
		for (const auto& entry : *fs.ListDirectory()) {
			const auto& file = entry.first;
			if (file.size() < 8 || file.compare(0, 3, "map") || file.substr(file.size() - 4) != ".lmu") continue;
			auto stream = fs.OpenFile(entry.second.name);
			auto map = stream ? lcf::LMU_Reader::Load(stream) : nullptr;
			if (!map) return false;
			for (const auto& event : map->events)
				for (const auto& page : event.pages)
					scan(file.substr(0, file.size() - 4), event.ID, page.ID, page.event_commands);
		}
		out << "FONT " << (can_switch ? '?' : db_slot) << '\n';
		if (can_switch) out << pages.str();
		return static_cast<bool>(out);
	}

	FileRequestBinding system_request_id;
	FileRequestBinding save_request_id;
	FileRequestBinding map_request_id;
}

void Player::Init(std::vector<std::string> args) {
	auto measure = std::find(args.begin(), args.end(), "--measure-widths");
	if (measure != args.end()) {
		if (++measure == args.end() || measure->find_first_not_of("0123456789") != std::string::npos || measure->empty()) {
			std::cerr << "--measure-widths requires a numeric output encoding\n";
			exit(EXIT_FAILURE);
		}
		encoding = *measure;
		auto project = std::find(args.begin(), args.end(), "--project-path");
		auto language = std::find(args.begin(), args.end(), "--font-language");
		if (language != args.end() && (project == args.end() || ++language == args.end() || language->empty() || language->front() == '-')) {
			std::cerr << "--font-language requires a language code and --project-path\n";
			exit(EXIT_FAILURE);
		}
		auto masks = std::find(args.begin(), args.end(), "--glyph-masks");
		bool mincho = false;
		if (masks != args.end() && (++masks == args.end() ||
				(*masks != "0" && *masks != "1" && *masks != "default" && *masks != "stream"))) {
			exit(EXIT_FAILURE);
		}
		if (project != args.end()) {
			if (++project == args.end()) exit(EXIT_FAILURE);
			auto fs = FileFinder::Root().Create(FileFinder::MakeCanonical(*project, 0));
			if (!fs || !FileFinder::IsRPG2kProject(fs)) {
				std::cerr << "Invalid --project-path for font measurement\n";
				exit(EXIT_FAILURE);
			}
			FileFinder::SetGameFilesystem(fs);
			if (std::find(args.begin(), args.end(), "--message-font-slots") != args.end())
				exit(WriteMessageFontSlots(fs, std::cout) ? EXIT_SUCCESS : EXIT_FAILURE);
			translation.InitTranslations(language == args.end() ? std::string_view{} : *language);
			LoadFonts();
			if (masks != args.end() && (*masks == "default" || *masks == "stream")) {
				auto input = fs.OpenFile("RPG_RT.ldb");
				if (!input) exit(EXIT_FAILURE);
				if (!ReadDefaultFont(input, mincho)) {
					// Leave nonstandard databases to the regular liblcf reader.
					input.clear();
					input.seekg(0);
					auto db = lcf::LDB_Reader::Load(input);
					if (!db) exit(EXIT_FAILURE);
					mincho = db->system.font_id == lcf::rpg::System::Font_mincho;
				}
			}
		}
		if (masks != args.end()) {
			auto size = std::find(args.begin(), args.end(), "--glyph-size");
			if (*masks == "stream") {
				if (size != args.end()) exit(EXIT_FAILURE);
				exit(ServeGlyphs(mincho) ? EXIT_SUCCESS : EXIT_FAILURE);
			}
			int pixel_size = 0;
			if (size != args.end()) {
				if (++size == args.end() || (*size != "8" && *size != "10")) return exit(EXIT_FAILURE);
				pixel_size = std::stoi(*size);
			}
			exit(Font::WriteGlyphMasks(std::cin, std::cout, mincho || *masks == "1", pixel_size) ? EXIT_SUCCESS : EXIT_FAILURE);
		}
		exit(Font::WriteFontWidths(std::cin, std::cout) ? EXIT_SUCCESS : EXIT_FAILURE);
	}
	if (std::find(args.begin(), args.end(), "--detect-encoding") != args.end()) {
		exit(DetectEncodingFromCurrentDirectory());
	}

	lcf::LogHandler::SetHandler([](lcf::LogHandler::Level level, std::string_view message, lcf::LogHandler::UserData) {
		Output::Debug("lcf ({}): {}", lcf::LogHandler::kLevelTags.tag(level), message);
	});

	frames = 0;

	// Must be called before the first call to Output
	Graphics::Init();

#ifdef _WIN32
	SetConsoleOutputCP(65001);
#endif

	// First parse command line arguments
	arguments = args;
	auto cfg = ParseCommandLine();

	// Display a nice version string
	auto header = GetFullVersionString() + " started";
	Output::Debug("{}", header);
	for (auto& c : header)
		c = '=';
	Output::Debug("{}", header);

#if defined(_WIN32)
	WindowsUtils::InitMiniDumpWriter();
#endif

	Output::Debug("CLI: {}", command_line);

	Game_Clock::logClockInfo();
	if (rng_seed < 0) {
		Rand::SeedRandomNumberGenerator(time(NULL));
	} else {
		Rand::SeedRandomNumberGenerator(rng_seed);
	}

	Main_Data::Init();

	DisplayUi.reset();

	if(! DisplayUi) {
		DisplayUi = BaseUi::CreateUi(Player::screen_width, Player::screen_height, cfg);
	}

	Input::Init(cfg.input, replay_input_path, record_input_path);
	Input::AddRecordingData(Input::RecordingData::CommandLine, command_line);

	player_config = std::move(cfg.player);
	UpdateDebugFlag();

	last_auto_screenshot = Game_Clock::now();
}

void Player::Run() {
	Instrumentation::Init("EasyRPG-Player");

	Scene::Push(std::make_shared<Scene_Logo>());
	Graphics::UpdateSceneCallback();

	reset_flag = false;

	Game_Clock::ResetFrame(Game_Clock::now());

	// Main loop
#if defined(USE_LIBRETRO) || defined(__EMSCRIPTEN__)
	// emscripten implemented in main.cpp
	// libretro invokes the MainLoop through a retro_run-callback
#else
	while (Transition::instance().IsActive() || (Scene::instance && Scene::instance->type != Scene::Null)) {
		MainLoop();
	}
#endif
}

void Player::MainLoop() {
	static uint32_t maniac_draw_counter = 0;
	static bool maniac_skip_draw = false;
	if (!IsPatchManiac() || !Main_Data::game_system) maniac_skip_draw = false;
	Instrumentation::FrameScope iframe;

	const auto frame_time = Game_Clock::now();
#ifdef PLAYER_WEB
	// Only the leading client gives up a small fraction of wall time. The
	// normal input update restores the user's speed setting after the clock
	// is sampled. No input or simulation index is skipped.
	if (Game_Netplay::InLiveMatch()) {
		const int ahead = EM_ASM_INT({ return Module.netplay?.peerBufferedFrames?.() ?? 0; });
		Game_Clock::SetGameSpeedFactor(1.0f - 0.01f * std::clamp(ahead - 2, 0, 6));
	}
#endif
	Game_Clock::OnNextFrame(frame_time);

	Player::UpdateInput();

	if (!DisplayUi->ProcessEvents()) {
		Scene::PopUntil(Scene::Null);
		Player::Exit();
		return;
	}

	if (DisplayUi->IsFocusPaused()) return;

#ifdef PLAYER_WEB
	// A browser refresh need not coincide with a game tick. Keep replay,
	// movie, netplay and transition presentation on the original path.
	const auto ordinary_map = [] {
		return IsPatchManiac() && Scene::instance && Scene::instance->type == Scene::Map
			&& !game_config.NetplayActive() && !Game_Netplay::InMatch() && !Game_Netplay::HasPendingTerminalPresentation()
			&& !Scene::IsAsyncPending() && !AsyncHandler::IsGraphicFilePending()
			&& Main_Data::game_screen && !Main_Data::game_screen->IsMoviePlaying()
			&& !EM_ASM_INT({ return Number(!!(Module.replayCheckpoint || Module.captureVideoFrame || Module.replayInput)); });
	};
	const bool paced_map = ordinary_map() && Game_Clock::GetGameSpeedFactor() == 1.0f;
	// A late animation callback may be followed immediately by another
	// callback. Avoid running two map updates back-to-back and then waiting
	// almost two refreshes. Leave all elapsed time in the accumulator.
	static Game_Clock::time_point last_map_update{};
	static int last_map_fps = 0;
	const bool defer_tick = paced_map && last_map_fps == Game_Clock::GetTargetGameFps()
		&& frame_time - last_map_update < Game_Clock::GetTargetGameTimeStep() * 3 / 4;
	last_map_fps = 0;
	auto input_slice_start = frame_time;
	bool show_local_change = false;
#else
	constexpr bool defer_tick = false;
#endif
	int num_updates = 0;
	while (!defer_tick && (Game_Clock::NextGameTimeStep() ||
			(num_updates == 1 && game_config.NetplayActive() &&
				Game_Clock::now() - frame_time < Game_Clock::GetTargetGameTimeStep() / 2 &&
				Game_Netplay::TakeCatchUpTick()))) {
		if (num_updates > 0) {
#ifdef PLAYER_WEB
			// This worker also receives network input. When several map ticks
			// are due, drain browser events between batches without forcing a
			// redraw or waiting for the next animation frame.
			if (Game_Netplay::InLiveMatch() &&
					Game_Clock::now() - input_slice_start >= 2 * Game_Clock::GetTargetGameTimeStep()) {
				emscripten_sleep(0);
				input_slice_start = Game_Clock::now();
			}
#endif
			Player::UpdateInput();

			if (!DisplayUi->ProcessEvents()) {
				Scene::PopUntil(Scene::Null);
				Player::Exit();
				return;
			}
		}

		if (DisplayUi->IsFocusPaused()) break;

		Scene::old_instances.clear();
#if defined(_WIN32) && defined(HAVE_NLOHMANN_JSON)
		Game_Netplay::V2::Pump();
#endif
#ifdef PLAYER_WEB
		if (game_config.NetplayActive()) show_local_change |= Game_Netplay::TakeLocalInputChange();
#endif
		Scene::instance->MainFunction();

		Graphics::GetMessageOverlay().Update();

		// Advance after each logical frame; extra host refreshes retain this decision.
		if (IsPatchManiac() && Main_Data::game_system) {
			maniac_skip_draw = (maniac_draw_counter & Main_Data::game_system->GetManiacFrameSkipMask()) != 0;
			if (maniac_skip_draw) maniac_draw_counter = 0;
			else ++maniac_draw_counter;
		} else {
			maniac_skip_draw = false;
		}

		++num_updates;
#ifdef PLAYER_WEB
		// Once the new local buttons have reached projection, present them
		// instead of hiding the response behind a long catch-up batch.
		// Leave the remaining elapsed time in the normal accumulator.
		if (show_local_change && !maniac_skip_draw &&
				Game_Clock::now() - frame_time >= Game_Clock::GetTargetGameTimeStep()) break;
		// Yield after a costly catch-up burst. Do not consume the next
		// timestep, reset the clock, or skip any interpreter commands.
		if (num_updates >= 2 && paced_map && ordinary_map()
				&& Game_Clock::now() - frame_time >= Game_Clock::GetTargetGameTimeStep()) break;
#endif
	}
	if (num_updates == 0) {
		// If no logical frames ran, we need to update the system keys only.
		Input::UpdateSystem();
	}

	Cache::UpdatePicturePreload();
#ifdef PLAYER_WEB
	static bool reusable_map_frame = false;
	const bool reusable = paced_map && ordinary_map() && !DisplayUi->RenderFps()
		&& !Graphics::GetMessageOverlay().NeedsPresentation();
	if (reusable && num_updates == 1 && !maniac_skip_draw) {
		last_map_update = frame_time;
		last_map_fps = Game_Clock::GetTargetGameFps();
	}
	if (!maniac_skip_draw && !EM_ASM_INT({ return Number(!!Module.replayCheckpoint); })) {
		if (num_updates || !reusable || !reusable_map_frame) Player::Draw();
		else Graphics::Update();
		reusable_map_frame = reusable;
	} else {
		reusable_map_frame = false;
	}
#else
	if (!maniac_skip_draw) Player::Draw();
#endif

	Scene::old_instances.clear();

	if (!Transition::instance().IsActive() && Scene::instance->type == Scene::Null) {
		Exit();
		return;
	}

	if (Player::player_config.automatic_screenshots.Get() && FileFinder::Game()) {
		auto diff = std::chrono::duration_cast<std::chrono::seconds>(Game_Clock::now() - last_auto_screenshot);
		if (diff.count() >= Player::player_config.automatic_screenshots_interval.Get()) {
			last_auto_screenshot = Game_Clock::now();
			Output::TakeScreenshot(true);
		}
	}

	auto frame_limit = DisplayUi->GetFrameLimit();
	if (frame_limit == Game_Clock::duration()) {
		return;
	}

	// Still time after graphic update? Yield until it's time for next one.
	auto now = Game_Clock::now();
	auto next = frame_time + frame_limit;
	if (Game_Clock::now() < next) {
		iframe.End();
		Game_Clock::SleepFor(next - now);
	}
}

void Player::SetFrameSkip(int percentage) {
	frame_draw_percentage = percentage;
	frame_draw_accumulator = 0;
}

void Player::Pause() {
	Audio().BGM_Pause();
}

void Player::Resume() {
	Input::ResetKeys();
	Audio().BGM_Resume();
	Game_Clock::ResetFrame(Game_Clock::now());
}

void Player::UpdateInput() {
	// Input Logic:
	if (Input::IsSystemTriggered(Input::TOGGLE_FPS)) {
		DisplayUi->ToggleShowFps();
	}
	if (Input::IsSystemTriggered(Input::TAKE_SCREENSHOT)) {
		Output::TakeScreenshot();
	}
	if (Input::IsSystemTriggered(Input::SHOW_LOG)) {
		Output::ToggleLog();
	}
	if (Input::IsSystemTriggered(Input::TOGGLE_ZOOM)) {
		DisplayUi->ToggleZoom();
	}
	auto speed = 1.0f;
	if (Input::IsSystemPressed(Input::FAST_FORWARD_A)) {
		speed = static_cast<float>(Input::GetInputSource()->GetConfig().speed_modifier_a.Get());
	}
	if (Input::IsSystemPressed(Input::FAST_FORWARD_B)) {
		speed = static_cast<float>(Input::GetInputSource()->GetConfig().speed_modifier_b.Get());
	}
	Game_Clock::SetGameSpeedFactor(Game_Netplay::InMatch() ? 1.0f : speed);

	if (Main_Data::game_quit) {
		reset_flag |= Main_Data::game_quit->ShouldQuit();
	}
}

void Player::Update(bool update_scene) {
	std::shared_ptr<Scene> old_instance = Scene::instance;

	if (exit_flag) {
		Scene::PopUntil(Scene::Null);
	} else if (reset_flag && !Scene::IsAsyncPending()) {
		reset_flag = false;
		if (Scene::ReturnToTitleScene()) {
			// Fade out music and stop sound effects before returning
			Main_Data::game_system->BgmFade(800);
			Audio().SE_Stop();
			// Do not update this scene until it's properly set up in the next main loop
			update_scene = false;
		}
	}

	if (update_scene) {
		IncFrame();
	}

	Audio().Update();
	Input::Update();
	if (Scene::instance->type == Scene::Map) {
		static_cast<Scene_Map*>(Scene::instance.get())->UpdateManiacLoadDelay();
	}

	// Game events can query full screen status and change their behavior, so this needs to
	// be a game key and not a system key.
	if (Input::IsTriggered(Input::TOGGLE_FULLSCREEN)
			&& (!Main_Data::game_system || !Main_Data::game_system->IsManiacFeatureDisabled(8))) {
		DisplayUi->ToggleFullscreen();
	}

	if (Main_Data::game_quit) {
		Main_Data::game_quit->Update();
	}

	auto& transition = Transition::instance();

	if (transition.IsActive()) {
		transition.Update();
	} else {
		// If we aren't waiting on a transition, but we are waiting for scene delay.
		Scene::instance->UpdateDelayFrames();
	}

	if (update_scene) {
		if (Main_Data::game_ineluki) {
			Main_Data::game_ineluki->Update();
		}
		if (Main_Data::game_dynrpg) {
			Main_Data::game_dynrpg->OnFrame(Scene::instance->type);
		}
		RuntimePatches::OnUpdate();
		Scene::instance->Update();
	}

#if defined(__ANDROID__) && !defined(USE_LIBRETRO)
	EpAndroid::invoke();
#endif
}

void Player::Draw() {
	Graphics::Update();

	frame_draw_accumulator += frame_draw_percentage;
	if (frame_draw_accumulator >= 100) {
		frame_draw_accumulator -= 100;
		Graphics::Draw(*DisplayUi->GetDisplaySurface());
	}

	DisplayUi->UpdateDisplay();
}

void Player::IncFrame() {
	++frames;
	if (Main_Data::game_system) {
		Main_Data::game_system->IncFrameCounter();
	}
}

int Player::GetFrames() {
	return frames;
}

void Player::Exit() {
	if (DisplayUi && IsPatchManiac())
		DisplayUi->SaveManiacVideoDefaults();
	if (player_config.settings_autosave.Get()) {
		Scene_Settings::SaveConfig(true);
	}

	Graphics::UpdateSceneCallback();
	Player::ResetGameObjects();
	Font::Dispose();
	Graphics::Quit();
	Output::Quit();
	FileFinder::Quit();
	DisplayUi.reset();
}

Game_Config Player::ParseCommandLine() {
	debug_flag = false;
	maniac_testplay_selector = 0;
	maniac_rshift_message = false;
	Game_Clock::SetTargetGameFps(DEFAULT_FPS);
	startup_debug_flag = false;
	hide_title_flag = false;
	skip_logo_flag = false;
	exit_flag = false;
	reset_flag = false;
	load_game_id = -1;
	party_x_position = -1;
	party_y_position = -1;
	start_map_id = -1;
	no_rtp_flag = false;
	no_audio_flag = false;
	is_easyrpg_project = false;
	Game_Battle::battle_test.enabled = false;

	std::stringstream ss;
	for (size_t i = 1; i < arguments.size(); ++i) {
		ss << arguments[i] << " ";
	}
	command_line = ss.str();

	CmdlineParser cp(arguments);
	auto cfg = Game_Config::Create(cp);

	bool battletest_handled = false;

	FileFinder::SetSaveFilesystem({});

	cp.Rewind();
	if (!cp.Done()) {
		// BattleTest argument handling in a RPG_RT compatible way is very ugly because the arguments do not follow
		// directly. Try to parse it and afterwards rewind the parser to parse the rest.
		CmdlineArg arg;
		long li_value = 0;

		// Legacy BattleTest handling: When BattleTest is argument 1, then the values are:
		// - arg4: troop_id
		// - arg5-7: formation, condition, terrain_id (2k3 only)
		// - arg2-3 are unrelated ("ShowTitle Window")
		if (cp.ParseNext(arg, 6, {"battletest"})) {
			Game_Battle::battle_test.enabled = true;
			Game_Battle::battle_test.troop_id = 0;

			// Starting from 3 to reach arg4 from arg1
			if (arg.NumValues() >= 3) {
				if (arg.ParseValue(2, li_value)) {
					Game_Battle::battle_test.troop_id = li_value;
				}
			}

			if (arg.NumValues() >= 6) {
				if (arg.ParseValue(3, li_value)) {
					Game_Battle::battle_test.formation = static_cast<lcf::rpg::System::BattleFormation>(li_value);
				}
				if (arg.ParseValue(4, li_value)) {
					Game_Battle::battle_test.condition = static_cast<lcf::rpg::System::BattleCondition>(li_value);
				}
				if (arg.ParseValue(5, li_value)) {
					Game_Battle::battle_test.terrain_id = static_cast<lcf::rpg::System::BattleFormation>(li_value);
				}
			}

			battletest_handled = true;
		}
	}

	cp.Rewind();
	while (!cp.Done()) {
		CmdlineArg arg;
		long li_value = 0;
		if (cp.ParseNext(arg, 0, "window")) {
			// Legacy RPG_RT argument - window
			cfg.video.fullscreen.Set(false);
			continue;
		}
		if (cp.ParseNext(arg, 0, {"testplay", "--test-play"})) {
			// Legacy RPG_RT argument - testplay
			startup_debug_flag = true;
			continue;
		}
		if (cp.ParseNext(arg, 0, "--skip-logo")) {
			skip_logo_flag = true;
			continue;
		}
		if (cp.ParseNext(arg, 0, {"hidetitle", "--hide-title"})) {
			// Legacy RPG_RT argument - hidetitle
			hide_title_flag = true;
			continue;
		}
		if(!battletest_handled && cp.ParseNext(arg, 4, {"battletest", "--battle-test"})) {
			// Legacy RPG_RT argument - battletest
			Game_Battle::battle_test.enabled = true;
			Game_Battle::battle_test.troop_id = 0;

			if (arg.NumValues() > 0) {
				if (arg.ParseValue(0, li_value)) {
					Game_Battle::battle_test.troop_id = li_value;
				}
			}

			if (arg.NumValues() >= 4) {
				// 2k3 passes formation, condition and terrain_id as args 5-7
				if (arg.ParseValue(1, li_value)) {
					Game_Battle::battle_test.formation = static_cast<lcf::rpg::System::BattleFormation>(li_value);
				} else {
					// When the argument is not a number, args5-7 were likely not specified and are something different
					// Rewind to prevent losing other args
					cp.RewindBy(3);
					continue;
				}

				if (arg.ParseValue(2, li_value)) {
					Game_Battle::battle_test.condition = static_cast<lcf::rpg::System::BattleCondition>(li_value);
				}
				if (arg.ParseValue(3, li_value)) {
					Game_Battle::battle_test.terrain_id = static_cast<lcf::rpg::System::BattleFormation>(li_value);
				}
			} else if (arg.NumValues() >= 2) {
				// Only troop-id was provided: Rewind to prevent losing other args
				cp.RewindBy(arg.NumValues() - 1);
			}
			continue;
		}
		if (cp.ParseNext(arg, 1, "--project-path") && arg.NumValues() > 0) {
			if (arg.NumValues() > 0) {
				auto gamefs = FileFinder::Root().Create(FileFinder::MakeCanonical(arg.Value(0), 0));
				if (!gamefs) {
					Output::Error("Invalid --project-path {}", arg.Value(0));
				}
				FileFinder::SetGameFilesystem(gamefs);
			}
			continue;
		}
		if (cp.ParseNext(arg, 1, "--language-path") && arg.NumValues() > 0) {
			if (arg.NumValues() > 0) {
				auto langfs = FileFinder::Root().Create(FileFinder::MakeCanonical(arg.Value(0), 0));
				if (!langfs) {
					Output::Error("Invalid --language-path {}", arg.Value(0));
				}
				FileFinder::SetLanguageFilesystem(langfs);
			}
			continue;
		}
		if (cp.ParseNext(arg, 1, "--save-path")) {
			if (arg.NumValues() > 0) {
				auto savefs = FileFinder::Root().Create(FileFinder::MakeCanonical(arg.Value(0), 0));
				if (!savefs) {
					Output::Error("Invalid --save-path {}", arg.Value(0));
				}
				FileFinder::SetSaveFilesystem(savefs);
			}
			continue;
		}
		if (cp.ParseNext(arg, 1, "--load-game-id")) {
			if (arg.ParseValue(0, li_value)) {
				load_game_id = li_value;
			}
			continue;
		}
		/*else if (*it == "--load-game") {
			// load game by filename
		}
		else if (*it == "--database") {
			// overwrite database file
		}
		else if (*it == "--map-tree") {
			// overwrite map tree file
		}
		else if (*it == "--start-map") {
			// overwrite start map by filename
		}*/
		if (cp.ParseNext(arg, 1, "--seed")) {
			if (arg.ParseValue(0, li_value) && li_value > 0) {
				rng_seed = li_value;
			}
			continue;
		}
		if (cp.ParseNext(arg, 1, "--start-map-id")) {
			if (arg.ParseValue(0, li_value)) {
				start_map_id = li_value;
			}
			continue;
		}
		if (cp.ParseNext(arg, 2, "--start-position")) {
			if (arg.ParseValue(0, li_value)) {
				party_x_position = li_value;
			}
			if (arg.ParseValue(1, li_value)) {
				party_y_position = li_value;
			}
			continue;
		}
		if (cp.ParseNext(arg, 4, "--start-party")) {
			for (int i = 0; i < arg.NumValues(); ++i) {
				if (arg.ParseValue(i, li_value)) {
					party_members.push_back(li_value);
				}
			}
			continue;
		}
		if (cp.ParseNext(arg, 1, "--record-input")) {
			if (arg.NumValues() > 0) {
				record_input_path = arg.Value(0);
			}
			continue;
		}
		if (cp.ParseNext(arg, 1, "--replay-input")) {
			if (arg.NumValues() > 0) {
				replay_input_path = arg.Value(0);
			}
			continue;
		}
		if (cp.ParseNext(arg, 1, "--encoding")) {
			if (arg.NumValues() > 0) {
				forced_encoding = arg.Value(0);
			}
			continue;
		}
		if (cp.ParseNext(arg, 0, {"--no-audio", "--disable-audio"})) {
			no_audio_flag = true;
			continue;
		}
		if (cp.ParseNext(arg, 0, {"--no-rtp", "--disable-rtp"})) {
			no_rtp_flag = true;
			continue;
		}
		if (cp.ParseNext(arg, 1, "--rtp-path")) {
			if (arg.NumValues() > 0) {
				rtp_path = arg.Value(0);
			}
			continue;
		}
		if (cp.ParseNext(arg, 0, "--no-log-color")) {
			Output::SetTermColor(false);
			continue;
		}
		if (cp.ParseNext(arg, 1, "--language")) {
			if (arg.NumValues() > 0) {
				startup_language = arg.Value(0);
				if (startup_language == "default") {
					startup_language.clear();
				}
			}
			continue;
		}
		if (cp.ParseNext(arg, 0, "--version", 'v')) {
			std::cout << GetFullVersionString() << std::endl;
			exit(0);
			break;
		}
		if (cp.ParseNext(arg, 0, {"--help", "/?"}, 'h')) {
			PrintUsage();
			exit(0);
			break;
		}
#ifdef __EMSCRIPTEN__
		if (cp.ParseNext(arg, 1, "--game")) {
			if (arg.NumValues() > 0) {
				emscripten_game_name = arg.Value(0);
			}
			continue;
		}
#endif
		cp.SkipNext();
	}

	return cfg;
}

void Player::UpdateDebugFlag() {
	debug_flag = IsPatchManiac() && maniac_testplay_selector > 0
		? maniac_testplay_selector - 1 : startup_debug_flag || player_config.extra_force_testplay.Get();
}

void Player::SetTargetFps(int fps) {
	if (DisplayUi) DisplayUi->SetFrameLimit(fps);
}

void Player::CreateGameObjects() {
	// Parse game specific settings
	CmdlineParser cp(arguments);
	game_config = Game_ConfigGame();
	game_config.Initialize(cp);

	// Reinit MIDI
	MidiDecoder::Reset();

	// Load the meta information file.
	// Note: This should eventually be split across multiple folders as described in Issue #1210
	std::string meta_file = FileFinder::Game().FindFile(META_NAME);
	meta.reset(new Meta(meta_file));

	// Guess non-standard extensions (for the DB) before loading the encoding
	GuessNonStandardExtensions();

	GetEncoding();
	escape_symbol = lcf::ReaderUtil::Recode("\\", encoding);
	if (escape_symbol.empty()) {
		Output::Error("Invalid encoding: {}.", encoding);
	}
	escape_char = Utils::DecodeUTF32(Player::escape_symbol).front();

	// Special handling for games with altered files
	FileFinder::SetGameFilesystem(HookFilesystem::Detect(FileFinder::Game()));

	// Check for translation-related directories and load language names.
	translation.InitTranslations();

	std::string game_path = FileFinder::GetFullFilesystemPath(FileFinder::Game());
	std::string save_path = FileFinder::GetFullFilesystemPath(FileFinder::Save());
	shared_game_and_save_directory = (game_path == save_path);

	if (shared_game_and_save_directory) {
		Output::DebugStr("Game and Save Directory:");
		FileFinder::DumpFilesystem(FileFinder::Game());
	} else {
		Output::Debug("Game Directory:");
		FileFinder::DumpFilesystem(FileFinder::Game());
		Output::Debug("SaveDirectory:", save_path);
		FileFinder::DumpFilesystem(FileFinder::Save());
	}

	LoadDatabase();

	bool no_rtp_warning_flag = false;
	Player::has_custom_resolution = false;
	game_config.maniac_pf = false;
	game_config.maniac_steps_per_frame = 0;
	{ // Scope lifetime of variables for ini parsing
		std::string ini_file = FileFinder::Game().FindFile(INI_NAME);

		auto ini_stream = FileFinder::Game().OpenInputStream(ini_file, std::ios_base::in);
		if (ini_stream) {
			lcf::INIReader ini(ini_stream);
			if (ini.ParseError() != -1) {
				auto title = ini.Get("RPG_RT", "GameTitle", GAME_TITLE);
				game_title = lcf::ReaderUtil::Recode(title, encoding);
				no_rtp_warning_flag = ini.Get("RPG_RT", "FullPackageFlag", "0") == "1" ? true : no_rtp_flag;
				// Windows long is signed 32-bit. Read the full profile UINT
				// range before interpreting StepsPerFrame as a signed int32.
				const auto runtime_integer = [&](const char* key) {
					const std::string value(ini.Get("RPG_RT", key, "0"));
					std::string_view digits(value);
					if (!digits.empty() && (digits.front() == '+' || digits.front() == '-')) digits.remove_prefix(1);
					const int base = digits.size() >= 2 && digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X') ? 16 : 10;
					return static_cast<uint32_t>(std::strtoull(value.c_str(), nullptr, base));
				};
				game_config.maniac_pf = runtime_integer("pf") != 0;
				const uint32_t steps = runtime_integer("StepsPerFrame");
				static_assert(sizeof(steps) == sizeof(game_config.maniac_steps_per_frame));
				std::memcpy(&game_config.maniac_steps_per_frame, &steps, sizeof(steps));
				if (ini.HasValue("RPG_RT", "WinW") || ini.HasValue("RPG_RT", "WinH")) {
					Player::screen_width = ini.GetInteger("RPG_RT", "WinW", SCREEN_TARGET_WIDTH);
					Player::screen_height = ini.GetInteger("RPG_RT", "WinH", SCREEN_TARGET_HEIGHT);
					Player::has_custom_resolution = true;
				}
			}
		}
	}

	UpdateTitle(game_title);

	if (no_rtp_warning_flag) {
		Output::Debug("Game does not need RTP (FullPackageFlag=1)");
	}

	// ExFont parsing
	Cache::exfont_custom.clear();
	// Check for bundled ExFont
	auto exfont_stream = FileFinder::OpenImage("Font", "ExFont");
	if (!exfont_stream) {
		// Backwards compatible with older Player versions
		exfont_stream = FileFinder::OpenImage(".", "ExFont");
	}

	int& engine = game_config.engine;
	std::unordered_map<Game_Constants::ConstantType, int32_t> game_constant_overrides;

#ifndef __EMSCRIPTEN__
	// Attempt reading ExFont and version information from RPG_RT.exe (not supported on Emscripten)
	std::unique_ptr<EXEReader> exe_reader;
	const auto exe_file = game_config.engine_path.Get().empty() ? EXE_NAME : game_config.engine_path.Get();
	if (!game_config.engine_path.Get().empty()) {
		Output::Debug("Using specified .EXE '{}' for engine detection", exe_file);
	}
	auto exeis = FileFinder::Game().OpenFile(exe_file);

	if (exeis) {
		exe_reader.reset(new EXEReader(std::move(exeis)));
		Cache::exfont_custom = exe_reader->GetExFont();

		if (engine == EngineNone) {
			auto version_info = exe_reader->GetFileInfo();
			version_info.Print();
			int maniac_patch_version;
			engine = version_info.GetEngineType(maniac_patch_version);
			if (!game_config.patch_override) {
				game_config.patch_maniac.Set(maniac_patch_version);
			}
		}

		game_constant_overrides = exe_reader->GetOverriddenGameConstants();

		if (engine == EngineNone) {
			Output::Debug("Unable to detect version from exe");
		}
	} else {
		Output::Debug("Cannot find RPG_RT");
	}
#endif

	if (exfont_stream) {
		Output::Debug("Using custom ExFont: {}", FileFinder::GetPathInsideGamePath(exfont_stream.GetName()));
		Cache::exfont_custom = Utils::ReadStream(exfont_stream);
	}

	if (engine == EngineNone) {
		if (lcf::Data::system.ldb_id == 2003) {
			engine = EngineRpg2k3;
			if (!FileFinder::Game().FindFile("ultimate_rt_eb.dll").empty()) {
				engine |= EngineEnglish | EngineMajorUpdated;
			}
		} else {
			engine = EngineRpg2k;
			if (lcf::Data::data.version >= 1) {
				engine |= EngineEnglish | EngineMajorUpdated;
			}
		}
		if (!(engine & EngineMajorUpdated)) {
			if (FileFinder::IsMajorUpdatedTree()) {
				engine |= EngineMajorUpdated;
			}
		}
	}

	Output::Debug("Engine configured as: 2k={} 2k3={} MajorUpdated={} Eng={}", Player::IsRPG2k(), Player::IsRPG2k3(), Player::IsMajorUpdatedVersion(), Player::IsEnglish());

	Main_Data::filefinder_rtp = std::make_unique<FileFinder_RTP>(no_rtp_flag, no_rtp_warning_flag, rtp_path);

	if (!game_config.patch_override) {
		if (!FileFinder::Game().FindFile("harmony.dll").empty()) {
			game_config.patch_key_patch.Set(true);
		}

		if (!FileFinder::Game().FindFile("dynloader.dll").empty()) {
			game_config.patch_dynrpg.Set(true);
			Output::Debug("This game uses DynRPG. Depending on the plugins used it will not run properly.");
		}

		if (!FileFinder::Game().FindFile("accord.dll").empty() && !Player::IsPatchManiac()) {
			game_config.patch_maniac.Set(1);
		}

		if (!FileFinder::Game().FindFile(DESTINY_DLL).empty()) {
			game_config.patch_destiny.Set(true);
		}

		if (!FileFinder::Game().FindFile("warp.dll").empty()) {
			game_config.patch_powermode.Set(true);
		}
	}

	if (game_config.patch_better_aep.Get()) {
		// BetterAEP skips the built-in title so a map can draw a custom one
		game_config.new_game.Set(true);
	}

	game_config.PrintActivePatches();
	if (IsPatchManiac()) {
		int fullscreen_override = -1;
		for (const auto& arg : arguments) {
			if (arg == "--window" || arg == "Window") fullscreen_override = 0;
			else if (arg == "--fullscreen" || arg == "FullScreen") fullscreen_override = 1;
		}
		DisplayUi->LoadManiacVideoDefaults(fullscreen_override);
	}

	ResetGameObjects();

	if (!game_constant_overrides.empty()) {
		for (auto it = game_constant_overrides.begin(); it != game_constant_overrides.end();++it) {
			Main_Data::game_constants->OverrideGameConstant(it->first, it->second);
		}
		Main_Data::game_constants->PrintActiveOverrides();
	}

	LoadFonts();

	if (Player::IsPatchKeyPatch()) {
		Main_Data::game_ineluki->ExecuteScriptList(FileFinder::Game().FindFile("autorun.script"));
	}

	if (Player::IsPatchDestiny()) {
		Main_Data::game_destiny->Load();
	}
}

void Player::UpdateTitle(std::string new_game_title) {
	if (!game_title.empty() && game_title != new_game_title) {
		if (game_title_original == new_game_title) {
			game_title_original = "";
		} else {
			game_title_original = game_title;
		}
		game_title = new_game_title;
	}

	std::stringstream title;
	if (!game_title.empty()) {
		Output::Debug("Loading game {}", game_title);
		title << new_game_title << " - ";
		Input::AddRecordingData(Input::RecordingData::GameTitle, game_title);
	} else {
		Output::Debug("Could not read game title.");
	}
	title << GAME_TITLE;
	DisplayUi->SetTitle(title.str());
}

bool Player::ChangeResolution(int width, int height) {
	if (!DisplayUi->ChangeDisplaySurfaceResolution(width, height)) {
		Output::Warning("Resolution change to {}x{} failed", width, height);
		return false;
	}

	Player::screen_width = width;
	Player::screen_height = height;
	Player::menu_offset_x = std::max<int>((Player::screen_width - MENU_WIDTH) / 2, 0);
	Player::menu_offset_y = std::max<int>((Player::screen_height - MENU_HEIGHT) / 2, 0);
	Player::message_box_offset_x = std::max<int>((Player::screen_width - MENU_WIDTH) / 2, 0);

	Graphics::GetMessageOverlay().OnResolutionChange();

	if (Main_Data::game_quit) {
		Main_Data::game_quit->OnResolutionChange();
	}

	Output::Debug("Resolution changed to {}x{}", width, height);
	return true;
}

void Player::RestoreBaseResolution() {
	if (Player::screen_width == SCREEN_TARGET_WIDTH && Player::screen_height == SCREEN_TARGET_HEIGHT) {
		return;
	}

	if (!Player::ChangeResolution(SCREEN_TARGET_WIDTH, SCREEN_TARGET_HEIGHT)) {
		// Considering that this is the base resolution this should never fail
		Output::Error("Failed restoring base resolution");
	}
}

void Player::ResetGameObjects() {
	// The init order is important
	ManiacPatch::GlobalSave::Save(true);

	Main_Data::Cleanup();

	Main_Data::game_constants = std::make_unique<Game_Constants>();

	Main_Data::game_switches = std::make_unique<Game_Switches>();
	Main_Data::game_switches->SetLowerLimit(lcf::Data::switches.size());

	auto [min_var, max_var] = Main_Data::game_constants->GetVariableLimits();

	Main_Data::game_variables = std::make_unique<Game_Variables>(min_var, max_var);
	Main_Data::game_variables->SetLowerLimit(lcf::Data::variables.size());

	Main_Data::game_strings = std::make_unique<Game_Strings>();
	Main_Data::game_maniac_self_variables = std::make_unique<Game_ManiacSelfVariables>();

	// 清空消息历史记录
	Game_Message::ClearMessageHistory();

	// Prevent a crash when Game_Map wants to reset the screen content
	// because Setup() modified pictures array
	Main_Data::game_screen = std::make_unique<Game_Screen>();
	Main_Data::game_pictures = std::make_unique<Game_Pictures>();
	Main_Data::game_windows = std::make_unique<Game_Windows>();

	Main_Data::game_actors = std::make_unique<Game_Actors>();

	Game_Map::Init();

	Main_Data::game_system = std::make_unique<Game_System>();
	Main_Data::game_targets = std::make_unique<Game_Targets>();
	Main_Data::game_enemyparty = std::make_unique<Game_EnemyParty>();
	Main_Data::game_party = std::make_unique<Game_Party>();
	Main_Data::game_player = std::make_unique<Game_Player>();
	Main_Data::game_quit = std::make_unique<Game_Quit>();
	Main_Data::game_switches_global = std::make_unique<Game_Switches>();
	Main_Data::game_variables_global = std::make_unique<Game_Variables>(min_var, max_var);
	Main_Data::game_strings_global = std::make_unique<Game_Strings>();
	Main_Data::game_dynrpg = std::make_unique<Game_DynRpg>();
	Main_Data::game_ineluki = std::make_unique<Game_Ineluki>();
	Main_Data::game_destiny = std::make_unique<Game_Destiny>();

	Game_Clock::ResetFrame(Game_Clock::now());

	Main_Data::game_system->ReloadSystemGraphic();

	RuntimePatches::OnResetGameObjects();

	Input::ResetMask();

	// Reset SetGameOption global settings
	// Differs from Maniac Patch which simply keeps them upon reset
	Player::SetFrameSkip(100);
	Game_Clock::SetTargetGameFps(DEFAULT_FPS);
}

static bool DefaultLmuStartFileExists(const FilesystemView& fs) {
	// Compute map_id based on command line.
	int map_id = Player::start_map_id == -1 ? lcf::Data::treemap.start.party_map_id : Player::start_map_id;
	std::string mapName = Game_Map::ConstructMapName(map_id, false);

	// Now see if the file exists.
	return !fs.FindFile(mapName).empty();
}

void Player::GuessNonStandardExtensions() {
	// Check all conditions, but check the remap last (since it is potentially slower).
	FileExtGuesser::RPG2KNonStandardFilenameGuesser rpg2kRemap;
	if (!FileFinder::IsRPG2kProject(FileFinder::Game()) &&
		!FileFinder::IsEasyRpgProject(FileFinder::Game())) {

		rpg2kRemap = FileExtGuesser::GetRPG2kProjectWithRenames(FileFinder::Game());
		if (rpg2kRemap.Empty()) {
			// Unlikely to happen because of the game browser only launches valid games
			Output::Error("{}\n\n{}\n\n{}\n\n{}","No valid game was found.",
				"EasyRPG must be run from a game folder containing\nRPG_RT.ldb and RPG_RT.lmt.",
				"This engine only supports RPG Maker 2000 and 2003\ngames.",
				"RPG Maker XP, VX, VX Ace and MV are NOT supported.");
		}
	}

	// At this point we haven't yet determined if this is an easyrpg project or not.
	// There are several ways to handle this, but we just put 'is_easyrpg_project' in the header
	// and calculate it here.
	// Try loading EasyRPG project files first, then fallback to normal RPG Maker
	std::string edb = FileFinder::Game().FindFile(DATABASE_NAME_EASYRPG);
	std::string emt = FileFinder::Game().FindFile(TREEMAP_NAME_EASYRPG);
	is_easyrpg_project = !edb.empty() && !emt.empty();

	// Non-standard extensions only apply to non-EasyRPG projects
	if (!is_easyrpg_project && !rpg2kRemap.Empty()) {
		fileext_map = rpg2kRemap.guessExtensions(*meta);
	} else {
		fileext_map = FileExtGuesser::RPG2KFileExtRemap();
	}
}

void Player::LoadDatabase() {
	// Load lcf::Database
	lcf::Data::Clear();

	if (is_easyrpg_project) {
		std::string edb = FileFinder::Game().FindFile(DATABASE_NAME_EASYRPG);
		auto edb_stream = FileFinder::Game().OpenInputStream(edb, std::ios_base::in);
		if (!edb_stream) {
			Output::Error("Error loading {}", DATABASE_NAME_EASYRPG);
			return;
		}

		auto db = lcf::LDB_Reader::LoadXml(edb_stream);
		if (!db) {
			Output::ErrorStr(lcf::LcfReader::GetError());
			return;
		} else {
			lcf::Data::data = std::move(*db);
		}

		std::string emt = FileFinder::Game().FindFile(TREEMAP_NAME_EASYRPG);
		auto emt_stream = FileFinder::Game().OpenInputStream(emt, std::ios_base::in);
		if (!emt_stream) {
			Output::Error("Error loading {}", TREEMAP_NAME_EASYRPG);
			return;
		}

		auto treemap = lcf::LMT_Reader::LoadXml(emt_stream);
		if (!treemap) {
			Output::ErrorStr(lcf::LcfReader::GetError());
		} else {
			lcf::Data::treemap = std::move(*treemap);
		}
	} else {
		// Retrieve the appropriately-renamed files.
		std::string ldb_name = fileext_map.MakeFilename(RPG_RT_PREFIX, SUFFIX_LDB);
		std::string ldb = FileFinder::Game().FindFile(ldb_name);
		std::string lmt_name = fileext_map.MakeFilename(RPG_RT_PREFIX, SUFFIX_LMT);
		std::string lmt = FileFinder::Game().FindFile(lmt_name);

		auto ldb_stream = FileFinder::Game().OpenInputStream(ldb);
		if (!ldb_stream) {
			Output::Error("Error loading {}", ldb_name);
			return;
		}

		auto db = lcf::LDB_Reader::Load(ldb_stream, encoding);
		if (!db) {
			Output::ErrorStr(lcf::LcfReader::GetError());
			return;
		} else {
			lcf::Data::data = std::move(*db);
		}

		auto lmt_stream = FileFinder::Game().OpenInputStream(lmt);
		if (!lmt_stream) {
			Output::Error("Error loading {}", lmt_name);
			return;
		}

		auto treemap = lcf::LMT_Reader::Load(lmt_stream, encoding);
		if (!treemap) {
			Output::ErrorStr(lcf::LcfReader::GetError());
			return;
		} else {
			lcf::Data::treemap = std::move(*treemap);
		}

		if (Input::IsRecording()) {
			ldb_stream.clear();
			ldb_stream.seekg(0, std::ios::beg);
			lmt_stream.clear();
			lmt_stream.seekg(0, std::ios::beg);
			Input::AddRecordingData(Input::RecordingData::Hash,
									fmt::format("ldb {:#08x}", Utils::CRC32(ldb_stream)));
			Input::AddRecordingData(Input::RecordingData::Hash,
						   fmt::format("lmt {:#08x}", Utils::CRC32(lmt_stream)));
		}

		// Override map extension, if needed.
		if (!DefaultLmuStartFileExists(FileFinder::Game())) {
			FileExtGuesser::GuessAndAddLmuExtension(FileFinder::Game(), *meta, fileext_map);
		}
	}
}

void Player::LoadFonts() {
	Font::ResetDefault();

#ifdef HAVE_FREETYPE
	// Look for bundled fonts
	auto gothic = FileFinder::OpenFont("Font");
	if (gothic) {
		auto ft = Font::CreateFtFont(std::move(gothic), 12, false, false);
		player_config.font1.SetLocked(ft != nullptr);
		if (ft) {
			Font::SetDefault(ft, false);
		}
	}

	auto mincho = FileFinder::OpenFont("Font2");
	if (mincho) {
		auto ft = Font::CreateFtFont(std::move(mincho), 12, false, false);
		player_config.font2.SetLocked(ft != nullptr);
		if (ft) {
			Font::SetDefault(ft, true);
		}
	}
#endif
}

static void OnMapSaveFileReady(FileRequestResult*, lcf::rpg::Save save) {
	auto map = Game_Map::LoadMapFile(Main_Data::game_player->GetMapId());
	Game_Map::SetupFromSave(
			std::move(map),
			std::move(save.map_info),
			std::move(save.boat_location),
			std::move(save.ship_location),
			std::move(save.airship_location),
			std::move(save.foreground_event_execstate),
			std::move(save.panorama),
			std::move(save.common_events));
}

void Player::LoadSavegame(const std::string& save_name, int save_id) {
	Output::Debug("Loading Save {}", save_name);

	bool load_on_map = Scene::instance->type == Scene::Map;

	if (!load_on_map) {
		Main_Data::game_system->BgmFade(800);
		// We erase the screen now before loading the saved game. This prevents an issue where
		// if the save game has a different system graphic, the load screen would change before
		// transitioning out.
		Transition::instance().InitErase(Transition::TransitionFadeOut, Scene::instance.get(), 6);
	}

	auto title_scene = Scene::Find(Scene::Title);
	if (title_scene) {
		static_cast<Scene_Title*>(title_scene.get())->OnGameStart();
	}

	auto save_stream = FileFinder::Save().OpenInputStream(save_name);
	if (!save_stream) {
		Output::Error("Error loading {}", save_name);
		return;
	}

	std::unique_ptr<lcf::rpg::Save> save = lcf::LSD_Reader::Load(save_stream, encoding, Player::IsPatchManiac());

	if (!save.get()) {
		Output::ErrorStr(lcf::LcfReader::GetError());
		return;
	}

	std::stringstream verstr;
	int ver = save->easyrpg_data.version;
	if (ver == 0) {
		verstr << "RPG_RT or EasyRPG Player Pre-0.6.0";
	} else if (ver >= 10000) {
		verstr << "Unknown Engine";
	} else {
		verstr << "EasyRPG Player ";
		char verbuf[64];
		snprintf(verbuf, std::size(verbuf), "%d.%d.%d", ver / 1000 % 10, ver / 100 % 10, ver / 10 % 10);
		verstr << verbuf;
		if (ver % 10 > 0) {
			verstr << "." << ver % 10;
		}
	}

	Output::Debug("Savegame version {} ({})", ver, verstr.str());

	if (ver > PLAYER_SAVEGAME_VERSION) {
		Output::Warning("This savegame was created with {} which is newer than the current version of EasyRPG Player ({})",
			verstr.str(), Version::STRING);
	}

	// Compatibility hacks for old EasyRPG Player saves.
	if (save->easyrpg_data.version == 0) {
		// Old savegames accidentally wrote animation_type as continuous for all events.
		save->party_location.animation_type = Game_Character::AnimType::AnimType_non_continuous;
		save->boat_location.animation_type = Game_Character::AnimType::AnimType_non_continuous;
		save->ship_location.animation_type = Game_Character::AnimType::AnimType_non_continuous;
		save->airship_location.animation_type = Game_Character::AnimType::AnimType_non_continuous;
	}

	if (Player::IsPatchManiac()) {
		if (ver > 0 && ver <= 810) {
			// Older Player saves mislabeled native chunk 0x87 as an FPS request.
			// Native saves have version 0 and must never take this migration.
			save->system.maniac_fps_request = save->system.maniac_disabled_features;
			save->system.maniac_disabled_features =
				(save->system.save_allowed ? 0 : 1) | (save->system.menu_allowed ? 0 : 4);
		}
		if (!ManiacOriginalSave::ImportObservedGlobalScalars(*save)) {
			Output::Error("Invalid Player Maniac global numeric/switch state in {}", save_name);
			return;
		}
		if (!ManiacOriginalSave::ImportObservedGlobals(*save)) {
			Output::Error("Unsupported Maniac original global string data in {}", save_name);
			return;
		}
		if (!ManiacOriginalSave::ImportObservedBanks(*save)) {
			Output::Error("Unsupported Maniac original self-bank data in {}", save_name);
			return;
		}
	}

	if (!load_on_map) {
		Scene::PopUntil(Scene::Title);
	}
	if (Player::IsPatchManiac()) {
		// Retire the old message consumer before replacing its banks and
		// pictures. In particular, a suspended hook must not read new state.
		if (auto* message = Game_Message::GetWindow()) message->FinishMessageProcessing(false);
		Game_Map::GetInterpreter().Clear();
	}

	// Direct startup loads can skip Scene_Title::Start, which applies the INI size.
	if (Player::IsPatchManiac()
			&& Player::has_custom_resolution) {
		Player::ChangeResolution(Player::screen_width, Player::screen_height);
	}

	Main_Data::game_switches->SetLowerLimit(lcf::Data::switches.size());
	Main_Data::game_switches->SetData(std::move(save->system.switches));
	Main_Data::game_switches->SetManiacRawSaveData(save->easyrpg_data.maniac_global_switch_raw);
	Main_Data::game_variables->SetLowerLimit(lcf::Data::variables.size());
	Main_Data::game_variables->SetData(std::move(save->system.variables));
	*Main_Data::game_variables->GetManiacWritable(0) = save->easyrpg_data.maniac_global_variable_zero;
	if (!save->easyrpg_data.maniac_global_string_raw_bytes.empty()) {
		std::vector<lcf::DBString> strings;
		if (!ManiacStringStorage::Decode(save->easyrpg_data.maniac_global_string_raw_bytes, strings) || strings.empty()) {
			Output::Error("Invalid Player Maniac global string data in {}", save_name);
		}
		save->easyrpg_data.maniac_global_string_zero = strings.front();
		strings.erase(strings.begin());
		save->system.maniac_strings = std::move(strings);
	}
	Main_Data::game_strings->SetData(std::move(save->system.maniac_strings));
	Main_Data::game_strings->SetManiacEmptySlotSaveData(save->easyrpg_data.maniac_global_string_empty_slots);
	Main_Data::game_strings->SetManiacVectorSize(save->easyrpg_data.maniac_global_string_vector_size);
	Main_Data::game_strings->SetManiacZeroSaveData(
		save->easyrpg_data.maniac_global_string_zero_present
			? std::vector<lcf::DBString>{save->easyrpg_data.maniac_global_string_zero}
			: std::vector<lcf::DBString>{});
	if (!Main_Data::game_maniac_self_variables->SetSaveData(std::move(save->easyrpg_data.maniac_self_variable_banks))) {
		Output::Error("Invalid Player Maniac self string data in {}", save_name);
	}
	if (save->easyrpg_data.version > 0) {
		ManiacPatch::SetGeneratedCommonNameCache(save->easyrpg_data.maniac_generated_common_name_cache);
	}
	Main_Data::maniac_random_seed = save->easyrpg_data.maniac_random_seed;
	Main_Data::game_system->SetupFromSave(std::move(save->system));
	Main_Data::game_actors->SetSaveData(std::move(save->actors));
	Main_Data::game_party->SetupFromSave(std::move(save->inventory));
	Main_Data::game_screen->SetSaveData(std::move(save->screen));
	Main_Data::game_pictures->SetSaveData(std::move(save->pictures));
	Main_Data::game_targets->SetSaveData(std::move(save->targets));
	Main_Data::game_player->SetSaveData(save->party_location);
	Main_Data::game_windows->SetSaveData(std::move(save->easyrpg_data.windows));

	// 清空消息历史记录（读档时重置）
	Game_Message::ClearMessageHistory();

	int map_id = Main_Data::game_player->GetMapId();

	FileRequestAsync* map = Game_Map::RequestMap(map_id);
	save_request_id = map->Bind(
		[save=std::move(*save), load_on_map, save_id](auto* request) {
			Game_Map::Dispose();

			OnMapSaveFileReady(request, std::move(save));
			RuntimePatches::OnLoadSavegame();

			if (load_on_map) {
				// Increment frame counter for consistency with a normal savegame load
				IncFrame();
				static_cast<Scene_Map*>(Scene::instance.get())->StartFromSave(save_id);
			}
		}
	);

	Main_Data::game_system->ReloadSystemGraphic();

	map->Start();
	// load_on_map is handled in the async callback
	if (!load_on_map) {
		Scene::Push(std::make_shared<Scene_Map>(save_id));
	}
}

static void OnMapFileReady(FileRequestResult*) {
	int map_id = Player::start_map_id == -1 ?
		lcf::Data::treemap.start.party_map_id : Player::start_map_id;
	int x_pos = Player::party_x_position == -1 ?
		lcf::Data::treemap.start.party_x : Player::party_x_position;
	int y_pos = Player::party_y_position == -1 ?
		lcf::Data::treemap.start.party_y : Player::party_y_position;
	if (Player::party_members.size() > 0) {
		Main_Data::game_party->Clear();
		for (auto& member: Player::party_members) {
			Main_Data::game_party->AddActor(member);
		}
	}

	Main_Data::game_player->MoveTo(map_id, x_pos, y_pos);
}

void Player::SetupNewGame() {
	Main_Data::game_system->BgmFade(800, true);
	Main_Data::game_system->ResetFrameCounter();
	auto title = Scene::Find(Scene::Title);
	if (title) {
		static_cast<Scene_Title*>(title.get())->OnGameStart();
	}

	Main_Data::game_system->SetAtbMode(IsPatchManiac() ? lcf::rpg::SaveSystem::AtbMode_atb_wait
		: static_cast<Game_System::AtbMode>(lcf::Data::battlecommands.easyrpg_default_atb_mode));

	Main_Data::game_party->SetupNewGame();
	Main_Data::game_dynrpg->OnNewGame();
	SetupPlayerSpawn();
	Scene::Push(std::make_shared<Scene_Map>(0));
}

void Player::SetupPlayerSpawn() {
	int map_id = Player::start_map_id == -1 ?
		lcf::Data::treemap.start.party_map_id : Player::start_map_id;

	FileRequestAsync* request = Game_Map::RequestMap(map_id);
	map_request_id = request->Bind(&OnMapFileReady);
	request->Start();
}

void Player::SetupBattleTest() {
	BattleArgs args;
	args.troop_id = Game_Battle::battle_test.troop_id;
	args.first_strike = false;
	args.allow_escape = true;
	args.background = ToString(lcf::Data::system.battletest_background);
	args.terrain_id = 1; //Not used in 2k, for 2k3 only used to determine grid layout if formation == terrain.

	if (Player::IsRPG2k3()) {
		args.formation = Game_Battle::battle_test.formation;
		args.condition = Game_Battle::battle_test.condition;

		if (args.formation == lcf::rpg::System::BattleFormation_terrain) {
			args.terrain_id = Game_Battle::battle_test.terrain_id;
		}

		Output::Debug("BattleTest Mode 2k3 troop=({}) background=({}) formation=({}) condition=({}) terrain=({})",
				args.troop_id, args.background, static_cast<int>(args.formation), static_cast<int>(args.condition), args.terrain_id);
	} else {
		Output::Debug("BattleTest Mode 2k troop=({}) background=({})", args.troop_id, args.background);
	}

	auto* troop = lcf::ReaderUtil::GetElement(lcf::Data::troops, args.troop_id);
	if (troop == nullptr) {
		Output::Error("BattleTest: Invalid Monster Party ID {}", args.troop_id);
	}

	if (Game_Battle::battle_test.enabled) {
		Main_Data::game_party->SetupBattleTest();
	}

	// Battle Test also enables Test Play mode
	debug_flag = true;

	Scene::Push(Scene_Battle::Create(std::move(args)));
}

std::string Player::GetEncoding(bool skip_ini) {
	encoding = forced_encoding;

	// command line > ini > detection > current locale
	if (encoding.empty() && !skip_ini) {
		std::string ini = FileFinder::Game().FindFile(INI_NAME);
		auto ini_stream = FileFinder::Game().OpenInputStream(ini);
		if (ini_stream) {
			encoding = lcf::ReaderUtil::GetEncoding(ini_stream);
		}
	}

	if (encoding.empty() || encoding == "auto") {
		encoding = "";

		std::string ldb = FileFinder::Game().FindFile(fileext_map.MakeFilename(RPG_RT_PREFIX, SUFFIX_LDB));
		auto ldb_stream = FileFinder::Game().OpenInputStream(ldb);
		if (ldb_stream) {
			auto db = lcf::LDB_Reader::Load(ldb_stream);
			if (db) {
				std::vector<std::string> encodings = lcf::ReaderUtil::DetectEncodings(*db);

#ifndef __EMSCRIPTEN__
				for (std::string &enc : encodings) {
					// Heuristic: Check title graphic, system graphic, cursor SE, title BGM
					// Pure ASCII is skipped as it provides no added value
					escape_symbol = lcf::ReaderUtil::Recode("\\", enc);
					if (escape_symbol.empty()) {
						// Bad encoding
						Output::Debug("Bad encoding: {}. Trying next.", enc);
						continue;
					}
					escape_char = Utils::DecodeUTF32(Player::escape_symbol).front();

					const auto& title_name = db->system.title_name;
					const auto& system_name = db->system.system_name;
					const auto& cursor_se = db->system.cursor_se.name;
					const auto& title_music = db->system.title_music.name;
					int check_max = 0;
					int check_okay = 0;

					if (db->system.show_title && !Utils::StringIsAscii(title_name)) {
						++check_max;
						check_okay += FileFinder::FindImage("Title", lcf::ReaderUtil::Recode(title_name, enc)).empty() ? 0 : 1;
					}

					if (!Utils::StringIsAscii(system_name)) {
						++check_max;
						check_okay += FileFinder::FindImage("System", lcf::ReaderUtil::Recode(system_name, enc)).empty() ? 0 : 1;
					}

					if (!Utils::StringIsAscii(cursor_se)) {
						++check_max;
						check_okay += FileFinder::FindSound(lcf::ReaderUtil::Recode(cursor_se, enc)).empty() ? 0 : 1;
					}

					if (db->system.show_title && !Utils::StringIsAscii(title_music)) {
						++check_max;
						check_okay += FileFinder::FindMusic(lcf::ReaderUtil::Recode(title_music, enc)).empty() ? 0 : 1;
					}

					if (check_max == check_okay) {
						// Looks like a good encoding
						encoding = enc;
						break;
					} else {
						Output::Debug("Detected encoding: {}. Files not found ({}/{}). Trying next.", enc, check_okay, check_max);
					}
				}
#endif
				if (!encodings.empty() && encoding.empty()) {
					// No encoding found that matches the files, maybe RTP missing.
					// Use the first one instead
					encoding = encodings.front();
				}
			}
		}

		escape_symbol = "";
		escape_char = 0;

		if (!encoding.empty()) {
			Output::Debug("Detected encoding: {}", encoding);
		} else {
			Output::Debug("Encoding not detected");
			encoding = lcf::ReaderUtil::GetLocaleEncoding();
		}
	}

	return encoding;
}

std::string Player::GetFullVersionString() {
	return std::string(GAME_TITLE) + " " + Version::GetVersionString();
}

void Player::PrintUsage() {
	std::cout <<
R"(EasyRPG Player - An open source interpreter for RPG Maker 2000/2003 games.

Engine options:
 --autobattle-algo A  Which AutoBattle algorithm to use.
                      Options:
                       RPG_RT  - The default RPG_RT compatible algo, including
                                 RPG_RT bugs.
                       RPG_RT+ - The default RPG_RT compatible algo, with bug-
                                 fixes.
                       ATTACK  - Like RPG_RT+ but only physical attacks, no
                                 skills.
 -c, --config-path P  Set a custom configuration path. When not specified, the
                      configuration folder in the users home directory is used.
 --encoding N         Instead of autodetecting the encoding or using the one in
                      RPG_RT.ini, the encoding N is used.
 --detect-encoding    Print the detected encoding and exit.
 --measure-widths CP  Read decimal Unicode scalars from stdin, or * for all.
                      --glyph-masks 0|1|default returns glyph advances, offsets
                      and bitmap masks for that project font slot.
                      --glyph-masks stream uses the default slot until EOF.
                      Each line starts with size (8, 10 or 12), then scalars.
                      A blank line ends each response after the startup banner.
                      Print KAI-WIDTHS-1 CP, then scalar/gothic/mincho pixel
                      advances. --project-path loads the game's Font and Font2.
                      --font-language CODE overrides the project's default language.
                      * requires bitmap fonts; omitted scalars advance by 12.
                      With --project-path and --message-font-slots, report the
                      inherited slot and local message slots instead (0, 1, ?).
 --enemyai-algo A     Which EnemyAI algorithm to use.
                      Options:
                       RPG_RT  - The default RPG_RT compatible algo, including
                                 RPG_RT bugs.
                       RPG_RT+ - The default RPG_RT compatible algo, with bug-
                                 fixes.
 --engine ENGINE      Disable auto detection of the simulated engine.
                      Options:
                       rpg2k      - RPG Maker 2000 (v1.00 - v1.10)
                       rpg2kv150  - RPG Maker 2000 (v1.50 - v1.51)
                       rpg2ke     - RPG Maker 2000 (English release, v1.61)
                       rpg2k3     - RPG Maker 2003 (v1.00 - v1.04)
                       rpg2k3v105 - RPG Maker 2003 (v1.05 - v1.09a)
                       rpg2k3e    - RPG Maker 2003 (English release, v1.12)
 --engine-path EXE    Set a custom path for the executable which is to be used
                      by the automatic engine detection.
 --font1 FILE         Font to use for the first font. The system graphic of the
                      game determines whether font 1 or 2 is used.
 --font1-size PX      Size of font 1 in pixel. The default is 12.
 --font2 FILE         Font to use for the second font.
 --font2-size PX      Size of font 2 in pixel. The default is 12.
 --font-path PATH     The path in which the settings scene looks for fonts.
                      The default is config-path/Font.
 --language LANG      Load the game translation in language/LANG folder.
 --language-path PATH Use the translations at PATH instead of the translations
                      in the language folder.
 --load-game-id N     Skip the title scene and load SaveN.lsd (N is padded to
                      two digits).
 --log-file FILE      Path to the logfile. The Player will write diagnostic
                      messages to this file.
 --new-game           Skip the title scene and start a new game directly.
 --no-log-color       Disable colors in terminal log.
 --skip-logo          Skip startup logos without enabling TestPlay mode.
 --no-rtp             Disable support for the Runtime Package (RTP).
 --patch-antilag-switch SWITCH
                      Disables event page refreshing when the switch SWITCH is
                      enabled.
 --patch-better-aep VAR
                      Enable BetterAEP Patch by Cherry. When variable VAR is
                      1 or 2, End Event Processing opens the load menu or
                      quits. The title screen is skipped.
 --patch-common-this  Enable usage of "This Event" in common events in any
                      version of the engine.
 --patch-direct-menu VAR
                      Directly access subscreens of the default menu by setting
                      VAR.
 --patch-dynrpg       Enable support of DynRPG patch by Cherry (very limited).
 --patch-easyrpg      Enable EasyRPG extensions.
 --patch-encounter-alert [-sw SW] [-var VAR]
                      Enable Encounter Randomness Alert Patch by KotatsuAkira.
 --patch-explus [-var VAR [-var VAR2]]
                      Enable EXPlus [+] Patch by bugmenot.
 --patch-guardrevamp [-normal N] [-strong N]
                      Enable GuardRevamp Patch by bugmenot.
 --patch-key-patch    Enable Key Patch by Ineluki.
 --patch-maniac [N]   Enable Maniac Patch by BingShan. Values for N:
                       - 1: Enable the patch (default)
                       - 2: Enable the patch but do not adjust variable ranges
                            to 32 bit.
 --patch-monsca [-ARG VAR]...
                      Enable MonSca Patch by bugmenot. ARG is one of: maxhp,
                      maxsp, atk, def, spi, agi, exp, gold, item, droprate,
                      lvlscale, plus.
 --patch-pic-unlock   Picture movement is not interrupted by messages in any
                      version of the engine.
 --patch-powermode    Enable PowerMode 2003 Patch by Firesta.
 --patch-rpg2k3-cmds  Support all RPG Maker 2003 event commands in any version
                      of the engine.
 --no-patch           Disable all engine patches. To disable a single patch,
                      prefix any of the patch options with --no-
 --project-path PATH  Instead of using the working directory, the game in PATH
                      is used.
 --record-input FILE  Record all button inputs to FILE.
 --replay-input FILE  Replays button presses from an input log generated by
                      --record-input.
 --rtp-path PATH      Add PATH to the RTP directory list and use this one with
                      highest precedence.
 --save-path PATH     Instead of storing save files in the game directory,
                      store them in PATH. When using the game browser all games
                      will share the same save directory!
 --seed N             Seeds the random number generator with N.

Providing any patch option disables the patch autodetection of the engine.

Video options:
 --fps-limit          In combination with --no-vsync sets a custom frames per
                      second limit. The default is 60 FPS. Use --no-fps-limit
                      to run with unlimited frames per second.
 --fps-render-window  Always show the frames per second counter inside the
                      window, also in fullscreen mode.
 --fullscreen         Start in fullscreen mode.
 --game-resolution R  Force a different game resolution. This is experimental
                      and can cause glitches or break games!
                      Options:
                       original   - 320x240 (4:3). Recommended
                       widescreen - 416x240 (16:9)
                       ultrawide  - 560x240 (21:9)
 --pause-focus-lost   Pause the game when the window has no focus.
                      Disable with --no-pause-focus-lost.
 --scaling S          How the video output is scaled.
                      Options:
                       nearest  - Scale to screen size. Fast, but causes scaling
                                  artifacts.
                       integer  - Scales to a multiple of the game resolution.
                       bilinear - Like nearest, but applies a bilinear filter to
                                  avoid artifacts.
 --show-fps           Enable display of the frames per second counter.
                      When in windowed mode it is shown inside the window.
                      When in fullscreen mode it is shown in the titlebar.
                      Use --fps-render-window to always show the counter inside
                      the window.
                      Disable with --no-show-fps.
 --stretch            Ignore the aspect ratio and stretch video output to the
                      entire width of the screen.
                      Disable with --no-stretch.
 --vsync              Enables vertical sync if supported on this platform.
                      Disable with --no-vsync.
 --window             Start in windowed mode.
 --window-zoom N      In windowed mode the window size is N times the game
                      resolution. The default is 2.

Audio options:
 --no-audio           Disable audio (in case you prefer your own music).
 --music-volume V     Set volume of background music to V (0-100).
 --sound-volume V     Set volume of sound effects to V (0-100).
 --soundfont FILE     Soundfont in sf2 format to use when playing MIDI files.
 --soundfont-path P   The path in which the settings scene looks for soundfonts.
                      The default is config-path/Soundfont.

Debug options:
 --battle-test N...   Start a battle test.
                      This option supports two modes:
                      Providing a single N sets the monster party.
                      Providing four N sets: monster party, formation,
                      condition and terrain ID.
 --hide-title         Hide the title background image and center the command
                      menu.
 --start-map-id N     Overwrite the map used for new games and use MapN.lmu
                      instead (N is padded to four digits).
                      Incompatible with --load-game-id.
 --start-party A B... Overwrite the starting party members with the actors with
                      IDs A, B, C...
                      Incompatible with --load-game-id.
 --start-position X Y Overwrite the party start position and move the party to
                      position (X, Y).
                      Incompatible with --load-game-id.
 --test-play          Enable TestPlay (Debug) mode.

Other options:
 -v, --version        Display program version and exit.
 -h, --help           Display this help and exit.

For compatibility with the legacy RPG Maker runtime the following arguments
are supported:
 BattleTest N         Same as --battle-test.
                      The argument list starts at the 4th argument.
 HideTitle            Same as --hide-title.
 TestPlay             Same as --test-play.
 Window               Same as --window.

Game related parameters (e.g. new-game and load-game-id) do not work correctly
when the startup directory does not contain a valid game (and the game browser
loads)

Alex, EV0001 and the EasyRPG authors wish you a lot of fun!)" << std::endl;
}

bool Player::IsCP932() {
	if (Tr::HasActiveTranslation() && !Tr::GetCurrentLanguageCode().empty()) {
		return Tr::GetCurrentLanguageCode() == "ja_JP";
	}

	return (encoding == "ibm-943_P15A-2003" || encoding == "932");
}

bool Player::IsCP949() {
	if (Tr::HasActiveTranslation() && !Tr::GetCurrentLanguageCode().empty()) {
		return Tr::GetCurrentLanguageCode() == "ko_KR";
	}

	return (encoding == "windows-949-2000" || encoding == "windows-949" || encoding == "949");
}

bool Player::IsBig5() {
	if (Tr::HasActiveTranslation() && !Tr::GetCurrentLanguageCode().empty()) {
		return Tr::GetCurrentLanguageCode() == "zh_TW";
	}

	return (encoding == "Big5" || encoding == "windows-950" || encoding == "950");
}

bool Player::IsCP936() {
	if (Tr::HasActiveTranslation() && !Tr::GetCurrentLanguageCode().empty()) {
		return Tr::GetCurrentLanguageCode() == "zh_CN";
	}

	return (encoding == "windows-936-2000" || encoding == "windows-936" || encoding == "936");
}

bool Player::IsCJK() {
	return (IsCP932() || IsCP949() || IsBig5() || IsCP936());
}

bool Player::IsCP1251() {
	if (Tr::HasActiveTranslation() && !Tr::GetCurrentLanguageCode().empty()) {
		return Tr::GetCurrentLanguageCode() == "ru_RU";
	}

	return (encoding == "ibm-5347_P100-1998" || encoding == "windows-1251" || encoding == "1251");
}

int Player::EngineVersion() {
	if (IsRPG2k3()) return 2003;
	if (IsRPG2k()) return 2000;
	return 0;
}

std::string Player::GetEngineVersion() {
	if (EngineVersion() > 0) return std::to_string(EngineVersion());
	return std::string();
}
