#include "analyzer.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <new>

namespace {

std::atomic<bool> track_allocations{false};
std::atomic<uint64_t> allocation_count{0};
std::atomic<uint64_t> allocation_bytes{0};

void record_allocation(std::size_t size)
{
	if (track_allocations.load(std::memory_order_relaxed)) {
		allocation_count.fetch_add(1, std::memory_order_relaxed);
		allocation_bytes.fetch_add(size, std::memory_order_relaxed);
	}
}

void *allocate(std::size_t size)
{
	if (void *memory = std::malloc(size ? size : 1)) {
		record_allocation(size);
		return memory;
	}
	throw std::bad_alloc();
}

void *allocate_aligned(std::size_t size, std::size_t alignment)
{
	const std::size_t requested = size ? size : 1;
	if (requested > static_cast<std::size_t>(-1) - (alignment - 1))
		throw std::bad_alloc();
	const std::size_t rounded = (requested + alignment - 1) & ~(alignment - 1);
	if (void *memory = std::aligned_alloc(alignment, rounded)) {
		record_allocation(size);
		return memory;
	}
	throw std::bad_alloc();
}

constexpr std::size_t kWindowSamples = 4800;
// The optional path retains three seconds of PCM before steady-state counting.
constexpr std::size_t kWarmupWindows = 70;
constexpr std::size_t kMeasureWindows = 100;

std::array<float, kWindowSamples> make_full_mix()
{
	std::array<float, kWindowSamples> samples = {};
	constexpr double sample_rate = 48000.0;
	constexpr double pi = 3.14159265358979323846;
	constexpr std::array<double, 5> frequencies = {110.0, 164.8138, 220.0, 261.6256, 329.6276};
	for (std::size_t i = 0; i < samples.size(); ++i) {
		for (std::size_t tone = 0; tone < frequencies.size(); ++tone) {
			const double amplitude = tone < 3 ? 0.17 : 0.09;
			samples[i] += static_cast<float>(amplitude * std::sin(2.0 * pi * frequencies[tone] * i / sample_rate));
		}
	}
	return samples;
}

void run_case(const char *name, bool experimental_pcm_tempo, const std::array<float, kWindowSamples> &samples)
{
	mao::AnalysisSettings settings;
	settings.sample_rate = 48000;
	settings.analysis_interval_seconds = 0.05f;
	settings.analysis_window_samples = static_cast<uint32_t>(kWindowSamples);
	settings.enable_vocal_detection = false;
	settings.enable_other_detection = false;
	settings.experimental_pcm_tempo_correction = experimental_pcm_tempo;

	mao::AnalysisEngine engine;
	for (std::size_t i = 0; i < kWarmupWindows; ++i)
		engine.analyze(samples.data(), samples.size(), settings, "OBS full mix", 0);

	allocation_count.store(0, std::memory_order_relaxed);
	allocation_bytes.store(0, std::memory_order_relaxed);
	track_allocations.store(true, std::memory_order_relaxed);
	for (std::size_t i = 0; i < kMeasureWindows; ++i)
		engine.analyze(samples.data(), samples.size(), settings, "OBS full mix", 0);
	track_allocations.store(false, std::memory_order_relaxed);
	const uint64_t measured_allocations = allocation_count.load(std::memory_order_relaxed);
	const uint64_t measured_bytes = allocation_bytes.load(std::memory_order_relaxed);

	std::array<double, kMeasureWindows> milliseconds = {};
	for (std::size_t i = 0; i < kMeasureWindows; ++i) {
		const auto start = std::chrono::steady_clock::now();
		const mao::AnalysisSnapshot snapshot = engine.analyze(samples.data(), samples.size(), settings, "OBS full mix", 0);
		const auto finish = std::chrono::steady_clock::now();
		if (!std::isfinite(snapshot.rms) || !std::isfinite(snapshot.peak)) {
			std::fprintf(stderr, "%s produced a non-finite snapshot\n", name);
			std::exit(1);
		}
		milliseconds[i] = std::chrono::duration<double, std::milli>(finish - start).count();
	}
	std::sort(milliseconds.begin(), milliseconds.end());
	const double p50 = milliseconds[(kMeasureWindows - 1) * 50 / 100];
	const double p95 = milliseconds[(kMeasureWindows - 1) * 95 / 100];
	const double maximum = milliseconds.back();
	std::printf("%s: steady_allocations/window=%.2f steady_bytes/window=%.2f latency_ms_p50=%.3f p95=%.3f max=%.3f windows=%zu\n",
		    name, static_cast<double>(measured_allocations) / kMeasureWindows,
		    static_cast<double>(measured_bytes) / kMeasureWindows, p50, p95, maximum, kMeasureWindows);
}

} // namespace

void *operator new(std::size_t size) { return allocate(size); }
void *operator new[](std::size_t size) { return allocate(size); }
void operator delete(void *memory) noexcept { std::free(memory); }
void operator delete[](void *memory) noexcept { std::free(memory); }
void operator delete(void *memory, std::size_t) noexcept { std::free(memory); }
void operator delete[](void *memory, std::size_t) noexcept { std::free(memory); }
void *operator new(std::size_t size, std::align_val_t alignment) { return allocate_aligned(size, static_cast<std::size_t>(alignment)); }
void *operator new[](std::size_t size, std::align_val_t alignment) { return allocate_aligned(size, static_cast<std::size_t>(alignment)); }
void operator delete(void *memory, std::align_val_t) noexcept { std::free(memory); }
void operator delete[](void *memory, std::align_val_t) noexcept { std::free(memory); }
void operator delete(void *memory, std::size_t, std::align_val_t) noexcept { std::free(memory); }
void operator delete[](void *memory, std::size_t, std::align_val_t) noexcept { std::free(memory); }

int main()
{
	const auto samples = make_full_mix();
	run_case("normal_full_mix", false, samples);
	run_case("experimental_pcm_tempo", true, samples);
	return 0;
}
