#include "doctest.h"
#include "bitmap.h"
#include "drawable_mgr.h"
#include "game_pictures.h"
#include "game_screen.h"
#include "scene_battle_rpg2k3.h"
#include "test_mock_actor.h"
#include "window_battlestatus.h"
#include "window_command.h"

namespace {
class StartupBattleScene : public Scene_Battle_Rpg2k3 {
public:
	explicit StartupBattleScene(const BattleArgs& args) : Scene_Battle_Rpg2k3(args) {}

	void CreateTestWindows() {
		CreateBattleTargetWindow();
		status_window = std::make_unique<Window_BattleStatus>(0, 0, 240, 80, false);
	}

	bool FinishStartupEvents() {
		return CheckBattleEndAndScheduleEvents(EventTriggerType::eAll, nullptr);
	}
};

class StartupBattleFixture : public MockActor {
public:
	StartupBattleFixture() {
		Player::game_config.patch_maniac.Set(1);
		Bitmap::SetFormat(format_R8G8B8A8_a().format());
		DrawableMgr::SetLocalList(&drawables);
		Main_Data::game_pictures = std::make_unique<Game_Pictures>();
		Main_Data::game_screen = std::make_unique<Game_Screen>();
		Main_Data::game_party->AddActor(1);
		Setup(Main_Data::game_actors->GetActor(1), 100, 0, 10, 10, 10, 10);

		auto& troop = lcf::Data::troops.front();
		troop.members.resize(1);
		troop.members.front().enemy_id = 1;
		lcf::Data::enemies.front().max_hp = 100;
	}

	~StartupBattleFixture() {
		if (scene) {
			Scene::Pop();
			Scene::old_instances.pop_back();
			scene.reset();
		}
		DrawableMgr::SetLocalList(nullptr);
	}

	void Start() {
		BattleArgs args;
		args.troop_id = 1;
		args.terrain_id = 1;
		scene = std::make_shared<StartupBattleScene>(args);
		Scene::Push(scene);
		Game_Battle::Init(args.troop_id);
		scene->CreateTestWindows();
	}

	DrawableList drawables;
	std::shared_ptr<StartupBattleScene> scene;
};

lcf::rpg::TroopPage TurnPage(int id, int turn, int set_switch) {
	lcf::rpg::TroopPage page;
	page.ID = id;
	page.condition.flags.turn = true;
	page.condition.turn_a = 0;
	page.condition.turn_b = turn;
	auto& command = page.event_commands.emplace_back();
	command.code = static_cast<int>(lcf::rpg::EventCommand::Code::ControlSwitches);
	command.parameters = {0, set_switch, set_switch, 0};
	return page;
}
}

TEST_CASE("Maniac battle startup drains immediate turn-zero troop pages before input") {
	StartupBattleFixture fixture;
	auto& pages = lcf::Data::troops.front().pages;
	pages.push_back(TurnPage(1, 0, 1));
	pages.push_back(TurnPage(2, 0, 2));
	pages.back().condition.flags.switch_a = true;
	pages.back().condition.switch_a_id = 1;
	pages.push_back(TurnPage(3, 1, 3));
	fixture.Start();

	auto& switches = *Main_Data::game_switches;
	CHECK_FALSE(fixture.scene->FinishStartupEvents());
	CHECK(switches.Get(1)); // The first page did run immediately.
	CHECK_FALSE(switches.Get(2));
	CHECK_FALSE(fixture.scene->FinishStartupEvents());
	CHECK(switches.Get(2)); // Recheck eligibility after the first page's side effect.
	CHECK(fixture.scene->FinishStartupEvents());
	CHECK_FALSE(switches.Get(3));
	CHECK(Game_Battle::GetTurn() == 0);
}
