#include "system.h"
#include "doctest.h"

#if defined(WANT_DRWAV) || defined(HAVE_LIBSNDFILE)

#include "audio_generic.h"
#include "audio_secache.h"
#include "filesystem_stream.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#if (defined(EP_TEST_THREADS) || defined(HAVE_PTHREAD)) && (!defined(EMSCRIPTEN) || defined(__EMSCRIPTEN_PTHREADS__))
#define EP_AUDIO_TEST_THREADS 1
#include <atomic>
#include <mutex>
#include <thread>
#endif

namespace {

constexpr int sample_rate = 22050;
constexpr int block_frames = 64;
using PcmBlock = std::array<int16_t, block_frames * 2>;

// Exercise the real mixer and decoder. This mutex has the same contract as
// GenericAudio's platform backends: the callback holds it throughout Decode.
class TestAudio final : public GenericAudio {
public:
	explicit TestAudio(const Game_ConfigAudio& cfg) : GenericAudio(cfg) {
		SetFormat(sample_rate, AudioDecoder::Format::S16, 2);
	}

#ifdef EP_AUDIO_TEST_THREADS
	void LockMutex() const override { mutex.lock(); }
	void UnlockMutex() const override { mutex.unlock(); }
#else
	void LockMutex() const override {}
	void UnlockMutex() const override {}
#endif

	PcmBlock Callback() {
		PcmBlock pcm{};
#ifdef EP_AUDIO_TEST_THREADS
		std::lock_guard<std::mutex> guard(mutex);
#endif
		Decode(reinterpret_cast<uint8_t*>(pcm.data()), sizeof(pcm));
		return pcm;
	}

private:
#ifdef EP_AUDIO_TEST_THREADS
	mutable std::mutex mutex;
#endif
};

struct ClearSeCache {
	ClearSeCache() { AudioSeCache::Clear(); }
	~ClearSeCache() { AudioSeCache::Clear(); }
};

struct AudioFixture {
	// Destruction clears the cache only after the mixer and its decoders die.
	ClearSeCache clear_cache;
	Game_ConfigAudio cfg;
	TestAudio audio{cfg};
};

std::unique_ptr<AudioSeCache> MakeSe(const std::string& name, int channels,
	int16_t left, int16_t right, int frames = block_frames * 4) {
	std::vector<uint8_t> wav;
	const auto u16 = [&](uint16_t value) {
		wav.push_back(value & 0xff);
		wav.push_back(value >> 8);
	};
	const auto u32 = [&](uint32_t value) {
		for (int shift = 0; shift != 32; shift += 8) {
			wav.push_back((value >> shift) & 0xff);
		}
	};
	const auto tag = [&](const char* value) {
		wav.insert(wav.end(), value, value + 4);
	};
	const auto data_size = static_cast<uint32_t>(frames * channels * 2);
	tag("RIFF"); u32(36 + data_size); tag("WAVE");
	tag("fmt "); u32(16); u16(1); u16(channels);
	u32(sample_rate); u32(sample_rate * channels * 2);
	u16(channels * 2); u16(16);
	tag("data"); u32(data_size);
	for (int i = 0; i < frames; ++i) {
		u16(static_cast<uint16_t>(left));
		if (channels == 2) u16(static_cast<uint16_t>(right));
	}
	Filesystem_Stream::InputStream stream(
		new Filesystem_Stream::InputMemoryStreamBuf(std::move(wav)), name);
	return AudioSeCache::Create(std::move(stream), name);
}

void CheckPcm(const PcmBlock& pcm, double left, double right) {
	// Check every frame, including the end of the callback containing EOF.
	bool matches = true;
	for (int i = 0; i < block_frames; ++i) {
		matches &= std::abs(pcm[i * 2] - left) <= 1.1;
		matches &= std::abs(pcm[i * 2 + 1] - right) <= 1.1;
	}
	INFO("expected L/R: ", left, "/", right,
		"; first L/R: ", pcm[0], "/", pcm[1]);
	CHECK(matches);
}

bool Silent(const PcmBlock& pcm) {
	return std::all_of(pcm.begin(), pcm.end(), [](int16_t sample) { return sample == 0; });
}

#ifdef EP_AUDIO_TEST_THREADS
int StressIterations() {
	const char* text = std::getenv("EASYRPG_AUDIO_STRESS_ITERATIONS");
	if (!text) return 10000;
	char* end = nullptr;
	const auto value = std::strtol(text, &end, 10);
	return end != text && *end == '\0' && value >= 100 && value <= 10000000
		? static_cast<int>(value) : 10000;
}

// Join even when a test assertion or allocation on the producer throws.
// Only the callback owns these counters; the test reads them after joining.
class CallbackThread {
public:
	explicit CallbackThread(TestAudio& audio) : worker([this, &audio]() {
		while (!stop.load(std::memory_order_relaxed)) {
			const auto pcm = audio.Callback();
			++callbacks;
			if (!Silent(pcm)) ++audible_callbacks;
			if (std::any_of(pcm.begin(), pcm.end(), [](int16_t sample) { return sample < 0; })) {
				invalid_pcm = true;
			}
			if (callbacks == 1) started.store(true, std::memory_order_release);
			std::this_thread::yield();
		}
	}) {}

