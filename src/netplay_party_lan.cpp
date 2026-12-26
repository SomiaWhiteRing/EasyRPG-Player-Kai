// Native party rooms use a separate discovery protocol and a TCP star.
// Only the socket adapter differs in the standalone POSIX loopback test.
#if defined(HAVE_NLOHMANN_JSON) && (defined(_WIN32) || defined(KAI_PARTY_LAN_TEST))
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "netplay_party_transport.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdint>
#include <cstring>
#include <deque>
#include <list>
#include <map>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
using Packet = std::array<int, 9>;
using Triple = std::array<int, 3>;
constexpr int magic = 0x4b505431; // KPT1
constexpr unsigned short discovery_port = 39220;
constexpr std::size_t queue_bytes = 1024 * 1024;
constexpr int ahead = 120;
// Service budget: one complete lookahead window must fit a connection queue.
constexpr int capacity = static_cast<int>(queue_bytes / (sizeof(Packet) * ahead));
enum Op { Query = 1, Offer, Join, State, Ready, Loaded, Input, Finish, Message,
	Zone, Pose, Gone, Clear, Cas, Shared, Ping, Turns, Act, Decide, Turn, Event, Reply };
static_assert(sizeof(Packet) == 36);

#ifdef _WIN32
using Handle = SOCKET;
using AddressLength = int;
constexpr Handle invalid = INVALID_SOCKET;
constexpr int send_flags = 0;
bool Blocked() { return WSAGetLastError() == WSAEWOULDBLOCK; }
bool Available() {
	static const bool ready = [] {
		WSADATA data{};
		return WSAStartup(MAKEWORD(2, 2), &data) == 0;
	}();
	return ready;
}
bool Nonblocking(Handle fd) {
	u_long yes = 1;
	return ioctlsocket(fd, FIONBIO, &yes) == 0;
}
void Release(Handle fd) { closesocket(fd); }
#else
using Handle = int;
using AddressLength = socklen_t;
constexpr Handle invalid = -1;
constexpr int send_flags = MSG_NOSIGNAL;
bool Blocked() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS; }
bool Available() { return true; }
bool Nonblocking(Handle fd) { return fcntl(fd, F_SETFL, O_NONBLOCK) == 0; }
void Release(Handle fd) { close(fd); }
#endif

struct Socket {
	Handle fd = invalid;
	Socket() = default;
	Socket(const Socket&) = delete;
	Socket& operator=(const Socket&) = delete;
	~Socket() { Reset(); }
	bool Reset(Handle handle = invalid) {
		if (fd != invalid) Release(fd);
		fd = handle;
		if (fd != invalid && !Nonblocking(fd)) Release(std::exchange(fd, invalid));
		return fd != invalid;
	}
	void Enable(int level, int option) {
		int yes = 1;
		setsockopt(fd, level, option, reinterpret_cast<const char*>(&yes), sizeof(yes));
	}
	bool Bind(unsigned short port) {
		sockaddr_in address{};
		address.sin_family = AF_INET;
		address.sin_port = htons(port);
		return bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0;
	}
};

using Wire = std::array<std::uint32_t, 9>;
Wire Encode(const Packet& p) {
	Wire wire{};
	for (std::size_t i = 0; i < p.size(); ++i) wire[i] = htonl(static_cast<std::uint32_t>(p[i]));
	return wire;
}
Packet Decode(const char* data) {
	Wire wire;
	std::memcpy(wire.data(), data, sizeof(wire));
	Packet p{};
	for (std::size_t i = 0; i < p.size(); ++i) p[i] = static_cast<int>(ntohl(wire[i]));
	return p;
}

