// Standalone test: c++ -std=c++17 -O2 tools/netplay_party_timeline.cpp -o party-test
#include "../src/netplay_party_timeline.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>

namespace {

#define CHECK(test) do { if (!(test)) { \
	std::cerr << __FILE__ << ':' << __LINE__ << ": " #test "\n"; std::abort(); \
} } while (false)

using Row = std::vector<int>;
using Table = std::vector<Row>;

std::uint32_t Simulate(std::uint32_t state, const Row& inputs) {
	for (int buttons : inputs) state = state * 1664525u + buttons + 1013904223u;
	return state;
}

// Move-only effects and checkpoint like a map with owned resources.
struct World {
	struct Snapshot { std::unique_ptr<std::uint32_t> value; };
	struct Effects {
		std::unique_ptr<std::uint32_t> value;
		Row inputs;
	};

	explicit World(const Table& samples) : reference(samples) {}

	Snapshot Capture() { ++captures; return {std::make_unique<std::uint32_t>(state)}; }
	void Restore(Snapshot snapshot) { ++restores; state = *snapshot.value; }

	bool Step(int index, const Row& inputs, bool known, Effects& effects, bool& confirm,
			bool publishable, const Row& actual) {
		++steps;
		CHECK(inputs.size() == actual.size());
		for (std::size_t i = 0; i < actual.size(); ++i) {
			if (actual[i] == -1) CHECK(!known && (inputs[i] & 128) == 0);
			else CHECK(actual[i] == inputs[i]);
		}
		CHECK(publishable == (index >= published));
		last = inputs;
		state = Simulate(state, inputs);
		if (read_known && !known && index % 3 == 0) {
			confirm = true;
			state ^= 1; // A game branching on @netplay known needs a re-run even on an exact prediction.
		}
		effects = {std::make_unique<std::uint32_t>(state), inputs};
		return true;
	}

	bool Publish(int index, Effects effects) {
		CHECK(index == published && index < static_cast<int>(reference.size()));
		CHECK(effects.inputs == reference[index]);
		truth = Simulate(truth, reference[index]);
		CHECK(*effects.value == truth);
		++published;
		return published == static_cast<int>(reference.size());
	}

	const Table& reference;
	Row last;
	bool read_known = true;
	int captures = 0, restores = 0, published = 0, steps = 0;
	std::uint32_t state = 17, truth = 17;
};

using Timeline = Game_Netplay::PartyTimeline<World>;

void LockstepAndViewer() {
	const Table rows{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}, {10, 11, 12}};
	World player(rows), viewer(rows);
	Timeline game(player, 1, 3, false), replay(viewer, -1, 3, true);
	CHECK(!game.Receive(3, 0, 0) && !game.Receive(-1, 0, 0));
	CHECK(!game.Receive(0, -1, 0) && !game.Receive(0, 128, 0));
	CHECK(!game.Receive(0, 0, 256) && !game.Receive(0, 0, -1));
	CHECK(!replay.QueueLocal(0) && !game.QueueLocal(256));
	for (int i = 0; i < 3; ++i) CHECK(game.QueueLocal(rows[i][1]) == i);
	CHECK(!game.QueueLocal(11));
	CHECK(game.Receive(1, 0, 2) && !game.Receive(1, 0, 5));
	CHECK(!game.ReceiveFrame(0, {9, 9, 3}) && !game.ReceiveFrame(0, {1, 2}));
	CHECK(game.Receive(0, 0, 1)); // no partial writes on conflict
	CHECK(game.ReceiveFrame(2, rows[2]) && game.ReceiveFrame(1, rows[1]));
	CHECK(game.WaitingForInput() && game.Update(0) && game.VisibleFrame() == -1);
	CHECK(game.Receive(2, 0, 3) && game.ReceivedFrame() == 2);
	for (int i = 0; i < 4; ++i) {
		CHECK(game.Update(1 + i) && game.ConfirmedFrame() == i);
		if (!i) CHECK(game.QueueLocal(11) == 3 && game.ReceiveFrame(3, rows[3]));
		CHECK(replay.ReceiveFrame(i, rows[i]) && replay.Update(i));
	}
	CHECK(game.CommitReady() && replay.CommitReady() && game.Update(6));
	CHECK(player.captures == 0 && viewer.captures == 0 && player.published == 4 && viewer.published == 4);
	World invalid(rows);
	Timeline empty(invalid, 0, 0, true), out_of_range(invalid, 9, 3, true);
	CHECK(!empty.Update(1) && !out_of_range.Update(2));
}

