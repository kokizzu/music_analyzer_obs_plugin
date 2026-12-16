#include "../src/plugin.cpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <vector>

namespace {

std::atomic<bool> g_count_allocations{false};
std::atomic<uint64_t> g_allocations{0};

void count_allocation()
{
	if (g_count_allocations.load(std::memory_order_relaxed))
		g_allocations.fetch_add(1, std::memory_order_relaxed);
}

void *allocate_aligned(std::size_t size, std::align_val_t requested_alignment)
{
	const std::size_t alignment = static_cast<std::size_t>(requested_alignment);
	const std::size_t requested_size = size == 0 ? 1 : size;
	if (requested_size > static_cast<std::size_t>(-1) - (alignment - 1))
		throw std::bad_alloc();
	const std::size_t rounded_size = (requested_size + alignment - 1) & ~(alignment - 1);
	if (void *memory = std::aligned_alloc(alignment, rounded_size))
		return memory;
	throw std::bad_alloc();
}

bool check(bool condition, const char *message)
{
	if (!condition)
		std::fprintf(stderr, "FAIL: %s\n", message);
	return condition;
}

void configure(FilterData &filter, uint32_t channels, uint32_t hop_samples = 2400)
{
	filter.parent_name_resolved.store(true, std::memory_order_relaxed);
	filter.sample_rate.store(48000, std::memory_order_relaxed);
	filter.channels.store(channels, std::memory_order_relaxed);
	filter.hop_samples.store(hop_samples, std::memory_order_relaxed);
	filter.window_ms.store(100, std::memory_order_relaxed);
	filter.samples_until_analysis = hop_samples;
}

void consume_pending_window(FilterData &filter)
{
	std::lock_guard<std::mutex> lock(filter.worker_mutex);
	filter.pending = false;
}

obs_audio_data make_obs_audio(std::array<std::array<float, 2048>, MAX_AUDIO_CHANNELS> &samples,
			      uint32_t frames, uint32_t channels)
{
	obs_audio_data audio = {};
	audio.frames = frames;
	for (uint32_t channel = 0; channel < channels; ++channel)
		audio.data[channel] = reinterpret_cast<uint8_t *>(samples[channel].data());
	return audio;
}

void fill_signal(std::array<std::array<float, 2048>, MAX_AUDIO_CHANNELS> &samples, uint32_t frames,
		 uint32_t channels)
{
	for (uint32_t channel = 0; channel < channels; ++channel) {
		for (uint32_t frame = 0; frame < frames; ++frame) {
			const float phase = static_cast<float>((frame * 17 + channel * 31) % 997) * 0.0063f;
			samples[channel][frame] = 0.18f * std::sin(phase) + 0.03f * std::cos(phase * 0.37f);
		}
	}
}

bool test_host_callback_parity()
{
	constexpr uint32_t frames = 480;
	std::array<float, 2048> anti_phase_left = {};
	std::array<float, 2048> anti_phase_right = {};
	for (uint32_t frame = 0; frame < frames; ++frame) {
		anti_phase_left[frame] = (frame % 2 == 0) ? 0.4f : -0.4f;
		anti_phase_right[frame] = -anti_phase_left[frame];
	}

	FilterData filter_path;
	FilterData mixer_path;
	configure(filter_path, 2, frames);
	configure(mixer_path, 2, frames);
	obs_audio_data filter_audio_packet = {};
	filter_audio_packet.frames = frames;
	filter_audio_packet.data[0] = reinterpret_cast<uint8_t *>(anti_phase_left.data());
	filter_audio_packet.data[1] = reinterpret_cast<uint8_t *>(anti_phase_right.data());
	const bool returned_same_packet = filter_audio(&filter_path, &filter_audio_packet) == &filter_audio_packet;

	audio_data mixer_audio_packet = {};
	mixer_audio_packet.frames = frames;
	mixer_audio_packet.data[0] = reinterpret_cast<uint8_t *>(anti_phase_left.data());
	mixer_audio_packet.data[1] = reinterpret_cast<uint8_t *>(anti_phase_right.data());
	master_audio_callback(&mixer_path, 0, &mixer_audio_packet);

	bool ok = true;
	ok &= check(returned_same_packet, "OBS filter callback returns the original audio packet");
	ok &= check(filter_path.audio_frames_seen == frames && mixer_path.audio_frames_seen == frames,
		    "filter and mixer callbacks consume the same frame count");
	ok &= check(filter_path.write_pos == frames && mixer_path.write_pos == frames,
		    "filter and mixer callbacks advance the same ring position");
	for (uint32_t frame = 0; frame < frames; ++frame) {
		ok &= check(std::abs(filter_path.ring[frame] - mixer_path.ring[frame]) < 1.0e-7f,
			    "filter and mixer callback PCM paths remain bit-close");
		ok &= check(std::abs(filter_path.ring[frame] - anti_phase_left[frame]) < 1.0e-6f,
			    "anti-phase stereo keeps the strongest channel signal");
	}
	ok &= check(filter_path.pending && mixer_path.pending,
		    "both callback paths publish a hop-boundary analysis window");
	for (std::size_t i = 0; i < mao::kAnalysisWindow; ++i)
		ok &= check(std::abs(filter_path.pending_window[i] - mixer_path.pending_window[i]) < 1.0e-7f,
			    "filter and mixer callbacks publish identical analysis windows");
	return ok;
}

bool test_null_planes_and_passthrough()
{
	constexpr uint32_t frames = 64;
	std::array<float, 2048> left = {};
	std::array<float, 2048> right = {};
	left.fill(0.2f);
	right.fill(0.4f);
	FilterData filter;
	configure(filter, 3, 1000);
	obs_audio_data audio = {};
	audio.frames = frames;
	audio.data[0] = reinterpret_cast<uint8_t *>(left.data());
	audio.data[1] = reinterpret_cast<uint8_t *>(right.data());
	// The configured third plane is null and must not dilute the two valid ones.
	const bool returned_same_packet = filter_audio(&filter, &audio) == &audio;
	bool ok = check(returned_same_packet, "OBS filter callback preserves packet identity");
	ok &= check(filter.audio_frames_seen == frames, "null planes are ignored without losing valid frames");
	for (uint32_t frame = 0; frame < frames; ++frame)
		ok &= check(std::abs(filter.ring[frame] - 0.3f) < 1.0e-6f,
			    "valid planes are averaged without null-plane dilution");

	const uint64_t frames_before = filter.audio_frames_seen;
	obs_audio_data empty = {};
	empty.frames = 0;
	ok &= check(filter_audio(&filter, &empty) == &empty && filter.audio_frames_seen == frames_before,
		    "zero-frame OBS callbacks pass through untouched");
	ok &= check(filter_audio(nullptr, &audio) == &audio, "null filter state leaves audio untouched");
	ok &= check(filter_audio(&filter, nullptr) == nullptr, "null audio packet stays null");
	return ok;
}

struct TimingResult {
	uint32_t channels = 0;
	uint32_t frames = 0;
	double p50_us = 0.0;
	double p95_us = 0.0;
	double p99_us = 0.0;
	double max_us = 0.0;
	uint64_t allocations = 0;
	std::size_t samples = 0;
};

TimingResult measure_callback(uint32_t channels, uint32_t frames)
{
	constexpr uint32_t kWarmupCallbacks = 256;
	const std::size_t measured_callbacks = std::max<std::size_t>(2048, 1000000 / frames);
	std::array<std::array<float, 2048>, MAX_AUDIO_CHANNELS> samples = {};
	fill_signal(samples, frames, channels);
	obs_audio_data audio = make_obs_audio(samples, frames, channels);
	FilterData filter;
	configure(filter, channels, 2400);
	std::vector<double> elapsed_us;
	elapsed_us.reserve(measured_callbacks);
	auto invoke = [&]() {
		filter_audio(&filter, &audio);
		consume_pending_window(filter);
	};
	for (uint32_t i = 0; i < kWarmupCallbacks; ++i)
		invoke();

	g_allocations.store(0, std::memory_order_relaxed);
	g_count_allocations.store(true, std::memory_order_relaxed);
	for (std::size_t i = 0; i < measured_callbacks; ++i) {
		const auto begin = std::chrono::steady_clock::now();
		filter_audio(&filter, &audio);
		const auto end = std::chrono::steady_clock::now();
		elapsed_us.push_back(std::chrono::duration<double, std::micro>(end - begin).count());
		consume_pending_window(filter);
	}
	g_count_allocations.store(false, std::memory_order_relaxed);

	std::sort(elapsed_us.begin(), elapsed_us.end());
	const auto percentile = [&](double p) {
		const std::size_t index = static_cast<std::size_t>(p * static_cast<double>(elapsed_us.size() - 1));
		return elapsed_us[index];
	};
	return {channels,
		frames,
		percentile(0.50),
		percentile(0.95),
		percentile(0.99),
		elapsed_us.back(),
		g_allocations.load(std::memory_order_relaxed),
		measured_callbacks};
}

bool test_callback_budgets()
{
	bool ok = true;
	for (const uint32_t channels : {1U, 2U, 6U}) {
		for (const uint32_t frames : {128U, 480U, 1024U, 2048U}) {
			const TimingResult result = measure_callback(channels, frames);
			const double packet_us = 1000000.0 * static_cast<double>(frames) / 48000.0;
			const double callback_budget_us = packet_us * 0.10;
			std::printf("obs_callback channels=%u frames=%u callbacks=%zu allocations=%llu "
				    "p50_us=%.3f p95_us=%.3f p99_us=%.3f max_us=%.3f budget_us=%.3f\n",
				    result.channels, result.frames, result.samples,
				    static_cast<unsigned long long>(result.allocations), result.p50_us, result.p95_us,
				    result.p99_us, result.max_us, callback_budget_us);
			ok &= check(result.allocations == 0, "OBS audio callback makes no C++ heap allocations");
			ok &= check(result.p95_us <= callback_budget_us,
				    "OBS audio callback p95 stays below 10% of packet duration");
			ok &= check(result.p99_us <= callback_budget_us,
				    "OBS audio callback p99 stays below 10% of packet duration");
		}
	}
	return ok;
}

} // namespace

