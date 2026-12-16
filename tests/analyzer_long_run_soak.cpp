#include "analyzer_test_utils.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

uint64_t process_peak_rss_kib()
{
#if defined(__linux__)
	std::ifstream status("/proc/self/status");
	for (std::string line; std::getline(status, line);) {
		if (line.compare(0, 6, "VmHWM:") != 0)
			continue;
		std::istringstream fields(line.substr(6));
		uint64_t value = 0;
		fields >> value;
		return value;
	}
#endif
	return 0;
}

bool expect(bool condition, const std::string &message)
{
	if (condition)
		return true;
	std::cerr << "analyzer_long_run_soak: " << message << '\n';
	return false;
}

double percentile_ms(const std::vector<double> &sorted, double fraction)
{
	if (sorted.empty())
		return 0.0;
	const auto index = static_cast<std::size_t>(std::ceil(sorted.size() * fraction)) - 1;
	return sorted[std::min(index, sorted.size() - 1)];
}

bool run_context_cycle(mao::AnalysisEngine &engine, mao::AnalysisSettings &settings, int cycle,
		       const std::array<mao_test::Buffer, 2> &chords, const mao_test::Buffer &silence,
		       std::vector<double> &latencies, uint64_t &calls)
{
	using Clock = std::chrono::steady_clock;
	const int rate_index = cycle % 2;
	settings.sample_rate = rate_index == 0 ? 48000u : 44100u;
	settings.input_mode = mao::AnalysisInputMode::FullMix;
	const char *source = cycle % 2 == 0 ? "long-soak bus A" : "long-soak bus B";
	const char *changed_source = cycle % 2 == 0 ? "long-soak bus B" : "long-soak bus A";
	const mao_test::Buffer &chord = chords[rate_index];
	bool invalid_snapshot = false;

	auto analyze = [&](const mao_test::Buffer &buffer, const char *input) {
		const auto begin = Clock::now();
		mao::AnalysisSnapshot snapshot = engine.analyze(buffer.data(), buffer.size(), settings, input, 0);
		const auto end = Clock::now();
		latencies.push_back(std::chrono::duration<double, std::milli>(end - begin).count());
		++calls;
		invalid_snapshot = invalid_snapshot || !std::isfinite(snapshot.rms) || !std::isfinite(snapshot.peak) ||
				   !std::isfinite(snapshot.estimated_bpm) || !std::isfinite(snapshot.bpm_confidence);
		return snapshot;
	};

	mao::AnalysisSnapshot snapshot = {};
	for (int repeat = 0; repeat < 8; ++repeat)
		snapshot = analyze(chord, source);
	if (!expect(std::strcmp(snapshot.root.label, "C") == 0,
		    "full-mix chord did not seed root C in cycle " + std::to_string(cycle)))
		return false;

	settings.input_mode = mao::AnalysisInputMode::IsolatedKeyboard;
	snapshot = analyze(silence, source);
	if (!expect(std::strcmp(snapshot.global_chord.label, "--") == 0 &&
		    std::strcmp(snapshot.keyboard_chord.label, "--") == 0,
		    "silence/mode switch retained a chord in cycle " + std::to_string(cycle)))
		return false;
	for (int repeat = 0; repeat < 4; ++repeat)
		snapshot = analyze(chord, source);
	if (!expect(std::strcmp(snapshot.keyboard_chord.label, "C") == 0,
		    "isolated keyboard failed to recover after mode switch in cycle " + std::to_string(cycle)))
		return false;

	engine.invalidate_audio_history();
	snapshot = analyze(chord, source);
	if (!expect(std::strcmp(snapshot.keyboard_chord.label, "C") == 0,
		    "audio gap discarded native keyboard chord continuity in cycle " + std::to_string(cycle)))
		return false;

	settings.input_mode = mao::AnalysisInputMode::IsolatedGuitar;
	snapshot = analyze(silence, source);
	if (!expect(std::strcmp(snapshot.keyboard_chord.label, "--") == 0 &&
		    std::strcmp(snapshot.guitar_chord.label, "--") == 0,
		    "keyboard/guitar mode switch retained a chord in cycle " + std::to_string(cycle)))
		return false;

	settings.input_mode = mao::AnalysisInputMode::FullMix;
	snapshot = analyze(silence, changed_source);
	if (!expect(std::strcmp(snapshot.root.label, "--") == 0 &&
		    std::strcmp(snapshot.global_chord.label, "--") == 0,
		    "source change retained a full-mix chord in cycle " + std::to_string(cycle)))
		return false;
	for (int repeat = 0; repeat < 8; ++repeat)
		snapshot = analyze(chord, changed_source);
	if (!expect(std::strcmp(snapshot.root.label, "C") == 0,
		    "full-mix chord did not reseed after source change in cycle " + std::to_string(cycle)))
		return false;

	settings.sample_rate = rate_index == 0 ? 44100u : 48000u;
	snapshot = analyze(silence, changed_source);
	if (!expect(std::strcmp(snapshot.root.label, "--") == 0 &&
		    std::strcmp(snapshot.global_chord.label, "--") == 0,
		    "sample-rate change retained a full-mix chord in cycle " + std::to_string(cycle)))
		return false;
	return expect(!invalid_snapshot, "an analysis snapshot contained a non-finite value in cycle " +
			      std::to_string(cycle));
}

} // namespace

