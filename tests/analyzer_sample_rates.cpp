#include "analyzer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <vector>

namespace {

bool finite_values(std::initializer_list<float> values)
{
	for (float value : values)
		if (!std::isfinite(value)) return false;
	return true;
}

template <std::size_t N>
bool finite_array(const std::array<float, N> &values)
{
	for (float value : values)
		if (!std::isfinite(value)) return false;
	return true;
}

bool finite_instrument(const mao::InstrumentState &state)
{
	return std::isfinite(state.confidence);
}

bool finite_grid(const mao::NoteGrid &grid)
{
	auto finite_cell = [](const mao::NoteCell &cell) {
		return std::isfinite(cell.level) && std::isfinite(cell.visual_level);
	};
	for (const auto &cell : grid.cells)
		if (!finite_cell(cell)) return false;
	for (const auto &row : grid.rows)
		for (const auto &cell : row)
			if (!finite_cell(cell)) return false;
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
			    snapshot.tempo_debug_event_strength, snapshot.tempo_debug_body_strength,
			    snapshot.tempo_debug_subdivision_strength, snapshot.tempo_debug_kick_strength,
			    snapshot.tempo_debug_bass_strength, snapshot.tempo_debug_snare_strength,
			    snapshot.tempo_debug_tonal_strength, snapshot.cpu_percent, snapshot.ram_mb,
			    snapshot.battery_percent, snapshot.drum_debug_transient_ratio,
			    snapshot.drum_debug_onset, snapshot.drum_debug_kick_body, snapshot.drum_debug_snare_body,
			    snapshot.drum_debug_snare_crack, snapshot.drum_debug_tom_body,
			    snapshot.drum_debug_upper_tom_body, snapshot.drum_debug_ride_tail_ratio,
			    snapshot.drum_debug_cymbal_tail_ratio, snapshot.bass_debug_spectral_confidence,
			    snapshot.bass_debug_spectral_score, snapshot.bass_debug_periodic_confidence,
			    snapshot.bass_debug_periodic_score, snapshot.bass_debug_displayed_confidence,
			    snapshot.bass_debug_displayed_score, snapshot.keyboard_chord_raw_confidence,
			    snapshot.keyboard_chord_smoothed_confidence, snapshot.other_debug_pre_envelope_score,
			    snapshot.other_debug_pre_envelope_raw_level,
			    snapshot.other_debug_pre_envelope_recovery_fundamental_ratio,
			    snapshot.other_debug_pre_envelope_recovery_octave_ratio,
			    snapshot.other_debug_pre_envelope_recovery_fifth_ratio,
			    snapshot.other_debug_pre_envelope_recovery_second_octave_ratio,
			    snapshot.other_debug_pre_envelope_recovery_upper_major_third_ratio,
			    snapshot.other_debug_pre_envelope_recovery_upper_fifth_ratio,
			    snapshot.other_debug_pre_envelope_second_octave_fundamental_ratio,
			    snapshot.other_debug_pre_envelope_second_octave_octave_ratio,
			    snapshot.other_debug_pre_envelope_second_octave_fifth_ratio,
			    snapshot.other_debug_raw_candidate_score, snapshot.other_debug_raw_candidate_level,
			    snapshot.other_debug_raw_recovery_fundamental_ratio,
			    snapshot.other_debug_raw_recovery_octave_ratio,
			    snapshot.other_debug_raw_recovery_fifth_ratio,
			    snapshot.other_debug_raw_recovery_second_octave_ratio,
			    snapshot.other_debug_raw_recovery_upper_major_third_ratio,
			    snapshot.other_debug_raw_recovery_upper_fifth_ratio,
			    snapshot.other_debug_raw_second_octave_fundamental_ratio,
			    snapshot.other_debug_raw_second_octave_octave_ratio,
			    snapshot.other_debug_raw_second_octave_fifth_ratio}))
		return false;
	if (!finite_array(snapshot.drum_debug_bands) || !finite_array(snapshot.drum_debug_segment_bands) ||
	    !finite_array(snapshot.drum_debug_shape_scores) || !finite_array(snapshot.drum_debug_trigger_scores) ||
	    !finite_array(snapshot.drum_debug_trigger_thresholds) ||
	    !finite_array(snapshot.global_chord_debug_chroma) ||
	    !finite_array(snapshot.guitar_chord_debug_probe_levels) ||
	    !finite_array(snapshot.guitar_chord_debug_detection_levels) ||
	    !finite_array(snapshot.guitar_chord_debug_melodic_probe_levels) ||
	    !finite_array(snapshot.keyboard_debug_probe_levels) ||
	    !finite_array(snapshot.keyboard_debug_detection_levels))
		return false;
	for (const auto &drum : snapshot.drums)
		if (!std::isfinite(drum.level)) return false;
	if (!finite_instrument(snapshot.root) || !finite_instrument(snapshot.global_chord) ||
	    !finite_instrument(snapshot.bass) || !finite_instrument(snapshot.guitar) ||
	    !finite_instrument(snapshot.guitar_chord) || !finite_instrument(snapshot.guitar_raw_chord) ||
	    !finite_instrument(snapshot.guitar_smoothed_chord) || !finite_instrument(snapshot.keyboard) ||
	    !finite_instrument(snapshot.keyboard_chord) || !finite_instrument(snapshot.vocal) ||
	    !finite_instrument(snapshot.other) || !finite_instrument(snapshot.other_chord) ||
	    !finite_grid(snapshot.ambiguous_notes) || !finite_grid(snapshot.bass_notes) ||
	    !finite_grid(snapshot.guitar_notes) || !finite_grid(snapshot.guitar_chord_analysis_notes) ||
	    !finite_grid(snapshot.guitar_chord_smoothed_notes) || !finite_grid(snapshot.keyboard_notes) ||
	    !finite_grid(snapshot.keyboard_chord_analysis_notes) ||
	    !finite_grid(snapshot.keyboard_chord_smoothed_notes) || !finite_grid(snapshot.vocal_notes) ||
	    !finite_grid(snapshot.other_notes))
		return false;
	const auto tempo_count = std::min(snapshot.tempo_debug_candidate_count, snapshot.tempo_debug_candidates.size());
	for (std::size_t i = 0; i < tempo_count; ++i) {
		const auto &candidate = snapshot.tempo_debug_candidates[i];
		if (!finite_values({candidate.score, candidate.adjacent_score, candidate.body_score,
				    candidate.adjacent_body_score, candidate.subdivision_score,
				    candidate.adjacent_subdivision_score, candidate.phase_score,
				    candidate.phase_locked_score, candidate.meter_score, candidate.recurrence_score,
				    candidate.kick_recurrence_score, candidate.bass_recurrence_score,
				    candidate.kick_phase_coverage, candidate.bass_phase_coverage,
				    candidate.snare_phase_coverage, candidate.tonal_phase_coverage,
				    candidate.kick_phase_energy_alignment, candidate.bass_phase_energy_alignment,
				    candidate.kick_bass_phase_energy_alignment, candidate.snare_phase_energy_alignment,
				    candidate.tonal_phase_energy_alignment, candidate.phase_body_coverage,
				    candidate.phase_all_coverage, candidate.phase_offset_seconds}))
			return false;
	}
	const auto candidate_count = std::min(snapshot.full_mix_debug_candidate_count,
					      snapshot.full_mix_debug_candidates.size());
	for (std::size_t i = 0; i < candidate_count; ++i) {
		const auto &candidate = snapshot.full_mix_debug_candidates[i];
		if (!finite_values({candidate.ownership_confidence, candidate.onset_strength, candidate.decay_rate,
				    candidate.pitch_stability, candidate.simultaneous_onset, candidate.bass_score,
				    candidate.keyboard_score, candidate.guitar_score, candidate.vocal_score,
				    candidate.other_score, candidate.spectral_level, candidate.pitch_confidence,
				    candidate.periodicity, candidate.harmonicity, candidate.harmonic_fit_error,
				    candidate.spectral_centroid, candidate.spectral_slope, candidate.local_noise_level,
				    candidate.lower_octave_ratio, candidate.harmonic_product_score,
				    candidate.lower_subharmonic_product_ratio, candidate.adjacent_lower_ratio,
				    candidate.adjacent_upper_ratio, candidate.third_octave_ratio}) ||
		    !finite_array(candidate.harmonic_ratios))
			return false;
	}
	const auto keyboard_count = std::min(snapshot.full_mix_keyboard_display_provenance_count,
					     snapshot.full_mix_keyboard_display_provenance.size());
	const auto guitar_count = std::min(snapshot.full_mix_guitar_display_provenance_count,
					    snapshot.full_mix_guitar_display_provenance.size());
	const auto vocal_count = std::min(snapshot.full_mix_vocal_display_provenance_count,
					   snapshot.full_mix_vocal_display_provenance.size());
	for (std::size_t i = 0; i < keyboard_count; ++i)
		if (!std::isfinite(snapshot.full_mix_keyboard_display_provenance[i].score)) return false;
	for (std::size_t i = 0; i < guitar_count; ++i)
		if (!std::isfinite(snapshot.full_mix_guitar_display_provenance[i].score)) return false;
	for (std::size_t i = 0; i < vocal_count; ++i)
		if (!std::isfinite(snapshot.full_mix_vocal_display_provenance[i].score)) return false;
	return true;
}

