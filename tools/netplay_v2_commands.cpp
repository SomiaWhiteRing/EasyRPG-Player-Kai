// c++ -std=c++17 -O2 tools/netplay_v2_commands.cpp -o v2-test && ./v2-test
#include "../src/netplay_v2_commands.h"
#include <cassert>
#include <iostream>

using namespace Game_Netplay::V2;
struct Variables {
	std::array<int, 201> data{};
	int Get(int id) const { return data.at(id); }
};

struct Port {
	std::map<int, Values> replies;
	std::vector<int> drops;
	std::vector<int> calls;
	Values input;
	std::string_view last;
	bool Run(const Signature& sig, const Values& in, int, int, int id, Values& out) {
		input = in;
		last = sig.name;
		calls.push_back(id);
		if (sig.kind == Kind::Wait) return false;
		out = {1, 22, 33, 44, 55, 66};
		return true;
	}
	bool Poll(int id, Values& out) {
		if (!replies.count(id)) return false;
		out = replies.at(id);
		replies.erase(id);
		return true;
	}
	void Drop(int id) { drops.push_back(id); }
	bool Begin(int map) { return map == 33; }
};

int main() {
	Variables vars;
	auto& v = vars.data;
	Dispatcher dispatcher;
	Port port;
	auto write = [&](int n, int value) { v.at(n) = value; };
	auto valid = [](int n) { return n >= 1 && n <= 200; };
	auto run = [&](Event& ev, std::string_view command, Game_Netplay::PartyFrame* frame = nullptr) {
		Call call;
		assert(Parse(command, valid, call));
		return dispatcher.Run(ev, call, vars, write, port, 33, frame, frame != nullptr);
	};
	for (const auto& sig : commands) {
		std::string text = "@netplay " + std::string(sig.name);
		auto append = [&](int start, int count) {
			if (!count) return;
			text += " " + std::to_string(start);
			if (count > 1) text += ".." + std::to_string(start + count - 1);
		};
		append(11, sig.inputs);
		if (sig.outputs) text += " >";
		append(71, sig.outputs);
		Call call;
		assert(Recognized(text) && Parse(text, valid, call) && call.sig == &sig);
		for (int i = 0; i < sig.outputs; ++i) assert(call.Output(i) == 71 + i);
		assert(!Parse(text + " 77", valid, call));
	}
	assert(!Recognized("@netplay frame 9") && !Recognized("@netplay frame   00001"));
	assert(!Recognized("@netplay party open 1..6") && !Recognized("@netplay open 1"));
	for (auto invalid : {"@netplay nope open 1", "@netplay world hit 1 > 3 3 4",
			"@netplay table event > 1..5", "@netplay table event > 1..7",
			"@netplay rank mine 1..2 > 2..5", "@netplay rank mine 1 2 3..6",
			"@netplay world hit 1 > 199..201", "@netplay ghost point 0 > 2..6",
			"@netplay lock open 1...4 > 6", "@netplay frame active > 99>1",
			"@netplay sys version > 1..1", "@netplay roll window -1 > 90",
			"@netplay sys has rank > 2147483648", "@netplay match leave > ..1",
			"@netplay match ready 8 > 199 > 3", "@netplay world hit 1 > 70..72\n"}) {
		Call call;
		assert(!Parse(invalid, valid, call));
	}
	Event map, table, board;
	assert(run(map, "@netplay sys version > 90") && v[90] == 2);
	v[2] = 3; v[91] = 32;
	assert(run(map, "@netplay world loot 2 > 90..92"));
	assert(port.input[0] == 3 && map.pending && !v[90] && !v[91]);
	int loot = map.pending;
	v[2] = 11;
	assert(run(table, "@netplay table play 2 2 2 > 80") && table.pending && table.pending != loot);
	assert(port.input[0] == 11 && port.input[1] == 11);
	assert(!run(board, "@netplay rank mine 1 2 > 91..94"));
	assert(run(board, "@netplay sys fault > 100") && v[100] == -6);
	assert(run(board, "@netplay rank mine 1 2 > 87..90") && !board.pending && v[87] == -6);
	assert(port.calls.size() == 2);
	assert(run(board, "@netplay rank mine 1 2 > 71..74"));
	port.replies[board.pending] = {1, 1, 900, 5};
	assert(dispatcher.Resume(board, port, write) && v[74] == 5 && !v[90]);
	assert(!dispatcher.Resume(table, port, write));
	port.replies[loot] = {-11, 99};
	assert(dispatcher.Resume(map, port, write) && map.uncertain == loot && v[90] == -11 && !v[91]);
	assert(run(map, "@netplay sys check > 75") && map.pending && port.input[0] == loot);
	port.replies[map.pending] = {-11};
	assert(dispatcher.Resume(map, port, write) && map.uncertain == loot && v[75] == -11);
	assert(run(map, "@netplay sys check > 75") && map.pending && port.input[0] == loot);
	port.replies[map.pending] = {1, 4, 9};
	assert(dispatcher.Resume(map, port, write) && v[75] == 1 && v[90] == 1 && v[91] == 4 && v[92] == 9);
	assert(!map.uncertain && port.drops.size() == 1);
	const int pending = table.pending;
	dispatcher.Cancel(table, port);
	port.replies[pending] = {1};
	assert(!dispatcher.Busy() && port.drops.back() == pending && !v[80]);
	assert(run(map, "@netplay match loaded > 90"));
	port.replies[map.pending] = {1};
	assert(dispatcher.Resume(map, port, write) && v[90] == 1);

	std::vector<int> keys{0, 147}, actual{0, -1};
	bool confirm = false, signal = false, stop = false;
	int result = 0;
	Game_Netplay::PartyFrame frame{keys, actual, 12, 1, false, confirm, signal, stop, result};
	v[1] = 2;
	assert(run(map, "@netplay frame active > 2") && !v[2]);
	assert(run(map, "@netplay frame active > 2", &frame) && v[2] == 1);
	assert(run(map, "@netplay frame ok 1 > 3", &frame) && v[3] == 1);
	assert(run(map, "@netplay frame up 1 > 3", &frame) && v[3] == 0);
	assert(run(map, "@netplay frame input 1 > 3..4", &frame) && v[3] == 147 && v[4] == 2 && confirm);
	const auto count = port.calls.size();
	assert(!run(map, "@netplay world hit 1 > 80..82", &frame));
	assert(!run(map, "@netplay rank submit 1..3 > 90..92", &frame));
	assert(port.calls.size() == count && !map.pending);
	assert(run(map, "@netplay frame signal 1", &frame) && signal);
	assert(run(map, "@netplay frame finish 1", &frame) && stop && result == 2);
	std::cout << std::size(commands) << " signatures, event ownership, reconciliation, simulation guards passed.\n";
}