void *operator new(std::size_t size)
{
	count_allocation();
	if (void *memory = std::malloc(size == 0 ? 1 : size))
		return memory;
	throw std::bad_alloc();
}

void *operator new[](std::size_t size)
{
	count_allocation();
	if (void *memory = std::malloc(size == 0 ? 1 : size))
		return memory;
	throw std::bad_alloc();
}

void *operator new(std::size_t size, std::align_val_t alignment)
{
	count_allocation();
	return allocate_aligned(size, alignment);
}

void *operator new[](std::size_t size, std::align_val_t alignment)
{
	count_allocation();
	return allocate_aligned(size, alignment);
}

void operator delete(void *memory) noexcept { std::free(memory); }
void operator delete[](void *memory) noexcept { std::free(memory); }
void operator delete(void *memory, std::size_t) noexcept { std::free(memory); }
void operator delete[](void *memory, std::size_t) noexcept { std::free(memory); }
void operator delete(void *memory, std::align_val_t) noexcept { std::free(memory); }
void operator delete[](void *memory, std::align_val_t) noexcept { std::free(memory); }
void operator delete(void *memory, std::size_t, std::align_val_t) noexcept { std::free(memory); }
void operator delete[](void *memory, std::size_t, std::align_val_t) noexcept { std::free(memory); }

int main()
{
	bool ok = true;
	ok &= test_host_callback_parity();
	ok &= test_null_planes_and_passthrough();
	ok &= test_callback_budgets();
	std::puts(ok ? "OBS audio callback host shim: PASS" : "OBS audio callback host shim: FAIL");
	return ok ? 0 : 1;
}