bool grid_has_midi(const mao::NoteGrid &grid, int midi)
{
	for (const auto &cell : grid.cells)
		if (cell.active && cell.midi == midi) return true;
	for (const auto &row : grid.rows)
		for (const auto &cell : row)
			if (cell.active && cell.midi == midi) return true;
	return false;
}

void add_decayed_tone(std::vector<float> &audio, std::size_t start, uint32_t rate,
		      double frequency, float amplitude, std::size_t samples)
{
	const std::size_t count = std::min(samples, audio.size() - std::min(start, audio.size()));
	for (std::size_t i = 0; i < count; ++i) {
		const float decay = 1.0f - static_cast<float>(i) / static_cast<float>(samples);
		audio[start + i] += amplitude * decay * static_cast<float>(
			std::sin(2.0 * 3.14159265358979323846 * frequency * i / rate));
	}
}

void add_kick(std::vector<float> &audio, std::size_t start, uint32_t rate)
{
	add_decayed_tone(audio, start, rate, 65.0, 0.78f, static_cast<std::size_t>(std::lround(rate * 0.03125)));
	add_decayed_tone(audio, start, rate, 90.0, 0.22f, static_cast<std::size_t>(std::lround(rate * 0.0229)));
	add_decayed_tone(audio, start, rate, 1100.0, 0.26f, static_cast<std::size_t>(std::lround(rate * 0.0108)));
}

