#ifndef EP_NETPLAY_PARTY_COMMANDS_H
#define EP_NETPLAY_PARTY_COMMANDS_H

#include <array>
#include <charconv>
#include <sstream>
#include <string>
#include <vector>

namespace Game_Netplay {

// @netplay party uses the stock editor's Comment command. Every numeric
// operand is a database variable ID. No expression or script evaluation.
struct PartyFrame {
	const std::vector<int>& keys;
	const std::vector<int>& actual;
	int index;
	int seat;
	bool known;
	bool& confirm;
	bool& signal;
	bool& stop;
	int& result;
};

template<class Variables, class Write, class Port>
void PartyCommand(std::istringstream& args, Variables& vars, Write write, Port& port, PartyFrame* frame) {
	std::string op;
	if (!(args >> op)) return;
	std::array<int, 6> id{};
	int n = 0;
	std::string token;
	// A compact contiguous range keeps even six five-digit IDs inside a
	// single comment field. Expand into the same bounded operand array.
	const auto parse_id = [&](const char* begin, const char* end, int& value) {
		const auto parsed = std::from_chars(begin, end, value);
		return parsed.ec == std::errc() && parsed.ptr == end && value > 0 && vars.IsValid(value);
	};
	while (args >> token) {
		const auto separator = token.find("..");
		const auto* begin = token.data();
		const auto* end = begin + token.size();
		const auto* split = separator == std::string::npos ? end : begin + separator;
		int first = 0;
		if (!parse_id(begin, split, first)) return;
		int last = first;
		if (split != end && (!parse_id(split + 2, end, last) || last <= first)) return;
		if (last - first >= static_cast<int>(id.size()) - n) return;
		for (int i = 0; i <= last - first; ++i) {
			if (!vars.IsValid(first + i)) return;
			id[n++] = first + i;
		}
	}
	const auto read = [&](int i) { return vars.Get(id[i]); };
	const auto put = [&](int i, int value) { write(id[i], value); };
	const auto different = [&](int first) {
		for (int i = first; i < n; ++i)
			for (int j = first; j < i; ++j)
				if (id[i] == id[j]) return false;
		return true;
	};
	if (op == "active" && n == 1) { put(0, frame != nullptr); return; }
	if (op == "input_at" && (n == 2 || n == 3) && different(1)) {
		const int seat = read(0);
		const bool valid = frame && seat > 0 && seat <= static_cast<int>(frame->keys.size());
		put(1, valid ? frame->keys[seat - 1] : 0);
		if (n == 3) {
			const int status = !valid ? 0 : (frame->actual[seat - 1] < 0 ? 2 : 1);
			if (status == 2) frame->confirm = true;
			put(2, status);
		}
		return;
	}
	// Stock RM2k event arithmetic has no bitwise AND. Authors can branch
	// directly on a button without reconstructing bit fields in the editor.
	if (n == 2 && (op == "left" || op == "right" || op == "up" || op == "down" ||
			op == "ok" || op == "cancel" || op == "shift" || op == "pulse")) {
		const int seat = read(0);
		const int mask = op == "left" ? 1 : op == "right" ? 2 : op == "up" ? 4 : op == "down" ? 8 :
			op == "ok" ? 16 : op == "cancel" ? 32 : op == "shift" ? 64 : 128;
		put(1, frame && seat > 0 && seat <= static_cast<int>(frame->keys.size()) &&
			(frame->keys[seat - 1] & mask));
		return;
	}
	if (frame) {
		// No reads of mutable room state during prediction or resimulation.
		if (op == "stop" && n <= 1) {
			frame->result = n ? read(0) : 0;
			frame->stop = true;
		} else if (n == 1) {
			if (op == "frame") put(0, frame->index);
			else if (op == "self") put(0, frame->seat);
			else if (op == "count") put(0, static_cast<int>(frame->keys.size()));
			else if (op == "phase") put(0, 4);
			else if (op == "signal") frame->signal |= read(0) != 0;
			else if (op == "known") {
				frame->confirm |= !frame->known;
				put(0, frame->known);
			}
		}
		return;
	}
	// Every operand is still an RM variable number. The fixed arities keep
	// malformed comments from consuming an event or mutating the room.
	if (op == "hybrid" && n == 1) { port.Hybrid(read(0)); return; }
	struct Operation { const char* name; int inputs; int outputs; };
	static constexpr Operation operations[] = {
		{"turns",4,0}, {"act",3,0}, {"decide",3,0},
		{"turn",0,3}, {"request",0,4}, {"event",0,6},
		{"arena",4,0}, {"spawn",6,0}, {"patrol",3,0}, {"timer",3,0}, {"attr",3,0},
		{"chest",5,0}, {"loot",1,0}, {"opened",1,0},
		{"hero",2,0}, {"step",2,0}, {"hit",1,0},
		{"entity",1,5}, {"smooth",2,4}, {"get_attr",2,1}, {"clock",1,2},
		{"post",3,0}, {"notes",1,0}, {"erase",1,0}, {"flag",1,0},
		{"score",2,0}, {"rank",2,0}, {"record",1,0}, {"sample",4,0},
		{"publish",0,0}, {"ghost",2,0}, {"point",2,0},
		{"answer",0,6}
	};
	for (auto item : operations) {
		if (op != item.name) continue;
		if (op == "answer") {
			if (!n) return;
			item.outputs = n;
		}
		if (n != item.inputs + item.outputs || !different(item.inputs)) return;
		std::array<int, 6> values{};
		if (item.outputs) {
			port.Inspect(item.name, item.inputs ? read(0) : 0, item.inputs > 1 ? read(1) : 0, values);
			for (int i = 0; i < item.outputs; ++i) put(item.inputs + i, values[i]);
		} else {
			for (int i = 0; i < n; ++i) values[i] = read(i);
			port.Extension(item.name, values, n);
		}
		return;
	}
	if ((op == "open" || op == "create" || op == "join") && n >= 1) {
		const int kind = op == "open" ? 0 : op == "create" ? 1 : 2;
		port.Open(read(0), kind, n > 1 ? read(1) : 0, n > 2 ? read(2) : 2,
			n > 3 ? read(3) : 0, n > 4 ? read(4) : 0, n > 5 ? read(5) : 1);
	} else if (op == "close" && !n) port.Close();
	else if (op == "reset" && !n) port.Reset();
	else if (op == "ready" && n == 1) port.Ready(read(0));
	else if (op == "launch" && n <= 1) {
		const bool sent = port.Launch();
		if (n) put(0, sent);
	} else if (op == "begin" && n <= 1) {
		const bool started = port.Begin();
		if (n) put(0, started);
	} else if (op == "send" && n == 2) port.Send(read(0), read(1));
	else if (op == "receive" && n == 3 && different(0)) {
		std::array<int, 2> message{};
		const bool has = port.Receive(message);
		put(0, message[0]); put(1, message[1]); put(2, has);
	} else if (op == "zone" && n == 1) port.Zone(read(0));
	else if (op == "pose" && n == 3) port.Pose(read(0), read(1), read(2));
	else if (op == "pose_at" && n == 5 && different(1)) {
		std::array<int, 3> position{};
		const bool has = port.Position(read(0), position);
		for (int i = 0; i < 3; ++i) put(i + 1, position[i]);
		put(4, has);
	} else if (op == "cas" && n == 3) port.CompareExchange(read(0), read(1), read(2));
	else if (op == "shared" && n == 2) put(1, port.Shared(read(0)));
	else if (op == "ready_at" && n == 2) put(1, port.IsReady(read(0)));
	else if (n == 1) {
		if (op == "capabilities") put(0, port.Get("available"));
		else if (op == "cas_status") put(0, port.Get("casStatus"));
		else if (op == "phase" || op == "count" || op == "self" || op == "host" ||
			op == "mode" || op == "match" || op == "seed" || op == "error" ||
			op == "result" || op == "role" || op == "map" || op == "recovering" ||
			op == "direct" || op == "via_rtc" || op == "world" || op == "persistent" ||
			op == "team" || op == "archive" || op == "wallet" || op == "status" || op == "ordered")
			put(0, port.Get(op.c_str()));
	}
}

}
#endif