	~CallbackThread() { Join(); }
	void Join() {
		stop.store(true, std::memory_order_relaxed);
		if (worker.joinable()) worker.join();
	}
	void WaitForStart() const {
		while (!started.load(std::memory_order_acquire)) std::this_thread::yield();
	}

	unsigned callbacks = 0;
	unsigned audible_callbacks = 0;
	bool invalid_pcm = false;

private:
	std::atomic<bool> stop{false};
	std::atomic<bool> started{false};
	std::thread worker;
};
#endif

} // namespace

TEST_SUITE_BEGIN("GenericAudio");

TEST_CASE_FIXTURE(AudioFixture, "Mono and stereo SE retain their per-playback balance") {
	// Independent expected amplitude: the endpoint is 30 dB attenuation.
	const double quiet = std::pow(10.0, -30.0 / 20.0);
	for (int channels : {1, 2}) {
		const std::string name = "audio-test-balance-" + std::to_string(channels) + ".wav";
		const double source_right = channels == 1 ? 1000 : -2000;
		for (int balance : {0, 50, 100}) {
			INFO("channels: ", channels, "; balance: ", balance);
			auto se = MakeSe(name, channels, 1000, -2000);
			REQUIRE(se);
			audio.SE_Play(std::move(se), 100, 100, balance);
			CheckPcm(audio.Callback(), 1000 * (balance == 100 ? quiet : 1),
				source_right * (balance == 0 ? quiet : 1));
			audio.SE_Stop();
			CHECK(Silent(audio.Callback()));
		}
	}
}

TEST_CASE_FIXTURE(AudioFixture, "Two plays of one cached SE keep independent gains and immutable PCM") {
	const std::string name = "audio-test-overlap.wav";
	auto se = MakeSe(name, 2, 1000, 2000);
	REQUIRE(se);
	audio.SE_Play(std::move(se), 100, 100, 0);
	auto cached = AudioSeCache::GetCachedSe(name);
	REQUIRE(cached);
	const auto data = cached->GetSeData();
	const auto original = data->buffer;
	audio.SE_Play(std::move(cached), 100, 100, 100);
	const double gain = 1 + std::pow(10.0, -30.0 / 20.0);
	CheckPcm(audio.Callback(), 1000 * gain, 2000 * gain);
	CHECK(data->buffer == original);
	audio.SE_Stop();
	CHECK(Silent(audio.Callback()));
	// Reusing the now empty channel must replace its previous balance.
	cached = AudioSeCache::GetCachedSe(name);
	REQUIRE(cached);
	audio.SE_Play(std::move(cached), 100, 100, 50);
	CheckPcm(audio.Callback(), 1000, 2000);
}

TEST_CASE_FIXTURE(AudioFixture, "Natural EOF releases the decoder and the channel can be reused") {
	const std::string name = "audio-test-eof.wav";
	auto se = MakeSe(name, 2, 700, 1400, block_frames);
	REQUIRE(se);
	audio.SE_Play(std::move(se), 100, 100, 0);
	auto cached = AudioSeCache::GetCachedSe(name);
	REQUIRE(cached);
	std::weak_ptr<AudioSeData> lifetime = cached->GetSeData();
	AudioSeCache::Clear();
	CHECK_FALSE(lifetime.expired());
	CheckPcm(audio.Callback(), 700, 1400 * std::pow(10.0, -30.0 / 20.0));
	CHECK(lifetime.expired());
	CHECK(Silent(audio.Callback()));
	se = MakeSe(name, 2, 700, 1400, block_frames);
	REQUIRE(se);
	audio.SE_Play(std::move(se), 100, 100, 100);
	CheckPcm(audio.Callback(), 700 * std::pow(10.0, -30.0 / 20.0), 1400);
}

