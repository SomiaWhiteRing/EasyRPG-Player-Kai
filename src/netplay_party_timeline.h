#ifndef EP_NETPLAY_PARTY_TIMELINE_H
#define EP_NETPLAY_PARTY_TIMELINE_H

#include <algorithm>
#include <chrono>
#include <climits>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace Game_Netplay {

// One frozen, zero-based roster per match. The caller admits the roster against
// its memory budget before constructing this timeline. A viewer (-1) supplies
// every input externally and never predicts. Frame zero is real input too.
template<class World>
class PartyTimeline {
public:
	PartyTimeline(World& world, int local_seat, int count, bool rollback,
			int prediction_window = 60, int queue_depth = 3)
		: world(world), seat(local_seat), players(count), predict(rollback && local_seat >= 0),
		  window(std::clamp(prediction_window, 1, 60)), depth(std::clamp(queue_depth, 1, 9)) {}

	int VisibleFrame() const { return next - 1; }
	int ConfirmedFrame() const { return confirmed - 1; }
	int ReceivedFrame() const { return complete - 1; }
	int ReplayFrame() const { return SimulatedEnd() - 1; }
	bool WaitingForInput() const {
		return !stopped && (predict ? next - confirmed >= window && complete == confirmed : complete <= next);
	}

	// The transport can leave a future batch queued until this window advances.
	// Inputs older than the retained history are harmless stale duplicates.
	bool CanReceive(int index) const {
		return ValidRoster() && index >= 0 && index < INT_MAX &&
			index - confirmed < receive_window;
	}

	bool Receive(int source, int index, int input) {
		if (!CanReceive(index) || source < 0 || source >= players || !IsByte(input)) return false;
		if (index < Oldest()) return true;
		auto& frame = Row(index);
		if (frame.actual[source] >= 0) return frame.actual[source] == input;
		Set(frame, source, input);
		if (index == complete && !frame.missing) AdvanceComplete();
		return true;
	}

	// A peer can suggest a better prediction, never confirm input. Ignore
	// repeated hints and anything already confirmed by the relay.
	// Only the relay can release effects or assert one-shot signals.
	void Hint(int source, int index, int input) {
		if (!predict || stopped || !CanReceive(index) || index < confirmed ||
				source < 0 || source >= players || source == seat || !IsByte(input)) return;
		auto& frame = Row(index);
		if (frame.actual[source] >= 0) return;
		if (frame.hints.empty()) frame.hints.resize(players, -1);
		if (frame.hints[source] >= 0) return;
		const int hint = input & 0x7f;
		frame.hints[source] = hint;
		if (!frame.used.empty() && frame.used[source] != hint) frame.diverged = true;
	}

	// Validate the entire authoritative row before modifying any seat.
	bool ReceiveFrame(int index, const std::vector<int>& inputs) {
		if (!CanReceive(index) || inputs.size() != static_cast<std::size_t>(players) ||
				!std::all_of(inputs.begin(), inputs.end(), IsByte)) return false;
		if (index < Oldest()) return true;
		auto& frame = Row(index);
		for (int i = 0; i < players; ++i)
			if (frame.actual[i] >= 0 && frame.actual[i] != inputs[i]) return false;
		for (int i = 0; i < players; ++i)
			if (frame.actual[i] < 0) Set(frame, i, inputs[i]);
		if (index == complete) AdvanceComplete();
		return true;
	}

	std::optional<int> QueueLocal(int input) {
		if (seat < 0 || stopped || send - next >= (predict ? 1 : depth) ||
				(predict && next - confirmed >= window) || !Receive(seat, send, input)) return {};
		return send++;
	}

	const typename World::Effects* Preview(int offset) const {
		if (replay || stopped || offset < 0 || offset >= next - confirmed) return nullptr;
		for (int i = confirmed; i <= confirmed + offset; ++i) {
			const auto& frame = frames.at(i);
			if (frame.diverged || frame.needs_confirmation) return nullptr;
		}
		return &frames.at(confirmed + offset).effects;
	}

	// The only path that publishes side effects. An in-progress repair may
	// publish its corrected prefix but never the stale tail on the visible branch.
	bool CommitReady() {
		if (stopped) return true;
		const int end = std::min(complete, SimulatedEnd());
		while (confirmed < end) {
			auto& frame = frames.at(confirmed);
			if (frame.diverged || frame.needs_confirmation) break;
			if (world.Publish(confirmed++, std::move(frame.effects))) {
				stopped = true;
				return true;
			}
		}
		frames.erase(frames.begin(), frames.lower_bound(Oldest()));
		return false;
	}