struct Link {
	Socket socket;
	int seat = 0;
	bool connecting = false, failed = false, ordered = false;
	std::string input, output;
	Clock::time_point seen = Clock::now(), ping = seen;
	void Queue(const Packet& p) {
		if (output.size() + sizeof(Wire) > queue_bytes) { failed = true; return; }
		auto wire = Encode(p);
		output.append(reinterpret_cast<const char*>(wire.data()), sizeof(wire));
	}
	bool Flush() {
		if (failed || output.empty() || connecting) return !failed;
		const int written = static_cast<int>(send(socket.fd, output.data(), static_cast<int>(output.size()), send_flags));
		if (written < 0) return Blocked();
		output.erase(0, written);
		return written > 0;
	}
	bool Connected() {
		int error = 0;
		AddressLength size = sizeof(error);
		sockaddr_in remote{};
		AddressLength length = sizeof(remote);
		if (getsockopt(socket.fd, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &size) != 0 || error)
			return false;
		connecting = getpeername(socket.fd, reinterpret_cast<sockaddr*>(&remote), &length) != 0;
		return true;
	}
};

struct Player {
	bool ready = false, loaded = false, finished = false;
	int next = 0, zone = 0;
	bool moved = false;
	Triple position{};
};

struct Session {
	Socket udp, listener;
	std::list<Link> links;
	int phase = 0, error = 0, self = 0, mode = 0, room = 0, kind = 0;
	int minimum = 0, maximum = 0, rules = 0, port = 0, generation = 0;
	int match = 0, seed = 0, map = 0, result = 0, last = -1, cas_status = 0, complete = 0;
	Clock::time_point deadline{}, query_at{}, progress{};
	std::vector<Player> players;
	std::map<int, Triple> positions;
	std::map<int, int> shared;
	std::deque<std::array<int, 2>> messages;
	std::deque<Triple> frames;
	using Fields = std::array<int, 6>;
	std::deque<Fields> events;
	Fields turn{}, request{}, answer{};
	int status = 0, counter = 0, delay = 0, low_code = 0, high_code = 0;
	bool ordered = false;
	Clock::time_point turn_deadline{};

	bool CancelTurns() {
		// A roster change invalidates a pending ballot. Only the host saw its
		// payload, so use the same empty action on all peers. Reserve one extra
		// queue entry for cancellation, then fail closed on further overflow.
		if (turn[2]) {
			if (events.size() >= 257) return false;
			events.push_back({turn[0], turn[1], 0, 0, 0, -2});
		}
		turn = request = answer = {};
		status = -7;
		return true;
	}

	bool Host() const { return listener.fd != invalid; }
	int Count() const { return static_cast<int>(players.size()); }
	bool Seat(int n) const { return n > 0 && n <= Count(); }

	// The event may close the room as soon as it observes phase 5. Do not
	// expose that transition while a terminal packet is still in user space.
	int VisiblePhase() const {
		if (phase == 5 && Host()) {
			for (const auto& link : links)
				if (link.seat && !link.output.empty()) return 4;
		}
		return phase;
	}

	void Close(int why = 0) {
		udp.Reset();
		listener.Reset();
		links.clear();
		turn = request = answer = {};
		events.clear();
		status = counter = 0;
		ordered = false;
		players.clear();
		shared.clear();
		positions.clear();
		messages.clear();
		frames.clear();
		phase = why ? -1 : 0;
		error = why;
		self = match = map = seed = result = mode = generation = cas_status = complete = 0;
		last = -1;
	}

	Packet Hello(int op) const { return {op, magic, room, mode, minimum, maximum, rules, op == Join && mode == 2 ? 1 : 0}; }
	bool Compatible(const Packet& p) const {
		return p[1] == magic && p[2] == room && p[3] == mode && p[4] == minimum &&
			p[5] == maximum && p[6] == rules;
	}

