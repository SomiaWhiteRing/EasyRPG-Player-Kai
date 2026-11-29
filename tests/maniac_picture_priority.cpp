#include "doctest.h"
#include "bitmap.h"
#include "drawable_mgr.h"
#include "game_pictures.h"
#include "game_screen.h"
#include "sprite_picture.h"
#include "test_mock_actor.h"

namespace {

using SavePicture = lcf::rpg::SavePicture;

class BattlePictureFixture : public MockActor {
public:
	BattlePictureFixture()
		: MockActor(Player::EngineRpg2k3 | Player::EngineEnglish) {
		Player::game_config.patch_maniac.Set(1);
		Bitmap::SetFormat(format_R8G8B8A8_a().format());
		DrawableMgr::SetLocalList(&drawables);
		Main_Data::game_pictures = std::make_unique<Game_Pictures>();
		Main_Data::game_screen = std::make_unique<Game_Screen>();
		lcf::Data::troops[0].members.clear();
		Game_Battle::SetTerrainId(1);
	}
	~BattlePictureFixture() {
		Game_Battle::Quit();
		Main_Data::game_pictures.reset();
		Main_Data::game_screen.reset();
	}
	Game_Pictures::Picture& Make(int id, int map_layer, int battle_layer, bool erase = false) {
		auto& pic = Main_Data::game_pictures->GetPicture(id);
		pic.data.name = lcf::DBString("in-memory");
		pic.data.map_layer = map_layer;
		pic.data.battle_layer = battle_layer;
		pic.data.flags.erase_on_battle_end = erase;
		pic.CreateSprite();
		pic.sprite->OnPictureShow();
		return pic;
	}
	DrawableList drawables;
};
}

TEST_CASE("Maniac shared pictures switch depth at the map/battle boundary") {
	BattlePictureFixture f;
	auto& bridge = f.Make(2, 0, SavePicture::BattleLayer_background, true);
	auto& enemy_art = f.Make(1, 0, SavePicture::BattleLayer_background, true);
	auto& both = f.Make(3, SavePicture::MapLayer_windows, SavePicture::BattleLayer_background);
	f.drawables.Sort();
	CHECK_FALSE(enemy_art.IsOnMap());
	CHECK(enemy_art.IsOnBattle());
	CHECK(enemy_art.sprite->GetZ() > Priority_Battler);
	CHECK(both.sprite->GetZ() > Priority_Battler);

	Game_Battle::Init(1);
	const auto bg = Drawable::GetPriorityForBattleLayer(SavePicture::BattleLayer_background);
	CHECK(f.drawables.IsDirty());
	CHECK(enemy_art.sprite->GetZ() == bg + 10);
	CHECK(bridge.sprite->GetZ() == bg + 20);
	CHECK(both.sprite->GetZ() == bg + 30);
	CHECK(enemy_art.sprite->GetZ() < bridge.sprite->GetZ());
	CHECK(bridge.sprite->GetZ() < Priority_Battler);
	CHECK(both.sprite->GetZ() < Priority_Battler);

	// A sprite becoming available after entering battle uses the same depth
	// as one already loaded, and a picture created here uses map depth on return.
	auto& late = f.Make(4, SavePicture::MapLayer_events_same_as_player, SavePicture::BattleLayer_background);
	CHECK(late.sprite->GetZ() == bg + 40);
	f.drawables.Sort();
	CHECK(f.drawables.IsSorted());
	Game_Battle::Quit();
	CHECK(f.drawables.IsDirty());
	CHECK_FALSE(bridge.Exists());
	CHECK_FALSE(enemy_art.Exists());
	CHECK(both.Exists());
	CHECK(late.Exists());
	CHECK(both.sprite->GetZ() == Drawable::GetPriorityForMapLayer(SavePicture::MapLayer_windows) + 30);
	CHECK(late.sprite->GetZ() == Drawable::GetPriorityForMapLayer(SavePicture::MapLayer_events_same_as_player) + 40);
}
