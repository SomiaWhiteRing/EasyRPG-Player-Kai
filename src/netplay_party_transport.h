#ifndef EP_NETPLAY_PARTY_TRANSPORT_H
#define EP_NETPLAY_PARTY_TRANSPORT_H

#include <array>

// Local adapter for the party command interpreter. All public seats are
// 1-based, with seat zero reserved for a viewer. Frames start at zero.
namespace NetplayParty {
	int Get(const char* field);
	void Open(int room, int kind, int mode, int minimum, int maximum, int role, int rules);
	void Close();
	void Abort(int error);
	void Ready(int value);
	bool IsReady(int seat);
	void Launch();
	void Loaded(int map);
	void Input(int index, int buttons);
	bool TakeFrame(int maximum, std::array<int, 3>& packet);
	void Finish(int index, int value);
	void Reset();
	void Send(int to, int value);
	bool Receive(std::array<int, 2>& message);
	void Zone(int value);
	void Pose(int x, int y, int direction);
	bool Position(int seat, std::array<int, 3>& pose);
	void CompareExchange(int key, int expected, int value);
	int Shared(int key);
	void Hybrid(int policy);
	void Extension(const char* name, const std::array<int, 6>& values, int count);
	void Inspect(const char* name, int id, int field, std::array<int, 6>& out);
}
#endif