	void Open(int number, int action, int sync, int low, int high, int role, int version) {
		Close();
		if (role != 0) return Close(3); // native seats only, no spectator stream
		if (number <= 0 || number > 999999 || action < 0 || action > 2 || sync < 0 || sync > 2 ||
				low < 1 || high < 0 || (high && low > high) || version < 0) return Close(5);
		if (low > capacity) return Close(10);
		if (!Available() || !udp.Reset(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP))) return Close(9);
		udp.Enable(SOL_SOCKET, SO_BROADCAST);
		if (!udp.Bind(0)) return Close(9);
		room = number;
		kind = action;
		mode = sync;
		minimum = low;
		maximum = high;
		rules = version;
		phase = 1;
		query_at = {};
		deadline = Clock::now() + (kind == 2 ? 3500ms : 600ms);
	}

	void Publish() {
		for (auto& link : links) if (link.seat)
			link.Queue({State, generation, match, phase, Count(), link.seat, seed, map, phase == 2 && ordered ? -1 : result});
	}

	void Lobby() {
		if (!CancelTurns()) { phase = -1; error = 10; return; }
		ordered = mode == 2 && std::all_of(links.begin(), links.end(),
			[](const Link& link) { return !link.seat || link.ordered; });
		generation = generation % 999999 + 1;
		self = 1;
		// Reset readiness and poses, but retain subscriptions by connection.
		// A newly admitted link initially has a seat beyond the old roster.
		std::vector<Player> roster(1);
		if (!players.empty()) roster.front().zone = players.front().zone;
		for (auto& link : links) if (link.seat) {
			auto& member = roster.emplace_back();
			if (Seat(link.seat)) member.zone = players[link.seat - 1].zone;
			link.seat = static_cast<int>(roster.size());
		}
		players.swap(roster);
		phase = 2;
		match = seed = result = map = complete = error = 0;
		last = -1;
		messages.clear();
		positions.clear();
		frames.clear();
		Publish();
	}

	void Create() {
		if (!listener.Reset(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) || !listener.Bind(0) ||
				listen(listener.fd, SOMAXCONN) != 0) return Close(9);
		sockaddr_in address{};
		AddressLength size = sizeof(address);
		if (getsockname(listener.fd, reinterpret_cast<sockaddr*>(&address), &size) != 0 ||
				!udp.Reset(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP))) return Close(9);
		port = ntohs(address.sin_port);
		udp.Enable(SOL_SOCKET, SO_REUSEADDR);
		if (!udp.Bind(discovery_port)) return Close(9);
		Lobby();
	}

	void Discover(Clock::time_point now) {
		if (!Host() && now >= query_at) {
			query_at = now + 200ms;
			sockaddr_in target{};
			target.sin_family = AF_INET;
			target.sin_port = htons(discovery_port);
			const auto wire = Encode(Hello(Query));
			for (auto addr : {std::uint32_t(INADDR_BROADCAST), std::uint32_t(INADDR_LOOPBACK)}) {
				target.sin_addr.s_addr = htonl(addr);
				sendto(udp.fd, reinterpret_cast<const char*>(wire.data()), sizeof(wire), 0,
					reinterpret_cast<sockaddr*>(&target), sizeof(target));
			}
		}
		for (int i = 0; i < 16; ++i) {
			sockaddr_in address{};
			AddressLength size = sizeof(address);
			char bytes[sizeof(Wire) + 1];
			const auto n = recvfrom(udp.fd, bytes, sizeof(bytes), 0, reinterpret_cast<sockaddr*>(&address), &size);
			if (n < 0) break;
			if (n != static_cast<int>(sizeof(Wire))) continue;
			const auto p = Decode(bytes);
			if (p[1] != magic || p[2] != room) continue;
			if (Host() && p[0] == Query) {
				auto reply = Hello(Offer);
				reply[7] = port;
				reply[8] = (phase != 2 || Count() >= (maximum ? std::min(maximum, capacity) : capacity)) ? 2 : 0;
				const auto wire = Encode(reply);
				sendto(udp.fd, reinterpret_cast<const char*>(wire.data()), sizeof(wire), 0,
					reinterpret_cast<sockaddr*>(&address), size);
			} else if (!Host() && p[0] == Offer && p[7] > 0 && p[7] <= 65535) {
				if (!Compatible(p)) return Close(3);
				if (kind == 1 || p[8]) return Close(2);
				udp.Reset();
				auto& link = links.emplace_back();
				if (!link.socket.Reset(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))) return Close(9);
				link.socket.Enable(IPPROTO_TCP, TCP_NODELAY);
				address.sin_port = htons(static_cast<unsigned short>(p[7]));
				link.connecting = connect(link.socket.fd, reinterpret_cast<sockaddr*>(&address), size) != 0;
				if (link.connecting && !Blocked()) return Close(9);
				link.Queue(Hello(Join));
				deadline = now + 5s;
				return;
			}
		}
		if (!Host() && now >= deadline) {
			if (kind == 2) Close(1);
			else Create();
		}
	}

	// Apply a server packet. The host uses the same receive queue as a guest,
	// including the echo for its own input and self-directed messages.
	bool Apply(const Packet& p) {
		const int a = p[3], b = p[4], c = p[5];
		if (p[0] == State && !Host()) {
			if (a < 2 || a > 5 || b < 1 || b > capacity || (maximum && b > maximum) ||
					c < 2 || c > b || p[1] < 1) return false;
			if (a == 2) {
				if (!CancelTurns()) return false;
				ordered = mode == 2 && p[8] == -1;
				players.assign(b, {});
				self = c;
				generation = p[1];
				messages.clear();
				positions.clear();
				frames.clear();
				complete = 0;
			} else if (phase != a - 1 || generation != p[1] || b != Count() || self != c ||
					p[2] < 1 || p[2] > 999999 || p[6] < 1 || p[6] > 999999 ||
					(a > 3 && (p[2] != match || p[6] != seed))) return false;
			phase = a;
			match = p[2];
			seed = p[6];
			map = p[7];
			result = p[8];
			return true;
		}
		if (generation != p[1] || match != p[2]) return false;
		if (p[0] == Ready && Seat(a)) players[a - 1].ready = b != 0;
		else if (p[0] == Input && phase == 4 && Seat(a) && b >= 0 && b < INT_MAX && c >= 0 && c <= 255) {
			if (b != players[a - 1].next || b - complete >= ahead || frames.size() >= queue_bytes / sizeof(Triple))
				return false;
			++players[a - 1].next;
			frames.push_back({a, b, c});
			if (b == complete && std::all_of(players.begin(), players.end(), [&](auto& s) { return s.next > complete; })) {
				++complete;
				progress = Clock::now();
			}
		} else if (p[0] == Message && Seat(a) && messages.size() < 256) messages.push_back({a, b});
		else if (p[0] == Turn && ordered) {
			turn = {a, b, c};
			request = {};
		} else if (p[0] == Event && ordered && events.size() < 256) {
			events.push_back({a, b, c, p[6], p[7], p[8]});
		} else if (p[0] == Reply && ordered) {
			status = a;
			answer = {b, c};
		} else if (p[0] == Clear) positions.clear();
		else if (p[0] == Gone) positions.erase(a);
		else if (p[0] == Pose && Seat(a)) positions[a] = {b, c, p[6]};
		else if ((p[0] == Shared || p[0] == Cas) && a >= 0 && a <= 999999) {
			if (b && !shared.count(a) && shared.size() >= 256) return false;
			if (b) shared[a] = b;
			else shared.erase(a);
			if (p[0] == Cas) cas_status = c;
		} else return false;
		return true;
	}

	void Deliver(Packet p, int to = 0) {
		p[1] = generation;
		p[2] = match;
		if ((!to || to == self) && !Apply(p)) { phase = -1; error = 10; return; }
		for (auto& link : links)
			if (link.seat && (!to || to == link.seat)) link.Queue(p);
	}

	void NextTurn(int seat, int policy) {
		if (policy && counter >= 999999) policy = 0;
		if (policy) ++counter;
		turn_deadline = Clock::now() + std::chrono::seconds(delay);
		Deliver({Turn, 0, 0, counter, policy ? seat : 0, policy});
	}

	void Verdict(int verdict, int value) {
		Deliver({Event, 0, 0, turn[0], turn[1], request[2], request[3], value, verdict});
		NextTurn(turn[1] % Count() + 1, verdict == -2 ? 0 : turn[2]);
	}

	void Ballot(int from, const Packet& p) {
		const int a = p[3], b = p[4], c = p[5], d = p[6];
		auto reply = [&](int ok, int id = 0, int outcome = 0) {
			Deliver({Reply, 0, 0, ok, id, outcome}, from);
		};
		if (p[0] == Turns && from == 1) {
			if (a == 0) {
				if (turn[2]) Verdict(-2, 0);
				return reply(1);
			}
			if (counter >= 999999 || turn[2] || a < 1 || a > 2 || Count() < minimum ||
					b < 0 || b > 3600 || c > d) return reply(-4);
			delay = b;
			low_code = c;
			high_code = d;
			NextTurn(1, a);
			return reply(1, counter);
		}
		if (!turn[2] || a != counter) return reply(-4);
		if (p[0] == Act && turn[1] == from && !request[0] && b >= low_code && b <= high_code) {
			request = {a, from, b, c};
			const bool automatic = turn[2] == 2;
			if (automatic) Verdict(1, c);
			return reply(1, a, automatic ? 1 : 0);
		}
		if (p[0] == Decide && from == 1 && request[0] && (b == 0 || b == 1)) {
			Verdict(b, b ? c : 0);
			return reply(1, a, b);
		}
		reply(-4);
	}

	void Launch() {
		if (!Host()) { error = 4; return; }
		if (phase != 2 || mode == 2 || Count() < minimum ||
				!std::all_of(players.begin(), players.end(), [](auto& s) { return s.ready; })) { error = 6; return; }
		static std::mt19937 rng(std::random_device{}());
		match = 1 + static_cast<int>(rng() % 999999);
		seed = 1 + static_cast<int>(rng() % 999999);
		error = 0;
		phase = 3;
		progress = Clock::now();
		Publish();
	}

	bool Action(int from, const Packet& p) {
		if (!Seat(from)) return false;
		const int a = p[3], b = p[4], c = p[5];
		if (p[1] != generation || p[2] != match) {
			// A roster change can overtake a pending CAS. Tell the same
			// connection it failed so its event never waits indefinitely.
			if (phase == 2 && p[0] == Cas && a >= 0 && a <= 999999)
				Deliver({Cas, 0, 0, a, shared.count(a) ? shared.at(a) : 0, -1}, from);
			return true;
		}
		auto& player = players[from - 1];
		if (phase == 2) {
			if (ordered && (p[0] == Turns || p[0] == Act || p[0] == Decide)) Ballot(from, p);
			else if (p[0] == Ready) Deliver({Ready, 0, 0, from, a != 0});
			else if (p[0] == Message && a >= 0 && a <= Count()) Deliver({Message, 0, 0, from, b}, a);
			else if (p[0] == Zone && a >= 0) {
				Deliver({Clear}, from);
				for (int i = 1; i <= Count(); ++i) if (i != from) {
					const auto& peer = players[i - 1];
					if (peer.zone == player.zone) Deliver({Gone, 0, 0, from}, i);
					if (peer.zone == a && peer.moved) {
						const auto& v = peer.position;
						Deliver({Pose, 0, 0, i, v[0], v[1], v[2]}, from);
					}
				}
				player.zone = a;
				player.moved = false;
			} else if (p[0] == Pose && c >= 0 && c <= 9) {
				player.position = {a, b, c};
				player.moved = true;
				for (int i = 1; i <= Count(); ++i)
					if (i != from && players[i - 1].zone == player.zone) Deliver({Pose, 0, 0, from, a, b, c}, i);
			} else if (p[0] == Cas && a >= 0 && a <= 999999) {
				const int old = shared.count(a) ? shared.at(a) : 0;
				const bool ok = old == b && (!c || shared.count(a) || shared.size() < 256);
				if (ok) Deliver({Shared, 0, 0, a, c});
				Deliver({Cas, 0, 0, a, ok ? c : old, ok ? 1 : -1}, from);
			} else return false;
		} else if (phase == 3 && p[0] == Loaded && a >= 1 && a <= 9999) {
			if (map && map != a) { error = 8; phase = -1; return false; }
			map = a;
			player.loaded = true;
			if (std::all_of(players.begin(), players.end(), [](auto& s) { return s.loaded; })) {
				phase = 4;
				progress = Clock::now();
				Publish();
			}
		} else if (phase == 4 && p[0] == Input && !player.finished) {
			Deliver({Input, 0, 0, from, a, b});
		} else if (phase == 4 && p[0] == Finish && a >= 0 && a < complete) {
			if (last >= 0 && (a != last || result != b)) { phase = -1; error = 8; return false; }
			player.finished = true;
			last = a;
			result = b;
			if (std::all_of(players.begin(), players.end(), [](auto& s) { return s.finished; })) {
				phase = 5;
				Publish();
			}
		} else return false;
		return phase >= 0;
	}

	void Command(int op, int a = 0, int b = 0, int c = 0, int d = 0) {
		if (phase < 2 || phase == 5) return;
		Packet p{op, generation, match, a, b, c, d};
		if (Host()) {
			if (!Action(1, p)) Close(error ? error : 5);
		} else if (!links.empty()) links.front().Queue(p);
	}

	bool Read(Link& link, Clock::time_point now) {
		if (now - link.seen > 15s || (!link.seat && Host() && now - link.seen > 5s)) return false;
		if (link.connecting && !link.Connected()) return false;
		if (link.connecting) return true;
		if (now - link.ping > 3s && (link.seat || !Host())) {
			link.Queue({Ping});
			link.ping = now;
		}
		char buffer[32768];
		const int size = static_cast<int>(recv(link.socket.fd, buffer, Host() ? 32 * sizeof(Wire) : sizeof(buffer), 0));
		if (size < 0) return Blocked();
		if (!size) return false;
		link.input.append(buffer, size);
		std::size_t i = 0;
		while (i + sizeof(Wire) <= link.input.size()) {
			const auto p = Decode(link.input.data() + i);
			i += sizeof(Wire);
			if (Host() && !link.seat) {
				if (phase != 2 || p[0] != Join || !Compatible(p) || Count() >= capacity ||
						(maximum && Count() >= maximum)) return false;
				link.ordered = p[7] == 1;
				link.seat = Count() + 1;
				Lobby();
				for (const auto& kv : shared) link.Queue({Shared, generation, match, kv.first, kv.second});
			} else if (p[0] != Ping && !(Host() ? Action(link.seat, p) : Apply(p))) return false;
			link.seen = now;
		}
		link.input.erase(0, i);
		return true;
	}

	void Pump() {
		if (phase < 0) { Close(error); return; }
		if (!phase) return;
		const auto now = Clock::now();
		if (udp.fd != invalid) Discover(now);
		if (phase <= 0) return;
		if (Host()) {
			if (ordered && turn[2] && delay && now >= turn_deadline) Verdict(-1, 0);
			if ((phase == 3 || phase == 4) && now - progress > 30s) return Close(9);
			for (int i = 0; i < 8 && links.size() < capacity + 8; ++i) {
				const auto fd = accept(listener.fd, nullptr, nullptr);
				if (fd == invalid) break;
				auto& link = links.emplace_back();
				if (!link.socket.Reset(fd)) { links.pop_back(); break; }
				link.socket.Enable(IPPROTO_TCP, TCP_NODELAY);
			}
		} else if (phase == 1 && now >= deadline) return Close(9);
		// The last report can enqueue the decision for peers already read.
		// Flush every link after processing inbound packets, not in that loop.
		for (auto& link : links) {
			if (!Read(link, now)) link.failed = true;
			if (phase < 0) return Close(error ? error : 9);
		}
		for (auto it = links.begin(); it != links.end();) {
			if (it->Flush()) { ++it; continue; }
			const bool admitted = it->seat != 0;
			// Keep an agreed outcome and its frozen roster after a peer leaves.
			if (phase != 5 && (!Host() || (admitted && (phase == 3 || phase == 4)))) return Close(9);
			it = links.erase(it);
			if (admitted && phase == 2) Lobby();
		}
	}
};