bool run_tempo_case(uint32_t rate)
{
	constexpr float bpm = 120.0f;
	constexpr double duration_seconds = 6.0;
	mao::AnalysisSettings settings;
	settings.sample_rate = rate;
	settings.analysis_interval_seconds = 0.05f;
	settings.analysis_window_seconds = 0.1f;
	settings.input_mode = mao::AnalysisInputMode::FullMix;
	const std::size_t window_samples = mao::resolve_analysis_window_samples(settings);
	const std::size_t hop_samples = static_cast<std::size_t>(std::lround(rate * settings.analysis_interval_seconds));
	std::vector<float> audio(static_cast<std::size_t>(rate * duration_seconds));
	const std::size_t beat_samples = static_cast<std::size_t>(std::lround(rate * 60.0f / bpm));
	for (std::size_t beat = 0; beat < audio.size(); beat += beat_samples)
		add_kick(audio, beat, rate);

	mao::AnalysisEngine engine;
	std::vector<float> window(window_samples);
	mao::AnalysisSnapshot snapshot = {};
	for (std::size_t frame = 0; frame < audio.size() / hop_samples; ++frame) {
		const std::size_t end = (frame + 1) * hop_samples;
		const std::size_t source_begin = end > window_samples ? end - window_samples : 0;
		const std::size_t copied = end - source_begin;
		std::fill(window.begin(), window.end(), 0.0f);
		std::copy(audio.begin() + source_begin, audio.begin() + end, window.begin() + (window_samples - copied));
		snapshot = engine.analyze(window.data(), window.size(), settings, "sample-rate tempo", 0);
		if (!finite_snapshot(snapshot)) {
			std::fprintf(stderr, "sample-rate tempo: non-finite snapshot at %u Hz frame %zu\n", rate, frame);
			return false;
		}
	}
	std::printf("sample-rate tempo: rate=%u estimate=%.2f confidence=%.3f\n",
		    rate, snapshot.estimated_bpm, snapshot.bpm_confidence);
	if (std::fabs(snapshot.estimated_bpm - bpm) > 10.0f) {
		std::fprintf(stderr, "sample-rate tempo: expected 120 +/- 10 BPM at %u Hz\n", rate);
		return false;
	}
	return true;
}

} // namespace

