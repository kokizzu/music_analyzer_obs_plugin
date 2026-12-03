#include "analyzer.hpp"
#include <cmath>
#include <cstdio>

namespace mao {
struct SourceTempoDiagnostics {
	static std::size_t pcm_count(const AnalysisEngine &engine) { return engine.pcm_tempo_history_.samples(); }
	static std::size_t cached_pcm_count(const AnalysisEngine &engine) { return engine.pcm_spectral_cache_.pcm.size(); }
	static bool copy_pcm(const AnalysisEngine &engine, std::vector<float> &out) { return engine.pcm_tempo_history_.copy_recent(out); }
};
}

int main()
{
	mao::AnalysisEngine engine;
	mao::AnalysisSettings settings;
	settings.sample_rate = 8000;
	settings.analysis_window_seconds = .1f;
	settings.analysis_interval_seconds = .05f;
	settings.experimental_pcm_tempo_correction = true;
	std::vector<float> window(800);
	for (std::size_t i = 0; i < window.size(); ++i)
		window[i] = .4f * std::sin(2 * 3.141592653589793 * 110 * i / 8000);
	int checks = 0;
	auto check = [&](std::size_t expected, const char *message) {
		++checks;
		const auto count = mao::SourceTempoDiagnostics::pcm_count(engine);
		const auto cached_count = mao::SourceTempoDiagnostics::cached_pcm_count(engine);
		if (count != expected) std::fprintf(stderr, "%s: expected=%zu actual=%zu\n", message, expected, count);
		if (cached_count != expected) std::fprintf(stderr, "%s: expected cached=%zu actual=%zu\n", message, expected, cached_count);
		return count == expected && cached_count == expected;
	};
	auto feed = [&](const char *source, uint64_t dropped = 0) {
		engine.analyze(window.data(), window.size(), settings, source, dropped);
	};
	for (int i = 0; i < 60; ++i) feed("Source A");
	if (!check(24000, "three-second engine history ready")) return 1;
	// A song can change while the capture source name and mode stay unchanged.
	// Once three new seconds arrive, no sample from the previous song survives.
	for (std::size_t i = 0; i < window.size(); ++i)
		window[i] = .4f * std::sin(2 * 3.141592653589793 * 220 * i / 8000);
	for (int i = 0; i < 60; ++i) feed("Source A");
	std::vector<float> recent;
	if (!check(24000, "same-source song transition remains bounded") ||
	    !mao::SourceTempoDiagnostics::copy_pcm(engine, recent)) return 1;
	for (std::size_t i = 0; i < recent.size(); ++i)
		if (recent[i] != window[400 + i % 400]) {
			std::fprintf(stderr, "previous-song PCM survived at sample %zu\n", i);
			return 1;
		}
	engine.invalidate_pcm_tempo_history();
	if (!check(0, "frontend idle skip invalidates PCM without changing source")) return 1;
	feed("Source A");
	if (!check(400, "analysis resumes with fresh PCM after idle skip")) return 1;
	feed("Source B");
	if (!check(400, "source change discards old PCM")) return 1;
	settings.input_mode = mao::AnalysisInputMode::IsolatedGuitar;
	feed("Source B");
	if (!check(400, "input-mode change discards old PCM")) return 1;
	feed("Source B", 1);
	if (!check(400, "dropped-hop discontinuity discards old PCM")) return 1;
	feed("Source B", 1);
	if (!check(800, "unchanged drop counter preserves continuity")) return 1;
	settings.experimental_pcm_tempo_correction = false;
	feed("Source B", 1);
	if (!check(0, "disabled correction retains no active PCM")) return 1;
	settings.experimental_pcm_tempo_correction = true;
	feed("Source B", 1);
	if (!check(400, "reenabling starts fresh history")) return 1;
	engine.analyze(nullptr, 0, settings, "Source B", 1);
	if (!check(0, "missing input invalidates history")) return 1;
	feed("Source B", 1);
	settings.sample_rate = 16000;
	feed("Source B", 1);
	if (!check(800, "rate change invalidates old history")) return 1;
	engine.reset();
	if (!check(0, "explicit engine reset clears history")) return 1;
	std::printf("pcm_tempo_engine_context: %d lifecycle checks passed\n", checks);
	return 0;
}