void NegotiatedLimits() {
	for (int window = 1; window <= 8; ++window) {
		Table rows(window + 1, Row(2));
		World world(rows);
		Timeline game(world, 0, 2, true, window);
		for (int i = 0; i < window; ++i) {
			CHECK(game.QueueLocal(0) == i);
			CHECK(game.Update(i));
		}
		CHECK(game.VisibleFrame() == window - 1 && game.WaitingForInput());
		CHECK(!game.QueueLocal(0));
		for (int i = 0; i < window; ++i) CHECK(game.Receive(1, i, 0));
		CHECK(game.Update(window));
		CHECK(game.QueueLocal(0) == window);
	}
	for (int delay = 0; delay <= 8; ++delay) {
		Table rows(delay + 2, Row(2));
		rows[delay][0] = 23;
		World world(rows);
		Timeline game(world, 0, 2, false, 1, delay + 1);
		for (int i = 0; i < delay; ++i) CHECK(game.QueueLocal(0) == i);
		CHECK(game.QueueLocal(23) == delay);
		CHECK(!game.QueueLocal(42));
		for (int i = 0; i <= delay; ++i) {
			CHECK(game.Receive(1, i, 0));
			CHECK(game.Update(i));
			CHECK(world.last == rows[i]);
		}
	}
}

void Prediction() {
	const Table rows{{0, 131, 0}, {1, 3, 0}, {2, 4, 8}};
	World world(rows);
	world.read_known = false;
	Timeline game(world, 0, 3, true);
	CHECK(game.Receive(1, 2, 4) && game.Receive(2, 2, 8));
	CHECK(game.Receive(1, 0, 131) && game.QueueLocal(0) == 0 && game.Update(0));
	CHECK(world.last == rows[0] && game.Preview(0));
	CHECK(game.QueueLocal(1) == 1 && game.Update(1));
	CHECK(world.last == rows[1]); // no pulse repetition or future input leakage
	CHECK(game.Receive(2, 0, 0) && game.Receive(1, 1, 3) && game.Receive(2, 1, 0));
	CHECK(game.QueueLocal(2) == 2 && game.Update(2) && world.published == 3);
	CHECK(world.restores == 0);
	World known(rows);
	Timeline checked(known, 0, 3, true);
	CHECK(checked.QueueLocal(0) == 0 && checked.Receive(1, 0, 131) && checked.Update(0));
	CHECK(!checked.Preview(0) && checked.Receive(2, 0, 0) && checked.Update(1));
	CHECK(known.restores == 1 && known.published == 1);
}

void DirectHints() {
	const Table rows{{1, 3, 5}, {2, 4, 6}};
	World world(rows);
	world.read_known = false;
	Timeline game(world, 0, 3, true);
	game.Hint(0, 0, 9); // cannot spoof local input
	game.Hint(1, 0, 131);
	game.Hint(1, 0, 99); // duplicate
	game.Hint(2, 0, 8); // disagreement with the relay
	CHECK(game.QueueLocal(1) == 0 && game.Update(0));
	CHECK(world.last == Row({1, 3, 8}) && game.ReceivedFrame() == -1 && world.published == 0);
	CHECK(game.ReceiveFrame(0, rows[0]) && game.Update(1));
	CHECK(world.restores == 1 && world.published == 1 && world.last == rows[0]);
	CHECK(game.QueueLocal(2) == 1 && game.Update(2));
	game.Hint(1, 1, 4);
	game.Hint(2, 1, 6);
	CHECK(game.Update(3) && world.last == rows[1] && world.published == 1);
	CHECK(game.ReceiveFrame(1, rows[1]) && game.Update(4) && world.published == 2);
	World lockstep(rows);
	Timeline locked(lockstep, 0, 3, false);
	locked.Hint(1, 0, 3);
	locked.Hint(2, 0, 5);
	CHECK(locked.QueueLocal(1) == 0 && locked.Update(0) && lockstep.steps == 0);
}

