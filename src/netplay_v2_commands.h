#ifndef EP_NETPLAY_V2_COMMANDS_H
#define EP_NETPLAY_V2_COMMANDS_H

#include "game_netplay.h"
#include "netplay_party_commands.h"
#include "netplay_v2_catalog.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <iterator>
#include <map>
#include <utility>

namespace Game_Netplay::V2 {

using Values = std::array<int, 6>;
struct Call {
	const Signature* sig = nullptr;
	Values ids{};
	int Output(int i) const { return ids[sig->inputs + i]; }
};

inline std::string_view Token(std::string_view& s) {
	const auto start = s.find_first_not_of(' ');
	if (start == s.npos) {
		s = {};
		return {};
	}
	s.remove_prefix(start);
	const auto token = s.substr(0, s.find(' '));
	s.remove_prefix(token.size());
	return token;
}

inline bool Recognized(std::string_view comment) {
	if (Token(comment) != "@netplay") return false;
	const auto domain = Token(comment);
	// The original two-seat transport owns "@netplay frame <variable>".
	// Only an alphabetic subcommand selects the new frame namespace.
	if (domain == "frame") {
		const auto action = Token(comment);
		return !action.empty() && action.front() >= 'a' && action.front() <= 'z';
	}
	return std::binary_search(std::begin(domains), std::end(domains), domain);
}

// Avoid allocating strings on every button query. Command words are ASCII,
// a range expands only after bounds checking, and no parse error has effects.
template<class Valid>
bool Parse(std::string_view comment, Valid valid, Call& call) {
	if (Token(comment) != "@netplay") return false;
	std::array<char, 32> buffer{};
	size_t len = 0;
	auto append = [&](std::string_view word) {
		if (word.empty() || word.size() >= buffer.size() - len) return false;
		if (len) buffer[len++] = ' ';
		std::copy(word.begin(), word.end(), buffer.begin() + len);
		len += word.size();
		return true;
	};
	const auto domain = Token(comment);
	const auto verb = Token(comment);
	if (!append(domain) || !append(verb)) return false;
	if (domain == "sys" && verb == "has" && !append(Token(comment))) return false;
	const std::string_view name(buffer.data(), len);
	const auto sig = std::lower_bound(std::begin(commands), std::end(commands), name,
		[](const Signature& item, std::string_view key){ return item.name < key; });
	if (sig == std::end(commands) || sig->name != name) return false;
	bool writing = false;
	int n = 0;
	auto id = [](std::string_view text, int& value) {
		const auto end = text.data() + text.size();
		const auto parsed = std::from_chars(text.data(), end, value);
		return parsed.ec == std::errc{} && parsed.ptr == end && value > 0;
	};
	for (;;) {
		const auto arg = Token(comment);
		if (arg.empty()) break;
		if (arg == ">") {
			if (writing || !sig->outputs || n != sig->inputs) return false;
			writing = true;
			continue;
		}
		const auto split = arg.find("..");
		int first = 0;
		if (!id(arg.substr(0, split), first)) return false;
		int last = first;
		if (split != arg.npos && (!id(arg.substr(split + 2), last) || last <= first)) return false;
		if (last - first >= sig->inputs + (writing ? sig->outputs : 0) - n) return false;
		for (int j = 0; j <= last - first; ++j) {
			const int value = first + j;
			if (!valid(value)) return false;
			if (writing && std::find(call.ids.begin(), call.ids.begin() + n, value) != call.ids.begin() + n)
				return false;
			call.ids[n++] = value;
		}
	}
	if (n != sig->inputs + sig->outputs) return false;
	call.sig = sig;
	return true;
}

inline bool Simulate(std::string_view name, PartyFrame* frame, int input, Values& answer) {
	if (name == "frame active") {
		answer[0] = frame != nullptr;
		return true;
	}
	if (!frame) return false;
	if (name == "frame index") answer[0] = frame->index;
	else if (name == "frame count") answer[0] = static_cast<int>(frame->keys.size());
	else if (name == "frame known") {
		frame->confirm |= !frame->known;
		answer[0] = frame->known;
	} else if (name == "frame signal") frame->signal |= input != 0;
	else if (name == "frame finish") {
		frame->result = input;
		frame->stop = true;
	} else if (input > 0 && input <= static_cast<int>(frame->keys.size())) {
		const int keys = frame->keys[input - 1];
		if (name == "frame input") {
			answer[0] = keys;
			answer[1] = frame->actual[input - 1] < 0 ? 2 : 1;
			frame->confirm |= answer[1] == 2;
		} else {
			const int mask = name == "frame left" ? 1 : name == "frame right" ? 2 :
				name == "frame up" ? 4 : name == "frame down" ? 8 : name == "frame ok" ? 16 :
				name == "frame cancel" ? 32 : name == "frame shift" ? 64 : 128;
			answer[0] = (keys & mask) != 0;
		}
	}
	return true;
}

class Dispatcher {
	using Clock = std::chrono::steady_clock;
	struct Request {
		Call call;
		Clock::time_point deadline;
		int map;
	};
	std::map<int, Request> requests;
	int serial = 0;