Session local;
}

int NetplayParty::Get(const char* field) {
	const std::string_view key(field);
	if (key == "available") return Available();
	if (key == "phase") { local.Pump(); return local.VisiblePhase(); }
	if (key == "host") return local.Host();
	if (key == "ordered") return local.ordered;
	if (key == "status") return local.phase == 2 ? local.status : -9;
	if (key == "count") return local.Count();
	if (key == "self") return local.self;
	if (key == "error") return local.error;
	if (key == "mode") return local.mode;
	if (key == "seed") return local.seed;
	if (key == "match") return local.match;
	if (key == "map") return local.map;
	if (key == "result") return local.VisiblePhase() == 5 ? local.result : 0;
	if (key == "casStatus") return local.cas_status;
	return 0;
}

void NetplayParty::Hybrid(int) {} // LAN is already direct to the host.

void NetplayParty::Extension(const char* name, const std::array<int, 6>& v, int) {
	const std::string_view op(name);
	local.answer = {};
	const int command = op == "turns" ? Turns : op == "act" ? Act : op == "decide" ? Decide : 0;
	if (local.phase != 2 || !local.ordered || !command) { local.status = -3; return; }
	local.status = 0;
	local.Command(command, v[0], v[1], v[2], v[3]);
}

void NetplayParty::Inspect(const char* name, int, int, std::array<int, 6>& out) {
	const std::string_view op(name);
	if (op == "turn") out = local.turn;
	else if (op == "request") out = local.request;
	else if (op == "answer") out = local.answer;
	else if (op == "event" && !local.events.empty()) {
		out = local.events.front();
		local.events.pop_front();
	}
}

