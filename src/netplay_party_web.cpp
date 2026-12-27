#ifdef PLAYER_WEB
#include "netplay_party_transport.h"
#include <emscripten.h>

namespace NetplayParty {
namespace V2 {
bool Run(std::string_view name, const Values& inputs, int count, int map, int id, Values& out) {
	// Signature names come from the static catalog, never untrusted script.
	return EM_ASM_INT({
		const start = $1 >>> 2;
		const v = Module.party?.v2;
		const op = UTF8ToString($0);
		const reply = v ? v.run(op, Array.from(HEAP32.subarray(start, start + $2)), $3, $4)
			: (op.startsWith("sys has ") ? [0] : [-3]);
		if (reply == null) return 0;
		if (reply.length <= 6) HEAP32.set(reply, $5 >>> 2);
		return 1;
	}, name.data(), inputs.data(), count, map, id, out.data());
}
bool Poll(int id, Values& out) {
	return EM_ASM_INT({
		const v = Module.party?.v2;
		const reply = v ? v.poll($0) : [-9];
		if (reply == null) return 0;
		if (reply.length <= 6) HEAP32.set(reply, $1 >>> 2);
		return 1;
	}, id, out.data());
}
void Drop(int id) { EM_ASM({ Module.party?.v2?.drop($0); }, id); }
void Reset() { EM_ASM({ Module.party?.v2?.reset(); }); }
void Pump() {}
bool Active() { return EM_ASM_INT({ return Number(!!Module.party?.v2?.active()); }); }
}

int Get(const char* field) {
	return EM_ASM_INT({ return Module.party?.get?.(UTF8ToString($0)) ?? 0; }, field);
}
void Open(int room, int kind, int mode, int minimum, int maximum, int role, int rules) {
	EM_ASM({ Module.party?.open?.($0, $1, $2, $3, $4, $5, $6); }, room, kind, mode, minimum, maximum, role, rules);
}
void Close() { EM_ASM({ Module.party?.close?.(); }); }
void Abort(int error) { EM_ASM({ Module.party?.abort?.($0); }, error); }
void Ready(int value) { EM_ASM({ Module.party?.ready?.($0); }, value); }
bool IsReady(int seat) { return EM_ASM_INT({ return Module.party?.isReady?.($0) ?? 0; }, seat); }
void Launch() { EM_ASM({ Module.party?.launch?.(); }); }
void Loaded(int map) { EM_ASM({ Module.party?.loaded?.($0); }, map); }
void Input(int index, int buttons) { EM_ASM({ Module.party?.input?.($0, $1); }, index, buttons); }
bool TakeFrame(int maximum, std::array<int, 3>& packet) {
	return EM_ASM_INT({
		const packet = Module.party?.takeFrame?.($0);
		if (!packet) return 0;
		HEAP32.set(packet, $1 >>> 2);
		return 1;
	}, maximum, packet.data());
}
void Finish(int index, int value) { EM_ASM({ Module.party?.finish?.($0, $1); }, index, value); }
void Reset() { EM_ASM({ Module.party?.reset?.(); }); }
void Send(int to, int value) { EM_ASM({ Module.party?.send?.($0, $1); }, to, value); }
bool Receive(std::array<int, 2>& message) {
	return EM_ASM_INT({
		const packet = Module.party?.takeMessage?.();
		if (!packet) return 0;
		HEAP32.set(packet, $0 >>> 2);
		return 1;
	}, message.data());
}
void Zone(int value) { EM_ASM({ Module.party?.zone?.($0); }, value); }
void Pose(int x, int y, int direction) { EM_ASM({ Module.party?.pose?.($0, $1, $2); }, x, y, direction); }
bool Position(int seat, std::array<int, 3>& pose) {
	return EM_ASM_INT({
		const packet = Module.party?.getPose?.($0);
		if (!packet) return 0;
		HEAP32.set(packet, $1 >>> 2);
		return 1;
	}, seat, pose.data());
}
void Hybrid(int policy) { EM_ASM({ Module.party?.hybrid?.($0); }, policy); }
void Extension(const char* name, const std::array<int, 6>& values, int count) {
	EM_ASM({
		const start = $1 >>> 2;
		Module.party?.command?.(UTF8ToString($0), Array.from(HEAP32.subarray(start, start + $2)));
	}, name, values.data(), count);
}
void Inspect(const char* name, int id, int field, std::array<int, 6>& out) {
	EM_ASM({
		const values = Module.party?.query?.(UTF8ToString($0), $1, $2);
		if (values && values.length <= 6) HEAP32.set(values, $3 >>> 2);
	}, name, id, field, out.data());
}
void CompareExchange(int key, int expected, int value) { EM_ASM({ Module.party?.cas?.($0, $1, $2); }, key, expected, value); }
int Shared(int key) { return EM_ASM_INT({ return Module.party?.shared?.($0) ?? 0; }, key); }
}
#endif