	bool Busy(int id) const {
		for (const auto& item : requests) {
			const auto& call = item.second.call;
			for (int i = 0; i < call.sig->outputs; ++i)
				if (call.Output(i) == id) return true;
		}
		return false;
	}

	template<class Write>
	static void Store(const Call& call, const Values& answer, Write write) {
		for (int i = 0; i < call.sig->outputs; ++i)
			write(call.Output(i), i && call.sig->kind == Kind::Wait && answer[0] != 1 ? 0 : answer[i]);
	}

	template<class Port, class Write>
	void Complete(Event& event, int id, const Request& req, Values& out, Port& port, Write write) {
		event.pending = 0;
		requests.erase(id);
		if (req.call.sig->name == "sys check") {
			const auto old = requests.find(event.uncertain);
			if (old != requests.end() && out[0] != -11) {
				Store(old->second.call, out, write);
				port.Drop(event.uncertain);
				requests.erase(old);
				event.uncertain = 0;
				out[0] = 1;
			}
		} else if (out[0] == -11) {
			event.uncertain = id;
			requests.emplace(id, req);
		} else if (req.call.sig->name == "match loaded" && out[0] == 1 && !port.Begin(req.map)) {
			out[0] = -7;
		}
		Store(req.call, out, write);
	}

public:
	void Reset() { requests.clear(); }
	bool Busy() const { return !requests.empty(); }

	template<class Port>
	void Cancel(Event& event, Port& port) {
		for (const int id : {event.pending, event.uncertain})
			if (id && requests.erase(id)) port.Drop(id);
		event = {};
	}

	template<class Port, class Write>
	bool Resume(Event& event, Port& port, Write write) {
		const auto it = requests.find(event.pending);
		if (it == requests.end()) {
			event.pending = 0;
			event.fault = -7;
			return true;
		}
		Values out{};
		if (!port.Poll(event.pending, out)) {
			if (Clock::now() < it->second.deadline) return false;
			const auto name = it->second.call.sig->name;
			out[0] = name == "sys check" || name == "map cas" || name == "table play" ||
				name == "table judge" || name == "world loot" || name == "world hit" ||
				name == "world cas" || name == "raid cas" || name == "rank submit" ||
				name == "notes post" || name == "notes erase" || name == "notes flag" ||
				name == "ghost publish" || name == "build publish" ? -11 : -9;
			if (out[0] == -9 || name == "sys check") port.Drop(event.pending);
		}
		const auto req = it->second;
		Complete(event, event.pending, req, out, port, write);
		return true;
	}

	// A negative fault here is a malformed command or an event using another
	// event's output. Neither is allowed to start a network operation.
	template<class Variables, class Write, class Port>
	bool Run(Event& event, const Call& call, Variables& vars, Write write, Port& port,
			int map, PartyFrame* frame, bool in_simulation) {
		const auto& sig = *call.sig;
		const auto op = sig.name;
		const auto fail = [&](int reason) { event.fault = reason; return false; };
		if (event.pending || (in_simulation && sig.kind != Kind::Frame)) return fail(-6);
		for (int i = 0; i < sig.outputs; ++i) {
			if (!Busy(call.Output(i))) continue;
			if (sig.kind != Kind::Wait || !i) return fail(-6);
			write(call.Output(0), -6);
			event.fault = -6;
			return true;
		}
		Values in{}, out{};
		int count = sig.inputs;
		for (int i = 0; i < count; ++i) in[i] = vars.Get(call.ids[i]);
		const int previous = std::exchange(event.fault, 0);
		if (sig.kind == Kind::Frame) {
			if (!Simulate(op, frame, in[0], out)) return fail(-6);
		} else if (op == "sys version") out[0] = 2;
		else if (op == "sys fault") out[0] = previous;
		else {
			if (op == "sys check") {
				if (!event.uncertain || !requests.count(event.uncertain)) {
					write(call.Output(0), -7);
					event.uncertain = 0;
					return true;
				}
				in[0] = event.uncertain;
				count = 1;
			} else if (sig.kind == Kind::Wait && event.uncertain) {
				Store(call, Values{-11}, write);
				return true;
			}
			do { serial = serial == 2147483647 ? 1 : serial + 1; } while (requests.count(serial));
			if (sig.kind != Kind::Wait) {
				if (!port.Run(sig, in, count, map, serial, out)) return fail(-6);
			} else {
				if (requests.size() >= 64 && op != "sys check") {
					Store(call, Values{-10}, write);
					return true;
				}
				const bool bulk = op == "ghost publish" || op == "ghost load" || op == "world enter" ||
					op == "world visit" || op == "world go" || op == "raid enter" || op == "raid leave";
				const Request req{call, Clock::now() + std::chrono::seconds(bulk ? 30 : 10), map};
				if (port.Run(sig, in, count, map, serial, out)) {
					Complete(event, serial, req, out, port, write);
				} else {
					event.pending = serial;
					requests.emplace(serial, req);
					Store(call, Values{}, write);
				}
				return true;
			}
		}
		Store(call, out, write);
		return true;
	}
};
}
#endif
