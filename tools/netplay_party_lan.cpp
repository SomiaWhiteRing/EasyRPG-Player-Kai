// Standalone test with real datagrams and TCP. The adapter is included here to
// run several independent process-local sessions without a game installation.
// c++ -std=c++17 -O2 tools/netplay_party_lan.cpp -o party-lan-test
// MinGW also needs -lws2_32.
#define KAI_PARTY_LAN_TEST
#ifndef HAVE_NLOHMANN_JSON
#define HAVE_NLOHMANN_JSON
#endif
#include "../src/netplay_party_lan.cpp"
#include <iostream>
#include <thread>

namespace {
#define CHECK(test) do { if (!(test)) { \
	std::cerr << __FILE__ << ':' << __LINE__ << ": " #test "\n"; std::abort(); \
} } while (false)

void Run(int mode, bool close_on_result = false) {
	Session second, third, fourth;
	std::array<Session*, 4> all{&local, &second, &third, &fourth};
	auto wait = [&](auto predicate) {
		auto until = Clock::now() + 5s;
		while (!predicate()) {
			CHECK(Clock::now() < until);
			NetplayParty::Get("phase");
			for (auto client : {&second, &third, &fourth}) client->Pump();
			std::this_thread::sleep_for(1ms);
		}
	};
	auto every = [&](auto predicate) { return std::all_of(all.begin(), all.end(), predicate); };
	const int room = 32000 + mode;
	NetplayParty::Open(room, 1, mode, 3, 0, 0, 251);
	wait([&]{ return local.phase == 2; });
	CHECK(NetplayParty::Get("host") == 1 && NetplayParty::Get("self") == 1);
	for (int i = 1; i < 4; ++i) {
		all[i]->Open(room, 2, mode, 3, 0, 0, 251);
		wait([&]{ return all[i]->phase == 2 && all[i]->self == i + 1; });
	}
	wait([&]{ return every([](Session* s) { return s->Count() == 4; }); });
	second.Command(Message, 1, INT_MIN);
	wait([&]{ return !local.messages.empty(); });
	std::array<int, 2> message;
	CHECK(NetplayParty::Receive(message) && message[0] == 2 && message[1] == INT_MIN);
	NetplayParty::Send(0, -100);
	wait([&]{ return every([](Session* s) { return s->messages.size() == 1 && s->messages.front()[1] == -100; }); });
	NetplayParty::Zone(77);
	second.Command(Zone, 77);
	second.Command(Pose, 7, -8, 3);
	wait([&]{ return local.positions.count(2); });
	Triple pose;
	CHECK(NetplayParty::Position(2, pose) && pose == (Triple{7, -8, 3}));
	CHECK(!third.positions.count(2));
	second.Command(Zone, 42);
	wait([&]{ return !local.positions.count(2); });
	second.Command(Cas, 25, 0, -1234);
	third.Command(Cas, 25, 0, 3);
	wait([&]{ return second.cas_status && third.cas_status; });
	CHECK(second.cas_status == -third.cas_status && NetplayParty::Shared(25) == third.shared[25]);
	NetplayParty::Launch();
	CHECK(local.phase == 2 && local.error == 6);
	for (auto s : all) s->Command(Ready, 1);
	wait([&]{ return std::all_of(local.players.begin(), local.players.end(), [](auto& s){return s.ready;}); });
	NetplayParty::Launch();
	if (mode == 2) {
		CHECK(local.phase == 2 && local.error == 6);
		CHECK(NetplayParty::Get("ordered") == 1);
		NetplayParty::Extension("turns", {1, 20, 2, 8}, 4);
		wait([&]{ return every([](Session* s){return s->turn[0] == 1;}); });
		NetplayParty::Extension("act", {1, 2, 37}, 3);
		CHECK(local.request[3] == 37);
		NetplayParty::Extension("decide", {1, 1, 73}, 3);
		wait([&]{return every([](Session* s){return s->turn[1] == 2 && s->events.front()[4] == 73;});});
		second.Command(Act, 2, 3, 9);
		wait([&]{return local.request[0] == 2;});
		second.Command(Decide, 2, 1, 77);
		wait([&]{return second.status == -4;});
		NetplayParty::Extension("decide", {2, 0, 0}, 3);
		wait([&]{return every([](Session* s){return s->events.size() == 2 && !s->events.back()[5];});});
		NetplayParty::Extension("turns", {}, 4);
		NetplayParty::Extension("turns", {2, 0, 3, 9}, 4);
		NetplayParty::Extension("act", {4, 3, 6}, 3);
		wait([&]{return every([](Session* s){return s->events.size() == 4 && s->events.back()[4] == 6;});});
		NetplayParty::Extension("turns", {}, 4);
		NetplayParty::Extension("turns", {1, 0, 3, 9}, 4);
		NetplayParty::Extension("act", {6, 5, 42}, 3);
		CHECK(local.request[3] == 42);
		wait([&]{return every([](Session* s){return s->turn[0] == 6 && s->turn[2] == 1;});});
		for (auto s : all) s->events.resize(256);
		// Map subscriptions belong to connections, not transient seat numbers.
		third.Command(Zone, 77);
		fourth.Command(Zone, 42);
		wait([&]{ return local.players[2].zone == 77 && local.players[3].zone == 42; });
		NetplayParty::CompareExchange(32, 0, 7);
		second.Close();
		wait([&]{ return fourth.self == 3 && third.self == 2 && local.Count() == 3; });
		for (auto s : {&local, &third, &fourth}) {
			CHECK(s->events.size() == 257 && s->events.back() == (Session::Fields{6, 1, 0, 0, 0, -2}));
			CHECK(!s->turn[2] && !s->request[0]);
			s->events.clear();
		}
		CHECK(!NetplayParty::IsReady(1) && !NetplayParty::IsReady(2));
		third.Command(Pose, 14, 29, 6);
		wait([&]{ return local.positions.count(2); });
		wait([&]{ return fourth.shared.count(32); });
		third.Command(Message, 3, 42);
		wait([&]{ return !fourth.messages.empty(); });
		CHECK(!fourth.positions.count(2));
		CHECK(NetplayParty::Get("casStatus") == 1);
		const int old = third.generation;
		second.Open(room, 2, mode, 3, 0, 0, 251);
		wait([&]{ return every([](Session* s){return s->Count() == 4;}); });
		third.Command(Pose, 9, 7, 4);
		third.Command(Message, 4, 42);
		wait([&]{ return local.positions.count(2) && !second.messages.empty(); });
		CHECK(!second.positions.count(2) && !fourth.positions.count(2));
		// A queued write with an expired roster must be refused explicitly.
		third.cas_status = 0;
		third.links.front().Queue({Cas, old, 0, 32, 7, 8});
		wait([&]{ return third.cas_status; });
		CHECK(third.cas_status == -1 && NetplayParty::Shared(32) == 7);
		NetplayParty::Close();
		return;
	}
	wait([&]{ return every([](Session* s){return s->phase == 3 && s->seed == local.seed && s->match == local.match;}); });
	for (auto s : all) s->Command(Loaded, 3);
	wait([&]{ return every([](Session* s){return s->phase == 4 && s->map == 3;}); });
	for (int f = 0; f < 120; ++f) {
		for (auto s : all) s->Command(Input, f, (f + s->self) & 255);
		wait([&]{ return every([&](Session* s){return s->complete == f + 1;}); });
		Triple packet;
		CHECK(!NetplayParty::TakeFrame(f - 1, packet));
		for (int i = 0; i < 4; ++i) {
			CHECK(NetplayParty::TakeFrame(f, packet));
			CHECK(packet[1] == f && packet[2] == ((f + packet[0]) & 255));
			for (auto s : {&second, &third, &fourth}) {
				CHECK(!s->frames.empty() && s->frames.front() == packet);
				s->frames.pop_front();
			}
		}
	}
	if (close_on_result) {
		// The last connection reports after the first two have already been
		// visited by the host. No extra host poll is allowed after phase 5.
		for (auto s : {&local, &second, &third}) s->Command(Finish, 119, -55);
		wait([&]{return local.players[1].finished && local.players[2].finished;});
		fourth.Command(Finish, 119, -55);
		fourth.Pump();
		const auto end = Clock::now() + 5s;
		while (NetplayParty::Get("phase") != 5) {
			CHECK(Clock::now() < end);
			std::this_thread::sleep_for(1ms);
		}
		CHECK(NetplayParty::Get("result") == -55);
		NetplayParty::Close();
		wait([&]{return second.phase == 5 && third.phase == 5 && fourth.phase == 5;});
		for (auto s : {&second, &third, &fourth}) {
			s->Pump();
			CHECK(s->phase == 5 && s->result == -55);
		}
		return;
	}
	for (auto s : all) s->Command(Finish, 119, -55);
	wait([&]{ return every([](Session* s){return s->phase == 5 && s->result == -55;}); });
	NetplayParty::Reset();
	wait([&]{ return every([](Session* s){return s->phase == 2 && !s->players.front().ready;}); });
	for (auto s : all) s->Command(Ready, 1);
	wait([&]{ return std::all_of(local.players.begin(), local.players.end(), [](auto& s){return s.ready;}); });
	NetplayParty::Launch();
	wait([&]{ return every([](Session* s){return s->phase == 3;}); });
	for (auto s : all) s->Command(Loaded, (mode == 1 && s == &third) ? 11 : 3);
	if (!mode) {
		wait([&]{ return every([](Session* s){return s->phase == 4;}); });
		fourth.Close();
	}
	wait([&]{ return local.phase == -1 && second.phase == -1; });
	CHECK(local.error == (mode ? 8 : 9));
	NetplayParty::Close();
}
}

int main() {
	for (int mode : {0, 1, 2}) Run(mode);
	Run(1, true);
	NetplayParty::Abort(8);
	CHECK(NetplayParty::Get("phase") == -1 && NetplayParty::Get("error") == 8);
	NetplayParty::Close();
	CHECK(NetplayParty::Get("phase") == 0);
	std::cout << "Native party LAN: four peers, three modes, messages, zones, CAS, start, input, finish, immediate host close, reset and abort passed.\n";
}