TEST_CASE_FIXTURE(AudioFixture, "Stopping a cache-evicted sound releases PCM on the audio callback") {
	const std::string name = "audio-test-stop.wav";
	auto se = MakeSe(name, 2, 600, 1200);
	REQUIRE(se);
	audio.SE_Play(std::move(se), 100, 100, 50);
	auto cached = AudioSeCache::GetCachedSe(name);
	REQUIRE(cached);
	std::weak_ptr<AudioSeData> lifetime = cached->GetSeData();
	AudioSeCache::Clear();
	CHECK_FALSE(lifetime.expired());
	CheckPcm(audio.Callback(), 600, 1200);
	audio.SE_Stop();
	CHECK_FALSE(lifetime.expired());
	CHECK(Silent(audio.Callback()));
	CHECK(lifetime.expired());
	audio.SE_Stop();
	CHECK(Silent(audio.Callback()));
}

TEST_CASE_FIXTURE(AudioFixture, "Full SE channels drop a cold sound without decoding then allow reuse") {
	const std::string name = "audio-test-full.wav";
	const std::string dropped_name = "audio-test-dropped.wav";
	auto se = MakeSe(name, 2, 256, 512);
	REQUIRE(se);
	audio.SE_Play(std::move(se), 100, 100, 50);
	for (int i = 1; i < 31; ++i) {
		auto cached = AudioSeCache::GetCachedSe(name);
		REQUIRE(cached);
		audio.SE_Play(std::move(cached), 100, 100, 50);
	}
	auto dropped = MakeSe(dropped_name, 2, 3000, 6000);
	REQUIRE(dropped);
	CHECK_FALSE(AudioSeCache::GetCachedSe(dropped_name));
	audio.SE_Play(std::move(dropped), 100, 100, 50);
	CHECK_FALSE(AudioSeCache::GetCachedSe(dropped_name));
	CheckPcm(audio.Callback(), 31 * 256, 31 * 512);
	audio.SE_Stop();
	CHECK(Silent(audio.Callback()));
	dropped = MakeSe(dropped_name, 2, 3000, 6000);
	REQUIRE(dropped);
	audio.SE_Play(std::move(dropped), 100, 100, 50);
	CHECK(AudioSeCache::GetCachedSe(dropped_name));
	CheckPcm(audio.Callback(), 3000, 6000);
}

#ifdef EP_AUDIO_TEST_THREADS
TEST_CASE_FIXTURE(AudioFixture, "SE publication stop and EOF race against Decode") {
	const std::string name = "audio-test-stress.wav";
	auto se = MakeSe(name, 2, 256, 512, block_frames * 2);
	REQUIRE(se);
	audio.SE_Play(std::move(se), 100, 100, 50);
	// Allocate mix buffers before launching the callback, and require real PCM.
	CheckPcm(audio.Callback(), 256, 512);
	const int iterations = StressIterations();
	INFO("EASYRPG_AUDIO_STRESS_ITERATIONS=", iterations);
	CallbackThread callback(audio);
	callback.WaitForStart();
	bool cache_missing = false;
	// One producer, just like the game thread. The callback never accesses the
	// cache map, and no test-side lock/barrier orders individual publications.
	for (int i = 0; i < iterations; ++i) {
		auto cached = AudioSeCache::GetCachedSe(name);
		if (!cached) {
			cache_missing = true;
			break;
		}
		audio.SE_Play(std::move(cached), 100, 100, (i & 1) ? 100 : 0);
		if (i % 7 == 0) audio.SE_Stop();
		if (i % 8 == 0) std::this_thread::yield();
	}
	callback.Join();
	std::printf("Audio stress: iterations=%d callbacks=%u audible_callbacks=%u\n",
		iterations, callback.callbacks, callback.audible_callbacks);
	CHECK_FALSE(cache_missing);
	CHECK(callback.callbacks > 1);
	CHECK(callback.audible_callbacks > 1);
	CHECK_FALSE(callback.invalid_pcm);
	audio.SE_Stop();
	CHECK(Silent(audio.Callback()));
	auto cached = AudioSeCache::GetCachedSe(name);
	REQUIRE(cached);
	audio.SE_Play(std::move(cached), 100, 100, 50);
	CheckPcm(audio.Callback(), 256, 512);
}
#endif

TEST_SUITE_END();

#endif