int main()
{
	constexpr std::array<uint32_t, 9> rates = {8000, 11025, 16000, 22050, 32000, 44100, 48000, 96000, 192000};
	int checks = 0;
	for (uint32_t rate : rates) {
		mao::AnalysisSettings settings;
		settings.sample_rate = rate;
		settings.input_mode = mao::AnalysisInputMode::IsolatedKeyboard;
		const std::size_t count = mao::resolve_analysis_window_samples(settings);
		std::vector<float> pitch(count);
		std::vector<float> near_nyquist(count);
		const double near_nyquist_hz = rate * 0.48;
		for (std::size_t i = 0; i < count; ++i) {
			const double time = static_cast<double>(i) / rate;
			pitch[i] = static_cast<float>(0.35 * std::sin(2.0 * 3.14159265358979323846 * 440.0 * time) +
					     0.08 * std::sin(2.0 * 3.14159265358979323846 * 880.0 * time));
			near_nyquist[i] = static_cast<float>(0.35 * std::sin(
				2.0 * 3.14159265358979323846 * near_nyquist_hz * time));
		}
		mao::AnalysisEngine pitch_engine;
		mao::AnalysisSnapshot pitch_snapshot = {};
		for (int frame = 0; frame < 3; ++frame) {
			pitch_snapshot = pitch_engine.analyze(pitch.data(), pitch.size(), settings, "sample-rate keyboard", 0);
			if (!finite_snapshot(pitch_snapshot)) {
				std::fprintf(stderr, "sample-rate pitch: non-finite snapshot at %u Hz\n", rate);
				return 1;
			}
		}
		++checks;
		if (!grid_has_midi(pitch_snapshot.keyboard_notes, 69)) {
			std::fprintf(stderr, "sample-rate pitch: A4 was not active at %u Hz (label=%s)\n",
				     rate, pitch_snapshot.keyboard.label);
			return 1;
		}
		mao::AnalysisSettings near_settings = settings;
		near_settings.input_mode = mao::AnalysisInputMode::FullMix;
		mao::AnalysisEngine near_engine;
		mao::AnalysisSnapshot near_snapshot = {};
		for (int frame = 0; frame < 3; ++frame) {
			near_snapshot = near_engine.analyze(near_nyquist.data(), near_nyquist.size(), near_settings,
							    "near Nyquist", 0);
			if (!finite_snapshot(near_snapshot)) {
				std::fprintf(stderr, "near-Nyquist probe: non-finite snapshot at %u Hz\n", rate);
				return 1;
			}
		}
		++checks;
		std::printf("sample-rate pitch and near-Nyquist: rate=%u window=%zu A4=active near=finite\n",
			    rate, count);
	}
	for (uint32_t rate : rates) {
		if (!run_tempo_case(rate)) return 1;
		++checks;
	}
	std::printf("analyzer sample rates: %d rate/pitch/near-Nyquist/tempo checks passed\n", checks);
	return 0;
}