	bool Update(int display_frame) {
		if (!ValidRoster()) return false;
		if (CommitReady()) return true;
		if (predict) {
			if (!Reconcile(display_frame)) return false;
			if (CommitReady() || replay || next - confirmed >= window) return true;
		} else if (next >= complete) {
			return true;
		}
		// Never speculate on the local player's input.
		if (seat >= 0 && Row(next).actual[seat] < 0) return true;
		if (!Step(next)) return false;
		++next;
		CommitReady();
		return true;
	}

private:
	static constexpr int receive_window = 128;
	static constexpr int stride = 4;

	using Snapshot = typename World::Snapshot;
	struct Frame {
		explicit Frame(int count) : actual(count, -1), missing(count) {}
		std::vector<int> actual;
		std::vector<int> hints;
		std::vector<int> used;
		int missing;
		bool diverged = false;
		bool needs_confirmation = false;
		std::unique_ptr<Snapshot> before;
		typename World::Effects effects{};
	};

	struct Replay {
		int cursor;
		std::unique_ptr<Snapshot> state;
	};

	bool ValidRoster() const { return players > 0 && seat >= -1 && seat < players; }
	static bool IsByte(int value) { return value >= 0 && value <= 255; }
	int SimulatedEnd() const { return replay ? replay->cursor : next; }
	int Oldest() const {
		// Retain the input immediately before the earliest reusable snapshot.
		return std::max(0, confirmed - confirmed % stride - 1);
	}
	Frame& Row(int index) { return frames.try_emplace(index, players).first->second; }

	static void Set(Frame& frame, int source, int input) {
		frame.actual[source] = input;
		--frame.missing;
		if (!frame.used.empty() && frame.used[source] != input) frame.diverged = true;
	}

	void AdvanceComplete() {
		for (auto it = frames.find(complete); it != frames.end() && it->first == complete &&
				!it->second.missing; ++it) ++complete;
	}

	bool Step(int index) {
		auto& frame = frames.at(index);
		if (predict && index % stride == 0)
			frame.before = std::make_unique<Snapshot>(world.Capture());
		frame.used = frame.actual;
		if (frame.missing) {
			// Predict from the preceding simulation tick, never from a packet
			// received for a later tick. Bit 7 is a one-shot signal.
			const auto* previous = index ? &frames.at(index - 1).used : nullptr;
			for (int i = 0; i < players; ++i) {
				if (frame.used[i] >= 0) continue;
				if (!frame.hints.empty() && frame.hints[i] >= 0) frame.used[i] = frame.hints[i];
				else frame.used[i] = previous ? ((*previous)[i] & 0x7f) : 0;
			}
		}
		frame.diverged = false;
		frame.needs_confirmation = false;
		frame.effects = {};
		const bool known = index < complete;
		// The world marks needs_confirmation when the game reads speculative
		// availability. Correct guesses must then be simulated again as known.
		return world.Step(index, frame.used, known, frame.effects, frame.needs_confirmation,
			index >= confirmed, frame.actual);
	}

	bool Reconcile(int display_frame) {
		// Collapse corrections from all peers into one rewind. Never inspect
		// unsimulated frames of the new branch as if they had already run.
		for (int i = confirmed; i < SimulatedEnd(); ++i) {
			const auto& frame = frames.at(i);
			if (frame.diverged || (frame.needs_confirmation && i < complete)) {
				const int start = i - i % stride;
				replay.emplace(Replay{start, std::move(frames.at(start).before)});
				break;
			}
		}
		if (!replay || last_repair_display == display_frame) return true;
		last_repair_display = display_frame;
		// Keep the old foreground for a partial repair. One repair budget per
		// display even when several simulation ticks share a draw.
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(5);
		auto visible = world.Capture();
		world.Restore(std::move(*replay->state));
		for (int steps = 0; steps < 8 && replay->cursor < next; ++steps) {
			if (steps && std::chrono::steady_clock::now() >= deadline) break;
			if (!Step(replay->cursor)) {
				world.Restore(std::move(visible));
				return false;
			}
			++replay->cursor;
		}
		if (replay->cursor == next) {
			replay.reset();
		} else {
			replay->state = std::make_unique<Snapshot>(world.Capture());
			world.Restore(std::move(visible));
		}
		return true;
	}

	World& world;
	int seat;
	int players;
	bool predict;
	int window;
	int depth;
	bool stopped = false;
	int next = 0;
	int send = 0;
	int complete = 0;
	int confirmed = 0;
	std::map<int, Frame> frames;
	std::optional<Replay> replay;
	std::optional<int> last_repair_display;
};

}

#endif
