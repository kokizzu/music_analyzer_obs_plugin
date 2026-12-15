#include "analyzer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <limits>
#include <utility>
#include <vector>

namespace {

bool finite_values(std::initializer_list<float> values)
{
	for (float value : values)
		if (!std::isfinite(value)) return false;
	return true;
}

bool finite_grid(const mao::NoteGrid &grid)
{
	for (const auto &cell : grid.cells)
		if (!std::isfinite(cell.level) || !std::isfinite(cell.visual_level)) return false;
	for (const auto &row : grid.rows)
		for (const auto &cell : row)
			if (!std::isfinite(cell.level) || !std::isfinite(cell.visual_level)) return false;
	return true;
}

bool finite_snapshot(const mao::AnalysisSnapshot &snapshot)
{
	if (!finite_values({snapshot.rms, snapshot.peak, snapshot.low_energy, snapshot.mid_energy,
			    snapshot.high_energy, snapshot.estimated_bpm, snapshot.bpm_confidence,
			    snapshot.immediate_source_bpm, snapshot.immediate_source_bpm_confidence,
			    snapshot.extended_source_bpm, snapshot.extended_source_bpm_confidence,
			    snapshot.permissive_tracker_bpm, snapshot.permissive_tracker_confidence,
			    snapshot.high_tempo_tracker_bpm, snapshot.high_tempo_tracker_confidence,
			    snapshot.phase_estimated_bpm, snapshot.phase_bpm_confidence,
			    snapshot.cpu_percent, snapshot.ram_mb, snapshot.battery_percent,
			    snapshot.drum_debug_transient_ratio, snapshot.drum_debug_onset,
			    snapshot.drum_debug_kick_body, snapshot.drum_debug_snare_body,
			    snapshot.drum_debug_snare_crack, snapshot.drum_debug_tom_body,
			    snapshot.drum_debug_upper_tom_body, snapshot.drum_debug_ride_tail_ratio,
			    snapshot.drum_debug_cymbal_tail_ratio, snapshot.bass_debug_spectral_confidence,
			    snapshot.bass_debug_spectral_score, snapshot.bass_debug_periodic_confidence,
			    snapshot.bass_debug_periodic_score, snapshot.bass_debug_displayed_confidence,
			    snapshot.bass_debug_displayed_score, snapshot.keyboard_chord_raw_confidence,
			    snapshot.keyboard_chord_smoothed_confidence, snapshot.other_debug_raw_candidate_score,
			    snapshot.other_debug_raw_candidate_level}))
		return false;
	for (const auto &drum : snapshot.drums)
		if (!std::isfinite(drum.level)) return false;
	const mao::InstrumentState *instruments[] = {&snapshot.root, &snapshot.global_chord, &snapshot.bass,
		&snapshot.guitar, &snapshot.guitar_chord, &snapshot.guitar_raw_chord,
		&snapshot.guitar_smoothed_chord, &snapshot.keyboard, &snapshot.keyboard_chord,
		&snapshot.vocal, &snapshot.other, &snapshot.other_chord};
	for (const auto *instrument : instruments)
		if (!std::isfinite(instrument->confidence)) return false;
	const mao::NoteGrid *grids[] = {&snapshot.ambiguous_notes, &snapshot.bass_notes, &snapshot.guitar_notes,
		&snapshot.guitar_chord_analysis_notes, &snapshot.guitar_chord_smoothed_notes,
		&snapshot.keyboard_notes, &snapshot.keyboard_chord_analysis_notes,
		&snapshot.keyboard_chord_smoothed_notes, &snapshot.vocal_notes, &snapshot.other_notes};
	for (const auto *grid : grids)
		if (!finite_grid(*grid)) return false;
	return true;
}

std::vector<float> make_tone(std::size_t count, float dc, float amplitude)
{
	constexpr double rate = 48000.0;
	constexpr double pi = 3.14159265358979323846;
	std::vector<float> samples(count);
	for (std::size_t i = 0; i < count; ++i)
		samples[i] = dc + amplitude * static_cast<float>(std::sin(2.0 * pi * 440.0 * i / rate));
	return samples;
}

std::vector<float> make_clipped_tone(std::size_t count)
{
	constexpr double rate = 48000.0;
	constexpr double pi = 3.14159265358979323846;
	std::vector<float> samples(count);
	for (std::size_t i = 0; i < count; ++i) {
		const float raw = 1.5f * static_cast<float>(std::sin(2.0 * pi * 440.0 * i / rate));
		samples[i] = std::clamp(raw, -0.5f, 0.5f);
	}
	return samples;
}

bool check_case(const char *name, const std::vector<float> &samples, const mao::AnalysisSettings &settings)
{
	mao::AnalysisEngine engine;
	mao::AnalysisSnapshot snapshot = {};
	for (int frame = 0; frame < 3; ++frame)
		snapshot = engine.analyze(samples.data(), samples.size(), settings, "input safety", 0);
	if (!finite_snapshot(snapshot)) {
		std::fprintf(stderr, "%s produced non-finite output: rms=%g peak=%g bpm=%g confidence=%g\n", name,
			     snapshot.rms, snapshot.peak, snapshot.estimated_bpm, snapshot.bpm_confidence);
		return false;
	}
	std::printf("input safety: %-20s rms=%g peak=%g finite\n", name, snapshot.rms, snapshot.peak);
	return true;
}

} // namespace

int main()
{
	mao::AnalysisSettings settings;
	settings.sample_rate = 48000;
	settings.input_mode = mao::AnalysisInputMode::FullMix;
	const std::size_t count = mao::resolve_analysis_window_samples(settings);
	const auto clean = make_tone(count, 0.0f, 0.35f);
	int checks = 0;
	bool passed = true;
	auto run_case = [&](const char *name, const std::vector<float> &samples) {
		passed = check_case(name, samples, settings) && passed;
		++checks;
	};
	run_case("clean reference", clean);
	for (const auto &invalid : std::array<std::pair<const char *, float>, 3>{{
		{"quiet NaN", std::numeric_limits<float>::quiet_NaN()},
		{"positive infinity", std::numeric_limits<float>::infinity()},
		{"negative infinity", -std::numeric_limits<float>::infinity()},
	}}) {
		auto samples = clean;
		samples[count / 3] = invalid.second;
		run_case(invalid.first, samples);
	}
	std::vector<float> denormal(count, std::numeric_limits<float>::denorm_min());
	run_case("denormal", denormal);
	run_case("hard clipped waveform", make_clipped_tone(count));
	run_case("over-range input", make_tone(count, 0.0f, 8.0f));
	run_case("DC offset", make_tone(count, 0.75f, 0.2f));
	std::vector<float> extreme(count);
	for (std::size_t i = 0; i < count; ++i)
		extreme[i] = i & 1 ? std::numeric_limits<float>::max() : -std::numeric_limits<float>::max();
	run_case("extreme finite", extreme);
	std::printf("analyzer direct input safety: %d cases %s\n", checks, passed ? "passed" : "failed");
	return passed ? 0 : 1;
}