void MissingAndRecovery() {
	Table rows(60, Row(4));
	rows[0][1] = 129;
	rows[5][2] = 31;
	World world(rows);
	Timeline game(world, 3, 4, true);
	for (int i = 0; i < 60; ++i) {
		for (int p = 0; p < 3; ++p)
			if ((i || p != 1) && (i != 5 || p != 2)) CHECK(game.Receive(p, i, rows[i][p]));
		CHECK(game.QueueLocal(0) == i && game.Update(i));
	}
	CHECK(game.WaitingForInput() && !game.QueueLocal(0) && game.Update(60));
	CHECK(world.published == 0 && game.VisibleFrame() == 59 && game.ConfirmedFrame() == -1);
	CHECK(game.Receive(1, 0, 129) && game.Update(61));
	CHECK(game.ReplayFrame() < 8 && game.ReplayFrame() < game.VisibleFrame());
	const int steps = world.steps;
	CHECK(game.Receive(2, 5, 31) && game.Update(61) && world.steps == steps);
	for (int tick = 62; tick < 150 && world.published < 60; ++tick) {
		const int before = world.steps;
		CHECK(game.Update(tick) && world.steps - before <= 8);
	}
	CHECK(world.published == 60 && world.truth == world.state);
}

// Deliver different per-seat permutations, including duplicate echoes, packets
// held beyond the checkpoint stride, and seats past bit 64.
void Jitter(int n, int seat, bool rollback) {
	constexpr int ticks = 240;
	std::mt19937 random(1701 + n);
	Table rows(ticks, Row(n));
	struct Packet { int source, index, input; };
	std::vector<std::vector<Packet>> due(ticks + 16);
	for (int i = 0; i < ticks; ++i) {
		for (int p = 0; p < n; ++p) {
			rows[i][p] = random() % 256;
			if (p == seat) continue;
			due[i + random() % 13].push_back({p, i, rows[i][p]});
		}
	}
	World world(rows);
	Timeline game(world, seat, n, rollback);
	int sent = 0;
	for (int tick = 0; tick < 3000 && world.published < ticks; ++tick) {
		if (tick < static_cast<int>(due.size())) {
			auto& batch = due[tick];
			std::shuffle(batch.begin(), batch.end(), random);
			for (const auto& packet : batch) {
				CHECK(game.Receive(packet.source, packet.index, packet.input));
				CHECK(game.Receive(packet.source, packet.index, packet.input));
			}
		}
		if (sent < ticks) {
			if (auto index = game.QueueLocal(rows[sent][seat])) {
				CHECK(*index == sent && game.Receive(seat, *index, rows[sent][seat]));
				++sent;
			}
		}
		const int before = world.steps;
		CHECK(game.Update(tick) && world.steps - before <= 9);
		CHECK(game.ConfirmedFrame() <= game.ReceivedFrame());
		CHECK(game.VisibleFrame() - game.ConfirmedFrame() <= 60);
	}
	CHECK(world.published == ticks && sent == ticks && world.truth == world.state);
	CHECK((world.restores > 0) == rollback);
}

} // namespace

int main() {
	LockstepAndViewer();
	NegotiatedLimits();
	Prediction();
	DirectHints();
	MissingAndRecovery();
	for (int n : {2, 3, 4, 7, 17, 65, 257})
		for (int seat : {0, n - 1})
			for (bool rollback : {false, true})
				Jitter(n, seat, rollback);
	std::cout << "PartyTimeline: lockstep, viewer, prediction, recovery and 28 jitter runs passed.\n";
}
