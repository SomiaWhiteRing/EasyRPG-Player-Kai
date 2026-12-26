// Run from the project root: c++ -std=c++17 tools/netplay_party_commands.cpp -o commands && ./commands
#include "../src/netplay_party_commands.h"
#include <cassert>

struct Variables {
	std::array<int, 51> data{};
	bool IsValid(int v) const { return v > 0 && v <= 50; }
	int Get(int v) const { return data.at(v); }
};

struct Port {
	int opens = 0, sends = 0, policy = 0;
	std::string operation;
	std::array<int, 6> values{};
	void Hybrid(int v) { policy = v; }
	void Extension(const char* name, const std::array<int,6>& packet, int count) {
		operation = name; values = packet; ++sends;
		assert(count >= 0 && count <= 6);
	}
	void Inspect(const char* name, int id, int field, std::array<int,6>& out) {
		operation = name;
		out = {id, field, 3, 4, 5, 6};
	}
	std::array<int, 7> args{};
	void Open(int a,int b,int c,int d,int e,int f,int g) { ++opens; args = {a,b,c,d,e,f,g}; }
	void Ready(int) { ++sends; }
	void Close() { ++sends; }
	void Reset() { ++sends; }
	bool Launch() { return true; }
	bool Begin() { return false; }
	void Send(int,int) { ++sends; }
	int Get(std::string name) { return name == "phase" ? 3 : 1; }
	bool Receive(std::array<int,2>& out) { out = {4,0}; return true; }
	void Zone(int) {}
	void Pose(int,int,int) {}
	bool Position(int s, std::array<int,3>& out) {
		if (s != 7) return false;
		out = {0,8,4};
		return true;
	}
	void CompareExchange(int,int,int) { ++sends; }
	int Shared(int key) { return key * 2; }
	bool IsReady(int s) { return s == 7; }
};

int main() {
	Variables vars;
	Port port;
	Game_Netplay::PartyFrame* active = nullptr;
	auto& v = vars.data;
	auto call = [&](const char* text) {
		std::istringstream args(text);
		Game_Netplay::PartyCommand(args, vars, [&](int k,int value){ v.at(k) = value; }, port, active);
	};
	v[1] = 2; v[2] = 110;
	call("hybrid 1");
	assert(port.policy == 2);
	call("spawn 1..6");
	assert(port.operation == "spawn" && port.values[1] == 110 && port.sends == 1);
	call("act 1 1 2");
	assert(port.operation == "act" && port.values[2] == 110);
	call("decide 1 2");
	assert(port.sends == 2);
	call("smooth 1..6");
	assert(v[3] == 2 && v[4] == 110 && v[6] == 4);
	call("event 1 2 3 3 5 6");
	assert(port.operation == "smooth");
	call("publish");
	assert(port.operation == "publish");
	call("answer 7..9");
	assert(v[9] == 3);
	call("entity 1..6");
	assert(v[6] == 5);
	port.sends = 0;
	v = {};
	v[1] = 438;
	call("open 1");
	assert((port.args == std::array<int,7>{438,0,0,2,0,0,1}));
	v[2] = 1; v[3] = 3; v[4] = 7; v[5] = 0; v[6] = 99;
	call("create 1 2 3 4 5 6");
	assert((port.args == std::array<int,7>{438,1,1,3,7,0,99}));
	call("create 1..6");
	assert((port.args == std::array<int,7>{438,1,1,3,7,0,99}));
	call("create 1 2..5 6");
	assert((port.args == std::array<int,7>{438,1,1,3,7,0,99}));
	for (auto bad : {"open 1..", "open ..1", "open 2..1", "open 3..3", "open 1..7",
			"open 3 1..6", "open 49..51", "open 1...4", "open 1..3..6", "open 0", "open 1+2", "join -1", "open 1 2 3 4 5 6 7", "open 51", "open 1 x",
			"open 123456789012345678901", "open 1 @netplay", "open", "create 1 2 3 0"}) call(bad);
	assert(port.opens == 4);
	call("receive 7 8 9");
	assert(v[7] == 4 && v[8] == 0 && v[9] == 1);
	call("pose_at 4 11..14");
	assert(!v[11] && v[12] == 8 && v[13] == 4 && v[14] == 1);
	call("pose_at 5 11 12 13 14");
	assert(!v[11] && !v[12] && !v[13] && !v[14]);
	call("phase 10");
	call("ready_at 4 11");
	assert(v[10] == 3 && v[11] == 1);
	bool confirm = false, signal = false, stop = false;
	int result = 0;
	std::vector<int> keys{0,1,3,4,5,6,128}, actual{0,1,3,-1,5,6,128};
	Game_Netplay::PartyFrame f{keys, actual, 57, 5, false, confirm, signal, stop, result};
	active = &f;
	call("send 1 2"); call("open 1"); call("cas 1 2 3"); call("close");
	assert(port.opens == 4 && port.sends == 0);
	call("input_at 4 11 12");
	assert(v[11] == 128 && v[12] == 1);
	call("input_at 2 11 12");
	assert(!v[11] && v[12] == 1);
	call("input_at 1 11 12");
	assert(!v[11] && !v[12]);
	call("input_at 7 11");
	assert(v[11] == 4 && !confirm);
	call("input_at 7 11 12");
	assert(v[11] == 4 && v[12] == 2 && confirm);
	call("active 15"); call("phase 16"); call("count 17"); call("frame 18"); call("self 19");
	assert(v[15] == 1 && v[16] == 4 && v[17] == 7 && v[18] == 57 && v[19] == 5);
	call("pulse 4 15"); call("right 3 16"); call("left 3 17"); call("ok 1 18");
	assert(v[15] == 1 && v[16] == 1 && v[17] == 1 && v[18] == 0);
	call("signal 2"); call("stop 4");
	assert(signal && stop && result == 7);
}
