// c++ -std=c++17 -O2 tools/netplay_v2_lan.cpp -o v2-lan && ./v2-lan
// Run as a separate process from the existing party LAN tests.
#define KAI_PARTY_LAN_TEST
#ifndef HAVE_NLOHMANN_JSON
#define HAVE_NLOHMANN_JSON
#endif
#include "../src/netplay_party_lan.cpp"
#include <cassert>
#include <iostream>
#include <thread>

namespace {
using namespace NetplayParty::V2;
struct Client {
	Session match;
	Native app{match};
	int serial = 0;
};
std::array<Client, 32> clients;
void pump() {
	for (auto& client : clients) client.app.Pump();
}
template<class Condition>
void wait(Condition done) {
	const auto limit = Clock::now() + 5s;
	while (!done()) {
		assert(Clock::now() < limit);
		pump();
		std::this_thread::sleep_for(1ms);
	}
}
Values command(int index, std::string_view name, const Values& in = {}) {
	auto& c = clients[index];
	Values result{};
	const int id = ++c.serial;
	if (!c.app.Run(name, in, 1, id, result)) {
		wait([&] {
			for (auto* slot : {&c.app.game, &c.app.map, &c.app.desk})
				if (slot->id == id) return slot->Poll(result);
			std::abort();
		});
	}
	return result;
}
void village() {
	const int room = 76125;
	for (int i = 0; i < 16; ++i)
		assert(command(i, "map enter", {room, 1, 32, 1 + i / 8, 8})[0] == 1);
	for (int i = 0; i < 4; ++i)
		assert(command(i, "table open", {room, 4, 4, 1})[0] == 1);
	assert(command(0, "table host", {30, 1, 13})[0] == 1);
	wait([] { return command(3, "table turn")[0] == 1; });
	assert(command(0, "table play", {1, 5, 8})[0] == 1);
	assert(command(0, "table ask")[2] == 5);
	assert(command(0, "table ask")[0] == 0);
	assert(command(4, "map go", {2, 8})[0] == -2);
	assert(command(4, "map info")[3] == 1);
	assert(command(8, "map go", {1, 12})[0] == -3);
	assert(command(8, "map info")[3] == 2);
	assert(command(16, "map enter", {room, 1, 32, 2, 8})[0] == -2);
	assert(command(16, "map enter", {room, 1, 32, 3, 8})[0] == 1);
	assert(command(0, "table judge", {1, 1, 77})[0] == 1);
	wait([] { return command(3, "table turn")[0] == 2; });
	for (int i = 0; i < 4; ++i) {
		assert(command(i, "table turn")[1] == 2);
		assert(command(i, "table event") == (Values{1, 1, 5, 8, 77, 1}));
	}
	assert(command(4, "table join", {room, 4, 4, 1})[0] == -2);
	assert(command(1, "table play", {2, 6, 100})[0] == 1);
	assert(command(1, "map cas", {17, 0, 3}) == (Values{1, 1, 3}));
	assert(command(8, "map cas", {17, 0, 7}) == (Values{1, 0, 3}));
	assert(command(0, "table ask")[2] == 6);
	assert(command(0, "table judge", {2, 1, 1})[0] == 1);
	command(1, "map say", {123});
	wait([] { return !clients[7].app.village.messages.empty(); });
	assert(command(7, "map hear") == (Values{1, 2, 123}));
	assert(!command(8, "map hear")[0]);
	for (int i = 17; i < 32; ++i)
		assert(command(i, "map enter", {room, 1, 32, 1 + i / 8, 8})[0] == 1);
	wait([] { return command(31, "map crowd") == (Values{8, 8, 32}); });
	for (int f = 0; f < 300; ++f) {
		for (int i = 0; i < 32; ++i) command(i, "map pose", {f, i, 2});
		pump();
	}
	wait([] {
		for (int i = 0; i < 32; ++i) {
			const auto& positions = clients[i].app.village.positions;
			if (positions.size() != 7) return false;
			for (const auto& pos : positions) {
				assert((pos.first - 1) / 8 == i / 8);
				if (pos.second[0] != 299) return false;
			}
		}
		return true;
	});
	assert(command(0, "table info") == (Values{1, 4, 1, 1}));
	assert(command(0, "roll open", {room, 2, 4, 1})[0] == -6);
	assert(command(0, "table end")[0] == 1);
	for (int i = 3; i >= 0; --i) assert(command(i, "table leave")[0] == 1);
	assert(command(0, "map info")[1] == 32);
	for (int i = 31; i >= 0; --i) assert(command(i, "map leave")[0] == 1);
}
void competition(bool rollback) {
	const int room = 72148 + rollback;
	for (int i = 0; i < 8; ++i)
		assert(command(i, rollback ? "roll open" : "lock open", {room, 2, 8, 2})[0] == 1);
	assert(command(0, "match rules")[rollback ? 3 : 2] == (rollback ? 4 : 2));
	assert(command(0, rollback ? "roll window" : "lock delay", {3})[0] == 1);
	wait([&] { return command(7, "match rules")[rollback ? 3 : 2] == 3; });
	assert(command(0, "match audience", {1})[0] == -3);
	for (int i = 0; i < 8; ++i) assert(command(i, "match ready", {1})[0] == 1);
	assert(command(0, "match start")[0] == 1);
	wait([] { return command(7, "match phase")[0] == 3; });
	for (int i = 0; i < 8; ++i) assert(command(i, "match loaded")[0] == 1);
	wait([] { return command(7, "match phase")[0] == 4; });
	for (int f = 0; f < 600; ++f) {
		for (int i = 0; i < 8; ++i) clients[i].match.Command(Input, f, (i + 37 * f) & 255);
		pump();
	}
	wait([] {
		for (int i = 0; i < 8; ++i)
			if (clients[i].match.complete != 600) return false;
		return true;
	});
	for (int i = 0; i < 8; ++i) {
		const auto& records = clients[i].match.frames;
		assert(records.size() == 600 * 8);
		assert(records == clients[0].match.frames);
		for (const auto& row : records) assert(row[2] == ((row[0] - 1 + 37 * row[1]) & 255));
		clients[i].match.Command(Finish, 599, 42);
	}
	wait([] { return command(7, "match phase")[0] == 5; });
	for (int i = 7; i >= 0; --i) {
		assert(command(i, "match result") == (Values{1, 42, 599}));
		assert(command(i, "match leave")[0] == 1);
	}
}
}
int main() {
	clients[0].match.phase = 2; // A V1 room must not claim V2 ownership.
	assert(!clients[0].app.Active());
	clients[0].match.Close();
	village();
	competition(false);
	competition(true);
	std::cout << "V2 LAN: 32 clients, 4 zones, independent table, 9600 poses, 2 x 600 eight-player frames passed.\n";
}
