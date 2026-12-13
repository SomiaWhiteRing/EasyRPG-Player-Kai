#include "game_event.h"
#include "doctest.h"
#include "options.h"
#include "game_map.h"
#include "game_maniac_self_variables.h"
#include "game_switches.h"
#include "main_data.h"
#include "player.h"
#include <climits>

TEST_SUITE_BEGIN("Game_Event");

TEST_CASE("IdName") {
	{
		lcf::rpg::Event event;
		Game_Event ch(0, &event);

		REQUIRE_EQ(ch.GetId(), event.ID);
		REQUIRE_EQ(ch.GetName(), event.name);
	}

	{
		lcf::rpg::Event event;
		event.ID = 5;
		event.name = "X";

		Game_Event ch(0, &event);

		REQUIRE_EQ(ch.GetId(), event.ID);
		REQUIRE_EQ(ch.GetName(), event.name);
	}
}

TEST_CASE("Maniac page self switches belong to the owning map event") {
	struct RestoreState {
		int patch = Player::game_config.patch_maniac.Get();
		decltype(Main_Data::game_switches) switches = std::move(Main_Data::game_switches);
		decltype(Main_Data::game_maniac_self_variables) self = std::move(Main_Data::game_maniac_self_variables);
		~RestoreState() {
			Player::game_config.patch_maniac.Set(patch);
			Main_Data::game_switches = std::move(switches);
			Main_Data::game_maniac_self_variables = std::move(self);
		}
	} restore;
	Player::game_config.patch_maniac.Set(1);
	Main_Data::game_switches = std::make_unique<Game_Switches>();
	Main_Data::game_maniac_self_variables = std::make_unique<Game_ManiacSelfVariables>();
	auto& state = *Main_Data::game_maniac_self_variables;
	auto create_event = [](int id) {
		lcf::rpg::Event event;
		event.ID = id;
		event.pages.resize(3);
		for (int i = 0; i < 3; ++i) event.pages[i].ID = i + 1;
		auto& self = event.pages[1].condition;
		self.flags.switch_a = true;
		self.flags.switch_b = true;
		self.switch_a_id = -1;
		self.switch_b_id = -2;
		auto& global = event.pages[2].condition;
		global.flags.switch_a = true;
		global.switch_a_id = 1;
		return event;
	};
	const auto first = create_event(1);
	const auto second = create_event(2);
	Game_Event a(10, &first);
	Game_Event b(10, &second);
	Game_Event c(20, &first);
	CHECK(a.GetActivePage()->ID == 1);
	state.Ensure(2, 10, 1)->switches = {0, 1}; // B is absent.
	a.RefreshPage();
	CHECK(a.GetActivePage()->ID == 1);
	state.Ensure(2, 10, 1)->switches = {0, 1, 3};
	a.RefreshPage();
	b.RefreshPage();
	c.RefreshPage();
	CHECK(a.GetActivePage()->ID == 2);
	CHECK(b.GetActivePage()->ID == 1);
	CHECK(c.GetActivePage()->ID == 1);
	Main_Data::game_switches->Set(1, true);
	a.RefreshPage();
	b.RefreshPage();
	c.RefreshPage();
	CHECK(a.GetActivePage()->ID == 3);
	CHECK(b.GetActivePage()->ID == 3);
	CHECK(c.GetActivePage()->ID == 3);
	Main_Data::game_switches->Set(1, false);
	state.Ensure(2, 10, 1)->switches[1] = 0;
	a.RefreshPage();
	CHECK(a.GetActivePage()->ID == 1);
	state.Ensure(2, 10, 1)->switches[1] = 1;
	Player::game_config.patch_maniac.Set(0);
	a.RefreshPage();
	CHECK(a.GetActivePage()->ID == 1);
}

TEST_SUITE_END();