int main(int argc, char **argv)
{
	if (argc != 2) {
		std::cerr << "usage: analyzer_long_run_soak CYCLES\n";
		return 2;
	}
	char *end = nullptr;
	const unsigned long parsed_cycles = std::strtoul(argv[1], &end, 10);
	if (!end || *end != '\0' || parsed_cycles == 0 || parsed_cycles > 10000) {
		std::cerr << "analyzer_long_run_soak: cycles must be between 1 and 10000\n";
		return 2;
	}
	const int cycles = static_cast<int>(parsed_cycles);

	std::array<mao_test::Buffer, 2> chords = {};
	for (std::size_t rate_index = 0; rate_index < chords.size(); ++rate_index) {
		const float rate = rate_index == 0 ? 48000.0f : 44100.0f;
		for (int midi : {60, 64, 67})
			mao_test::add_sine(chords[rate_index], mao_test::midi_frequency(midi), 0.35f, rate);
	}
	const mao_test::Buffer silence = {};
	mao::AnalysisSettings settings = mao_test::default_settings();
	settings.analysis_interval_seconds = 0.05f;
	settings.enable_vocal_detection = false;
	settings.enable_other_detection = false;
	mao::AnalysisEngine engine;
	std::vector<double> latencies;
	latencies.reserve(static_cast<std::size_t>(cycles + 1) * 26);
	uint64_t calls = 0;

	// Warm one complete set of histories before taking the bounded-memory baseline.
	if (!run_context_cycle(engine, settings, 0, chords, silence, latencies, calls))
		return 1;
	engine.reset();
	latencies.clear();
	calls = 0;
	const uint64_t rss_baseline_kib = process_peak_rss_kib();
	uint64_t rss_peak_kib = rss_baseline_kib;

	for (int cycle = 0; cycle < cycles; ++cycle) {
		if (!run_context_cycle(engine, settings, cycle, chords, silence, latencies, calls))
			return 1;
		if ((cycle + 1) % 8 == 0 || cycle + 1 == cycles)
			rss_peak_kib = std::max(rss_peak_kib, process_peak_rss_kib());
	}

	for (double latency : latencies) {
		if (!std::isfinite(latency) || latency < 0.0) {
			std::cerr << "analyzer_long_run_soak: invalid analyze latency\n";
			return 1;
		}
	}
	std::sort(latencies.begin(), latencies.end());
	const uint64_t rss_growth_kib = rss_peak_kib >= rss_baseline_kib ? rss_peak_kib - rss_baseline_kib : 0;
	if (rss_baseline_kib != 0 && rss_growth_kib > 64 * 1024) {
		std::cerr << "analyzer_long_run_soak: resident memory grew by " << rss_growth_kib
			  << " KiB after warmup (limit 65536 KiB)\n";
		return 1;
	}
	std::cout << "analyzer_long_run_soak: cycles=" << cycles << " analyze_calls=" << calls
		  << " rss_baseline_kib=" << rss_baseline_kib << " rss_peak_kib=" << rss_peak_kib
		  << " rss_growth_kib=" << rss_growth_kib << " p50_ms=" << percentile_ms(latencies, 0.50)
		  << " p95_ms=" << percentile_ms(latencies, 0.95) << " p99_ms=" << percentile_ms(latencies, 0.99)
		  << " max_ms=" << (latencies.empty() ? 0.0 : latencies.back()) << '\n';
	return 0;
}