void NetplayParty::Open(int room, int kind, int mode, int minimum, int maximum, int role, int rules) {
	local.Open(room, kind, mode, minimum, maximum, role, rules);
}
void NetplayParty::Close() { local.Close(); }
void NetplayParty::Abort(int error) { local.Close(error); }
void NetplayParty::Ready(int value) { if (local.phase == 2) local.Command(::Ready, value); }
bool NetplayParty::IsReady(int seat) { return local.Seat(seat) && local.players[seat - 1].ready; }
void NetplayParty::Launch() { local.Launch(); }
void NetplayParty::Loaded(int map) { if (local.phase == 3) local.Command(::Loaded, map); }
void NetplayParty::Input(int index, int buttons) { if (local.phase == 4) local.Command(::Input, index, buttons); }
bool NetplayParty::TakeFrame(int maximum, Triple& packet) {
	const auto it = std::find_if(local.frames.begin(), local.frames.end(), [maximum](auto& p) { return p[1] <= maximum; });
	if (it == local.frames.end()) return false;
	packet = *it;
	local.frames.erase(it);
	return true;
}
void NetplayParty::Finish(int index, int value) { if (local.phase == 4) local.Command(::Finish, index, value); }
void NetplayParty::Reset() { if (local.Host() && local.VisiblePhase() == 5) local.Lobby(); }
void NetplayParty::Send(int to, int value) { if (local.phase == 2) local.Command(Message, to, value); }
bool NetplayParty::Receive(std::array<int, 2>& message) {
	if (local.messages.empty()) return false;
	message = local.messages.front();
	local.messages.pop_front();
	return true;
}
void NetplayParty::Zone(int value) { if (local.phase == 2) local.Command(::Zone, value); }
void NetplayParty::Pose(int x, int y, int direction) { if (local.phase == 2) local.Command(::Pose, x, y, direction); }
bool NetplayParty::Position(int seat, Triple& pose) {
	const auto it = local.positions.find(seat);
	if (it == local.positions.end()) return false;
	pose = it->second;
	return true;
}
void NetplayParty::CompareExchange(int key, int expected, int value) {
	if (local.phase != 2) return;
	local.cas_status = 0;
	local.Command(Cas, key, expected, value);
}
int NetplayParty::Shared(int key) { return local.shared.count(key) ? local.shared.at(key) : 0; }

#endif
