#include "../src/analyzer.cpp"

#include <cstdio>
#include <cstring>
#include <string>

namespace mao {
namespace test_internal {

struct Runner {
	int checks = 0;
	int failures = 0;

	void expect(bool ok, const std::string &message)
	{
		++checks;
		if (!ok) {
			++failures;
			std::fprintf(stderr, "%s\n", message.c_str());
		}
	}
};

void check_measured_low_hihat_crash_primary_recovery(Runner &runner)
{
	runner.expect(
		one_shot_measured_low_hihat_crash_primary_recovery_supported(true, true, false, 0.50f, 0.30f,
																0.30f),
		"measured crash recovery: expected low-hihat crash boundary to pass");
	runner.expect(
		!one_shot_measured_low_hihat_crash_primary_recovery_supported(true, true, false, 0.49f, 0.30f,
																0.30f),
		"measured crash recovery: expected weak crash level to stay out");
	runner.expect(
		!one_shot_measured_low_hihat_crash_primary_recovery_supported(true, true, false, 0.50f, 0.31f,
																0.30f),
		"measured crash recovery: expected active hihat competitor to stay out");
	runner.expect(
		!one_shot_measured_low_hihat_crash_primary_recovery_supported(true, true, false, 0.50f, 0.30f,
																0.31f),
		"measured crash recovery: expected low-band-heavy control to stay out");
	runner.expect(
		!one_shot_measured_low_hihat_crash_primary_recovery_supported(false, true, false, 0.90f, 0.00f,
																0.00f),
		"measured crash recovery: expected non-drum mode to stay out");
	runner.expect(
		!one_shot_measured_low_hihat_crash_primary_recovery_supported(true, false, false, 0.90f, 0.00f,
																0.00f),
		"measured crash recovery: expected non-one-shot mode to stay out");
	runner.expect(
		!one_shot_measured_low_hihat_crash_primary_recovery_supported(true, true, true, 0.90f, 0.00f, 0.00f),
		"measured crash recovery: expected later window to stay out");
	runner.expect(
		one_shot_measured_crash_level_transient_primary_recovery_supported(true, true, 0.55f, 1.525f),
		"measured crash level/transient recovery: expected boundary to pass");
	runner.expect(
		!one_shot_measured_crash_level_transient_primary_recovery_supported(true, true, 0.549f, 1.20f),
		"measured crash level/transient recovery: expected weak crash level to stay out");
	runner.expect(
		!one_shot_measured_crash_level_transient_primary_recovery_supported(true, true, 0.80f, 1.526f),
		"measured crash level/transient recovery: expected high transient to stay out");
	runner.expect(
		!one_shot_measured_crash_level_transient_primary_recovery_supported(false, true, 0.90f, 1.20f),
		"measured crash level/transient recovery: expected non-drum mode to stay out");
	runner.expect(
		!one_shot_measured_crash_level_transient_primary_recovery_supported(true, false, 0.90f, 1.20f),
		"measured crash level/transient recovery: expected non-one-shot mode to stay out");
}

void check_measured_ride_shape_recovery(Runner &runner)
{
	runner.expect(
		one_shot_measured_ride_shape_recovery_supported(true, true, 5.0f, 6.666f, 7.0f, 10.0f, 0.30f),
		"measured ride recovery: expected bounded ride shape to pass");
	runner.expect(
		!one_shot_measured_ride_shape_recovery_supported(true, true, 4.99f, 6.0f, 7.0f, 10.0f, 0.30f),
		"measured ride recovery: expected weak absolute ride band to stay out");
	runner.expect(
		!one_shot_measured_ride_shape_recovery_supported(true, true, 5.0f, 6.0f, 6.99f, 10.0f, 0.30f),
		"measured ride recovery: expected weak ride segment to stay out");
	runner.expect(
		!one_shot_measured_ride_shape_recovery_supported(true, true, 5.0f, 6.0f, 7.0f, 10.0f, 0.29f),
		"measured ride recovery: expected low high-band energy to stay out");
	runner.expect(
		!one_shot_measured_ride_shape_recovery_supported(true, true, 4.5f, 5.0f, 7.0f, 8.0f, 0.80f),
		"measured ride recovery: expected weak ride-to-hat band ratio to stay out");
	runner.expect(
		!one_shot_measured_ride_shape_recovery_supported(true, true, 5.0f, 6.0f, 6.0f, 10.0f, 0.80f),
		"measured ride recovery: expected weak ride-to-hat segment ratio to stay out");
	runner.expect(
		!one_shot_measured_ride_shape_recovery_supported(false, true, 8.0f, 8.0f, 8.0f, 8.0f, 0.80f),
		"measured ride recovery: expected non-drum mode to stay out");
	runner.expect(
		!one_shot_measured_ride_shape_recovery_supported(true, false, 8.0f, 8.0f, 8.0f, 8.0f, 0.80f),
		"measured ride recovery: expected non-one-shot mode to stay out");
	runner.expect(
		one_shot_measured_ride_primary_recovery_supported(true, true, 0.80f, 1.0f, 0.20f, true, 5.0f, 6.666f, 7.0f, 10.0f,
												0.30f),
		"measured ride primary recovery: expected strong active ride to pass");
	runner.expect(
		!one_shot_measured_ride_primary_recovery_supported(true, true, 0.59f, 1.0f, 0.20f, true, 5.0f, 6.666f, 7.0f,
												10.0f, 0.30f),
		"measured ride primary recovery: expected weak ride level ratio to stay out");
	runner.expect(
		!one_shot_measured_ride_primary_recovery_supported(true, true, 0.80f, 1.0f, 0.31f, true, 5.0f, 6.666f, 7.0f,
												10.0f, 0.30f),
		"measured ride primary recovery: expected strong snare competitor to stay out");
	runner.expect(
		!one_shot_measured_ride_primary_recovery_supported(true, true, 0.80f, 1.0f, 0.20f, false, 5.0f, 6.666f, 7.0f, 10.0f,
												0.30f),
		"measured ride primary recovery: expected unsupported ride shape to stay out");
	runner.expect(
		!one_shot_measured_ride_primary_recovery_supported(true, true, 0.80f, 1.0f, 0.20f, true, 6.9f, 10.0f, 7.0f, 10.0f,
												0.30f),
		"measured ride primary recovery: expected weak ride-to-hat band ratio to stay out");
	runner.expect(
		one_shot_measured_ride_level_band_primary_recovery_supported(true, true, 0.68f, 0.30f),
		"measured ride level-band recovery: expected lower boundary to pass");
	runner.expect(
		one_shot_measured_ride_level_band_primary_recovery_supported(true, true, 0.72f, 0.00f),
		"measured ride level-band recovery: expected upper boundary to pass");
	runner.expect(
		!one_shot_measured_ride_level_band_primary_recovery_supported(true, true, 0.679f, 0.00f),
		"measured ride level-band recovery: expected weak level to stay out");
	runner.expect(
		!one_shot_measured_ride_level_band_primary_recovery_supported(true, true, 0.721f, 0.00f),
		"measured ride level-band recovery: expected high level to stay out");
	runner.expect(
		!one_shot_measured_ride_level_band_primary_recovery_supported(true, true, 0.70f, 0.31f),
		"measured ride level-band recovery: expected strong snare competitor to stay out");
	runner.expect(
		one_shot_measured_ride_lower_level_band_primary_recovery_supported(true, true, 0.60f, 0.30f, 0.30f),
		"measured ride lower-level recovery: expected lower boundary to pass");
	runner.expect(
		one_shot_measured_ride_lower_level_band_primary_recovery_supported(true, true, 0.68f, 0.00f, 0.00f),
		"measured ride lower-level recovery: expected upper boundary to pass");
	runner.expect(
		!one_shot_measured_ride_lower_level_band_primary_recovery_supported(true, true, 0.599f, 0.00f, 0.00f),
		"measured ride lower-level recovery: expected weak level to stay out");
	runner.expect(
		!one_shot_measured_ride_lower_level_band_primary_recovery_supported(true, true, 0.64f, 0.31f, 0.00f),
		"measured ride lower-level recovery: expected strong snare competitor to stay out");
	runner.expect(
		!one_shot_measured_ride_lower_level_band_primary_recovery_supported(true, true, 0.64f, 0.00f, 0.31f),
		"measured ride lower-level recovery: expected strong crash competitor to stay out");
	runner.expect(
		one_shot_measured_ride_upper_level_band_primary_recovery_supported(true, true, 0.73f, 0.30f, 0.30f),
		"measured ride upper-level recovery: expected lower boundary to pass");
	runner.expect(
		one_shot_measured_ride_upper_level_band_primary_recovery_supported(true, true, 0.76f, 0.00f, 0.00f),
		"measured ride upper-level recovery: expected upper boundary to pass");
	runner.expect(
		!one_shot_measured_ride_upper_level_band_primary_recovery_supported(true, true, 0.72f, 0.00f, 0.00f),
		"measured ride upper-level recovery: expected lower edge to stay out");
	runner.expect(
		!one_shot_measured_ride_upper_level_band_primary_recovery_supported(true, true, 0.761f, 0.00f, 0.00f),
		"measured ride upper-level recovery: expected high level to stay out");
	runner.expect(
		one_shot_measured_ride_level_ratio_primary_recovery_supported(true, true, 0.64f, 0.80f),
		"measured ride level-ratio recovery: expected lower ride boundary to pass");
	runner.expect(
		one_shot_measured_ride_level_ratio_primary_recovery_supported(true, true, 0.80f, 1.00f),
		"measured ride level-ratio recovery: expected ratio boundary to pass");
	runner.expect(
		!one_shot_measured_ride_level_ratio_primary_recovery_supported(true, true, 0.639f, 0.70f),
		"measured ride level-ratio recovery: expected weak ride level to stay out");
	runner.expect(
		!one_shot_measured_ride_level_ratio_primary_recovery_supported(true, true, 0.64f, 0.79f),
		"measured ride level-ratio recovery: expected weak ride-to-hat ratio to stay out");
	runner.expect(
		!one_shot_measured_ride_level_ratio_primary_recovery_supported(false, true, 0.90f, 1.00f),
		"measured ride level-ratio recovery: expected non-drum mode to stay out");
	runner.expect(
		!one_shot_measured_ride_level_ratio_primary_recovery_supported(true, false, 0.90f, 1.00f),
		"measured ride level-ratio recovery: expected non-one-shot mode to stay out");
}

ChordResult make_crowded_chord(const char *label)
{
	ChordResult chord;
	std::snprintf(chord.label, sizeof(chord.label), "%s", label);
	chord.root = 0;
	chord.confidence = 0.80f;
	chord.uncertain = false;
	return chord;
}

ChordResult make_stable_chord(const char *label, int root)
{
	ChordResult chord;
	std::snprintf(chord.label, sizeof(chord.label), "%s", label);
	chord.root = root;
	chord.confidence = 0.80f;
	chord.uncertain = false;
	return chord;
}

void set_pitch(NoteGrid &grid, int pitch_class, float level)
{
	pitch_class = ((pitch_class % 12) + 12) % 12;
	NoteCell &cell = grid.cells[static_cast<std::size_t>(pitch_class)];
	cell.active = true;
	cell.level = level;
	cell.visual_level = level;
	cell.midi = 60 + pitch_class;
}

void set_midi(NoteGrid &grid, int midi, float level)
{
	const int pitch_class = midi_pitch_class(midi);
	NoteCell &cell = grid.cells[static_cast<std::size_t>(pitch_class)];
	cell.active = true;
	cell.level = level;
	cell.visual_level = level;
	cell.midi = midi;
	std::snprintf(cell.label, sizeof(cell.label), "%d", midi);
}

void set_probe_level(std::array<float, kNoteProbeCount> &powers, int midi, float level)
{
	if (midi < kFirstMidi || midi > kLastMidi)
		return;
	powers[static_cast<std::size_t>(midi - kFirstMidi)] = level * level;
}

void check_misrouted_vocal_mirror_requires_classifier_evidence(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Other;
	candidate.midi = 60;
	candidate.spectral_level = 0.90f;
	candidate.pitch_confidence = 0.80f;
	candidate.periodicity = 0.80f;
	candidate.harmonic_fit_error = 0.05f;
	candidate.local_noise_level = 0.10f;
	candidate.spectral_centroid = 0.20f;
	candidate.vocal_score = 0.0f;
	runner.expect(!full_mix_supported_misrouted_vocal_display(candidate),
		      "vocal mirror: expected generic Other pitch without Vocal evidence to stay out");

	candidate.vocal_score = kMisroutedVocalDisplayScoreFloor;
	runner.expect(full_mix_supported_misrouted_vocal_display(candidate),
		      "vocal mirror: expected classifier-backed misrouted pitch to remain available");
	candidate.harmonic_product_score = 10.0f;
	candidate.third_octave_ratio = 0.01f;
	candidate.harmonic_ratios = {1.0f, 0.30f, 0.20f, 0.16f, 0.02f};
	runner.expect(
		full_mix_vocal_immediate_confirmation_candidate_supported(candidate, 60, 1.0f),
		"vocal mirror: expected a strong non-Vocal candidate to qualify for immediate confirmation");
	candidate.vocal_score = 0.0f;
	candidate.spectral_level = 0.92f;
	candidate.pitch_confidence = 0.89f;
	candidate.periodicity = 0.78f;
	candidate.harmonic_fit_error = 0.06f;
	candidate.local_noise_level = 0.14f;
	candidate.spectral_centroid = 0.22f;
	candidate.spectral_slope = 0.18f;
	candidate.harmonic_ratios = {1.0f, 0.18f, 0.08f, 0.06f, 0.04f};
	runner.expect(
		full_mix_raw_vocal_display_supported(candidate, 60, 1.0f),
		"vocal mirror: expected the bounded harmonic-tail profile to qualify without Vocal score");
	runner.expect(
		full_mix_raw_vocal_immediate_confirmation_supported(candidate, 60, 1.0f),
		"vocal mirror: expected the bounded harmonic-tail profile to qualify for immediate confirmation");
	candidate.owner = InstrumentKind::Vocal;
	runner.expect(
		!full_mix_vocal_immediate_confirmation_candidate_supported(candidate, 60, 1.0f),
		"vocal mirror: expected the immediate raw-candidate path to remain non-Vocal-only");
	candidate.owner = InstrumentKind::Other;
	candidate.vocal_rejected_for_polyphony = true;
	runner.expect(!full_mix_supported_misrouted_vocal_display(candidate),
		      "vocal mirror: expected polyphonic rejection to remain authoritative");
}

void check_soft_vocal_display_recovers_exact_midrange_pitch(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Keyboard;
	candidate.midi = 64;
	candidate.spectral_level = 1.0f;
	candidate.pitch_confidence = 0.92f;
	candidate.periodicity = 0.75f;
	candidate.harmonic_fit_error = 0.06f;
	candidate.local_noise_level = 0.08f;
	candidate.spectral_centroid = 0.10f;
	runner.expect(full_mix_soft_vocal_display_fallback_supported(candidate),
		      "vocal fallback: expected a strong exact midrange pitch to remain displayable");

	candidate.midi = 56;
	runner.expect(!full_mix_soft_vocal_display_fallback_supported(candidate),
		      "vocal fallback: expected low clean keyboard pitch to stay out of the Vocal row");
	candidate.midi = 64;
	candidate.spectral_level = 0.60f;
	runner.expect(!full_mix_soft_vocal_display_fallback_supported(candidate),
		      "vocal fallback: expected a weak keyboard pitch to stay out");
}

void check_sustained_other_owned_vocal_display_recovery(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Other;
	candidate.midi = 60;
	candidate.other_score = 0.79f;
	candidate.spectral_level = 0.26f;
	candidate.pitch_confidence = 0.16f;
	candidate.periodicity = 0.64f;
	candidate.harmonicity = 3.40f;
	candidate.harmonic_fit_error = 0.78f;
	candidate.spectral_centroid = 0.53f;
	candidate.spectral_slope = 1.84f;
	candidate.local_noise_level = 0.16f;
	candidate.pitch_stability = 0.92f;
	candidate.simultaneous_onset = 0.0f;
	candidate.decay_rate = 0.0f;
	candidate.harmonic_ratios[1] = 0.55f;
	candidate.harmonic_ratios[2] = 2.24f;
	candidate.harmonic_ratios[3] = 0.25f;
	runner.expect(full_mix_other_owned_sustained_vocal_display_supported(candidate),
		      "vocal mirror: expected sustained Other-owned voiced pitch recovery");
	runner.expect(full_mix_supported_misrouted_vocal_display(candidate),
		      "vocal mirror: expected sustained recovery to reach the display admission path");
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = candidate;
	runner.expect(full_mix_vocal_display_profile_protected(ownership, candidate.midi),
		      "vocal mirror: expected sustained recovery to retain full visual level");

	candidate.pitch_stability = 0.40f;
	runner.expect(!full_mix_other_owned_sustained_vocal_display_supported(candidate),
		      "vocal mirror: expected unstable Other-owned pitch to stay out");
	candidate.pitch_stability = 0.92f;
	candidate.simultaneous_onset = 0.50f;
	runner.expect(!full_mix_other_owned_sustained_vocal_display_supported(candidate),
		      "vocal mirror: expected crowded onset to stay out");
	candidate.simultaneous_onset = 0.0f;
	candidate.keyboard_score = 0.50f;
	runner.expect(!full_mix_other_owned_sustained_vocal_display_supported(candidate),
		      "vocal mirror: expected a competing named-row owner to stay out");
}

void check_clean_instrumental_vocal_mirror_blocks_misclassified_owner(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Vocal;
	candidate.vocal_score = 0.05f;
	candidate.spectral_centroid = 0.05f;
	candidate.harmonic_ratios[2] = 0.03f;
	candidate.harmonic_ratios[3] = 0.03f;
	candidate.harmonic_ratios[4] = 0.03f;
	runner.expect(full_mix_clean_instrumental_vocal_mirror_blocked(candidate),
		      "vocal mirror: expected clean instrumental shape to be blocked regardless of owner");

	candidate.vocal_score = 0.241f;
	runner.expect(!full_mix_clean_instrumental_vocal_mirror_blocked(candidate),
		      "vocal mirror: expected measured vocal evidence to remain available");

	candidate.vocal_score = 0.05f;
	candidate.spectral_centroid = 0.11f;
	runner.expect(!full_mix_clean_instrumental_vocal_mirror_blocked(candidate),
		      "vocal mirror: expected non-clean spectral shape to remain available");
}

void check_vocal_confirmation_suppresses_all_pending_candidates(Runner &runner)
{
	FullMixOwnership ownership = {};
	ownership.vocal_candidates.push_back(NoteCandidate{60, 0.90f, 0.90f});
	ownership.vocal_candidates.push_back(NoteCandidate{64, 0.45f, 0.45f});
	int tracked_midi = -1;
	int pending_midi = -1;
	int pending_hits = 0;
	int tracked_misses = 0;
	float tracked_score = 0.0f;

	stabilize_full_mix_vocal_ownership(ownership, tracked_midi, pending_midi, pending_hits,
							tracked_misses, tracked_score);
	runner.expect(ownership.vocal_candidates.empty(),
			      "vocal confirmation: expected every unconfirmed candidate to leave the Vocal row");
	runner.expect(ownership.ambiguous_candidates.size() == 2,
			      "vocal confirmation: expected every pending candidate to be retained as ambiguous");
	runner.expect(ownership.ambiguous[60 - kFirstMidi] && ownership.ambiguous[64 - kFirstMidi],
			      "vocal confirmation: expected both pending pitches to remain available for arbitration");

	ownership = {};
	ownership.vocal_candidates.push_back(NoteCandidate{64, 0.95f, 0.95f});
	ownership.vocal_candidates.push_back(NoteCandidate{60, 0.35f, 0.35f});
	tracked_midi = 60;
	pending_midi = -1;
	pending_hits = 0;
	tracked_misses = 0;
	tracked_score = 0.50f;
	stabilize_full_mix_vocal_ownership(ownership, tracked_midi, pending_midi, pending_hits,
							tracked_misses, tracked_score);
	runner.expect(candidate_list_has_midi(ownership.vocal_candidates, 60),
			      "vocal confirmation: expected the already-tracked pitch to survive a new pending pitch");
	runner.expect(!candidate_list_has_midi(ownership.vocal_candidates, 64),
			      "vocal confirmation: expected the new pitch to wait for confirmation");

	ownership = {};
	ownership.vocal_candidates.push_back(NoteCandidate{65, 0.95f, 0.95f});
	tracked_midi = 60;
	pending_midi = 64;
	pending_hits = 1;
	tracked_misses = 2;
	tracked_score = 0.50f;
	stabilize_full_mix_vocal_ownership(ownership, tracked_midi, pending_midi, pending_hits,
						 tracked_misses, tracked_score);
	runner.expect(tracked_midi < 0,
			      "vocal confirmation: expected an old pitch to expire after repeated replacements, tracked=" +
					  std::to_string(tracked_midi) + " pending=" + std::to_string(pending_midi) +
					  " hits=" + std::to_string(pending_hits) + " misses=" +
					  std::to_string(tracked_misses));
}

void check_tracked_vocal_continuation(Runner &runner)
{
	FullMixOwnership ownership = {};
	NoteCandidateList candidates;
	std::array<float, kNoteProbeCount> note_powers = {};
	set_probe_level(note_powers, 60, 0.55f);
	retain_tracked_full_mix_vocal_candidate(candidates, ownership, note_powers, 60, 64, 1, 1,
									0.80f, 0.10f);
	runner.expect(candidate_list_has_midi(candidates, 60),
			      "vocal continuation: expected the confirmed pitch to survive one replacement frame");
	runner.expect(!candidate_list_has_midi(candidates, 64),
			      "vocal continuation: expected the unconfirmed replacement to stay suppressed");

	candidates = {};
	note_powers.fill(0.0f);
	set_probe_level(note_powers, 60, 0.08f);
	set_probe_level(note_powers, 64, 0.55f);
	retain_tracked_full_mix_vocal_candidate(candidates, ownership, note_powers, 60, -1, 0, 1,
									0.80f, 0.0f);
	runner.expect(candidate_list_has_midi(candidates, 60),
				      "vocal continuation: expected a masked but present tracked pitch to survive");

	candidates = {};
	note_powers.fill(0.0f);
	retain_tracked_full_mix_vocal_candidate(candidates, ownership, note_powers, 60, -1, 0, 2,
									0.80f, 0.0f);
	runner.expect(!candidate_list_has_midi(candidates, 60),
				      "vocal continuation: expected silence to block stale pitch restoration");

	candidates = {};
	set_probe_level(note_powers, 60, 0.55f);
	retain_tracked_full_mix_vocal_candidate(candidates, ownership, note_powers, 60, -1, 0, 4,
									0.80f, 0.0f);
	runner.expect(candidate_list_has_midi(candidates, 60),
				      "vocal continuation: expected pitch support to survive the full display grace period");

	candidates = {};
	retain_tracked_full_mix_vocal_candidate(candidates, ownership, note_powers, 60, -1, 0, 5,
									0.80f, 0.0f);
	runner.expect(!candidate_list_has_midi(candidates, 60),
				      "vocal continuation: expected stale pitch to expire after the display grace period");

	candidates = {};
	FullMixDebugCandidate debug = {};
	debug.midi = 60;
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = debug;
	retain_tracked_full_mix_vocal_candidate(candidates, ownership, note_powers, 60, -1, 0, 1,
									0.80f, 0.10f);
	runner.expect(candidate_list_has_midi(candidates, 60),
			      "vocal continuation: expected current debug evidence to preserve a tuned pitch");
}

void check_generic_vocal_display_confirmation(Runner &runner)
{
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0].midi = 60;
	NoteCandidateList candidates;
	std::array<float, kNoteProbeCount> note_powers = {};
	set_probe_level(note_powers, 60, 0.55f);
	int tracked_midi = -1;
	int pending_midi = -1;
	int pending_hits = 0;
	int tracked_misses = 0;
	float tracked_score = 0.0f;

	candidates.push_back(NoteCandidate{60, 0.80f, 0.44f});
	stabilize_tracked_full_mix_vocal_display_candidates(candidates, ownership, note_powers,
								 tracked_midi, pending_midi, pending_hits,
								 tracked_misses, tracked_score, 0.10f);
	runner.expect(tracked_midi < 0 && pending_midi == 60 && pending_hits == 1,
			      "generic vocal display: expected first candidate to remain pending");

	candidates = {};
	candidates.push_back(NoteCandidate{60, 0.80f, 0.44f});
	stabilize_tracked_full_mix_vocal_display_candidates(candidates, ownership, note_powers,
								 tracked_midi, pending_midi, pending_hits,
								 tracked_misses, tracked_score, 0.10f);
	runner.expect(tracked_midi == 60,
			      "generic vocal display: expected the same pitch to confirm after two frames");

	candidates = {};
	candidates.push_back(NoteCandidate{59, 1.00f, 0.44f});
	stabilize_tracked_full_mix_vocal_display_candidates(candidates, ownership, note_powers,
								 tracked_midi, pending_midi, pending_hits,
								 tracked_misses, tracked_score, 0.10f);
	runner.expect(candidate_list_has_midi(candidates, 60) && !candidate_list_has_midi(candidates, 59),
			      "generic vocal display: expected one replacement frame to retain the tracked pitch");
}

void check_low_vocal_alias_requires_classifier_evidence(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Other;
	candidate.midi = 45;
	candidate.spectral_level = 0.90f;
	candidate.pitch_confidence = 0.80f;
	candidate.periodicity = 0.80f;
	candidate.harmonic_fit_error = 0.05f;
	candidate.spectral_centroid = 0.40f;
	candidate.spectral_slope = 0.80f;
	candidate.harmonic_ratios[1] = 0.55f;
	candidate.harmonic_ratios[2] = 0.20f;
	candidate.harmonic_ratios[3] = 0.10f;
	candidate.harmonic_ratios[4] = 0.05f;
	runner.expect(!measured_low_vocal_fundamental_alias_supported(candidate),
		      "low vocal alias: expected unverified Other profile to stay out");

	candidate.vocal_score = 0.10f;
	runner.expect(measured_low_vocal_fundamental_alias_supported(candidate),
		      "low vocal alias: expected classifier-backed Other profile to remain available");
}

void check_mid_acoustic_guitar_display_floor(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Ambiguous;
	candidate.midi = 50;
	candidate.spectral_level = 1.0f;
	candidate.pitch_confidence = 0.839f;
	candidate.periodicity = 0.717f;
	candidate.harmonic_fit_error = 0.044f;
	candidate.local_noise_level = 0.241f;
	candidate.spectral_centroid = 0.185f;
	candidate.spectral_slope = 0.201f;
	candidate.guitar_score = 0.066f;
	candidate.keyboard_score = 0.147f;
	candidate.vocal_score = 0.787f;
	candidate.harmonic_ratios[1] = 0.126f;
	candidate.harmonic_ratios[2] = 0.044f;
	candidate.harmonic_ratios[3] = 0.116f;
	candidate.harmonic_ratios[4] = 0.067f;
	runner.expect(measured_mid_acoustic_guitar_display_floor_supported(candidate),
				  "mid acoustic guitar floor: expected measured D3 shape");
	const FullMixOwnership empty_ownership = {};
	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Guitar, candidate, empty_ownership) == 50,
				  "mid acoustic guitar floor: expected native mirror pitch");
	runner.expect(!ambiguous_pure_low_bass_keyboard_mirror(candidate, FullMixDisplayRow::Guitar, 50),
				  "mid acoustic guitar floor: unexpected low-bass keyboard rejection");
	runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Guitar, candidate, 50),
				  "mid acoustic guitar floor: expected Guitar mirror support");
	FullMixOwnership measured_ownership = {};
	measured_ownership.global_note_levels[static_cast<std::size_t>(50 - kFirstMidi)] = 1.0f;
	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Guitar, candidate,
								 measured_ownership) == 50,
				  "mid acoustic guitar floor: ownership changed mirror pitch");
	NoteCandidateList measured_candidates;
	add_full_mix_display_mirror(measured_candidates, measured_ownership, candidate,
						FullMixDisplayRow::Guitar);
	runner.expect(candidate_list_has_midi(measured_candidates, 50),
				  "mid acoustic guitar floor: expected mirror candidate");
	const NoteCandidateList pruned_candidates =
		prune_shadowed_full_mix_guitar_display_candidates(measured_ownership, measured_candidates);
	runner.expect(candidate_list_has_midi(pruned_candidates, 50),
				  "mid acoustic guitar floor: expected candidate after shadow prune");
	FullMixOwnership low_level_ownership = {};
	NoteCandidateList low_level_candidates;
	add_full_mix_display_mirror(low_level_candidates, low_level_ownership, candidate,
						FullMixDisplayRow::Guitar);
	runner.expect(candidate_list_has_midi(low_level_candidates, 50),
				  "mid acoustic guitar floor: expected recovery below global level floor");
	FullMixOwnership pipeline_ownership = {};
	pipeline_ownership.debug_candidate_count = 1;
	pipeline_ownership.debug_candidates[0] = candidate;
	const NoteCandidateList pipeline_candidates = full_mix_display_candidates(
		pipeline_ownership, FullMixDisplayRow::Guitar, nullptr, nullptr);
	runner.expect(candidate_list_has_midi(pipeline_candidates, 50),
				  "mid acoustic guitar floor: expected full ownership pipeline candidate");

	candidate.guitar_score = 0.0f;
	runner.expect(!measured_mid_acoustic_guitar_display_floor_supported(candidate),
		      "mid acoustic guitar floor: expected weak guitar evidence to stay out");
}

void check_auto_source_mode_resolution(Runner &runner)
{
	AnalysisSettings settings = {};
	settings.input_mode = AnalysisInputMode::Auto;
	runner.expect(resolve_input_mode(settings, "Electric Bass") == AnalysisInputMode::IsolatedBass,
		      "auto source mode: expected bass source to use isolated bass mode");
	runner.expect(resolve_input_mode(settings, "Lead Guitar") == AnalysisInputMode::IsolatedGuitar,
		      "auto source mode: expected guitar source to use isolated guitar mode");
	runner.expect(resolve_input_mode(settings, "Piano Keys") == AnalysisInputMode::IsolatedKeyboard,
		      "auto source mode: expected keyboard source to use isolated keyboard mode");
	runner.expect(resolve_input_mode(settings, "Lead Vocal") == AnalysisInputMode::IsolatedVocal,
		      "auto source mode: expected vocal source to use isolated vocal mode");
	runner.expect(resolve_input_mode(settings, "Brass Section") == AnalysisInputMode::IsolatedOther,
		      "auto source mode: expected brass source to use isolated other mode");
	runner.expect(resolve_input_mode(settings, "MIC/AUX") == AnalysisInputMode::FullMix,
		      "auto source mode: expected generic mic source to stay full mix");
	runner.expect(resolve_input_mode(settings, "OBS MIX") == AnalysisInputMode::FullMix,
		      "auto source mode: expected generic OBS mix to stay full mix");
	runner.expect(infer_input_mode_from_source("BASS Clarinet") == AnalysisInputMode::IsolatedOther,
		      "auto source mode: instrument-family hints must precede the generic bass token");
	runner.expect(single_family_hint_from_source("Piano and Guitar") == AnalysisInputMode::FullMix,
		      "mixed source hint: multiple families must remain full mix");
	runner.expect(single_family_hint_from_source("Bassoon track") == AnalysisInputMode::IsolatedOther,
		      "mixed source hint: bassoon must remain an other-family source");
	runner.expect(is_monophonic_other_track_source("Violin stem"),
		      "monophonic source hint: expected named string stem");
	runner.expect(!is_monophonic_other_track_source("Piano track") &&
			      !is_monophonic_other_track_source(nullptr),
		      "monophonic source hint: generic or missing name must stay disabled");

	settings.input_mode = AnalysisInputMode::FullMix;
	runner.expect(resolve_input_mode(settings, "Lead Vocal") == AnalysisInputMode::FullMix,
		      "explicit source mode: expected configured full mix to override source name");
}

void check_missing_low_acoustic_e1_keyboard_octave_alias(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Other;
	candidate.midi = 40;
	candidate.ownership_confidence = 0.758f;
	candidate.other_score = 0.758f;
	candidate.guitar_score = 0.242f;
	candidate.spectral_level = 0.378f;
	candidate.pitch_confidence = 0.248f;
	candidate.periodicity = 0.689f;
	candidate.harmonic_fit_error = 0.153f;
	candidate.local_noise_level = 0.591f;
	candidate.spectral_centroid = 0.379f;
	candidate.spectral_slope = 0.468f;
	candidate.harmonic_product_score = 9.84f;
	candidate.lower_subharmonic_product_ratio = 2.90f;
	const FullMixOwnership empty_ownership = {};
	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Keyboard, candidate,
								 empty_ownership) == 28,
			      "low acoustic piano E1: expected E2 harmonic to project to E1");
	runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Keyboard, candidate, 28),
			      "low acoustic piano E1: expected lower keyboard display support");

	candidate.spectral_level = 0.90f;
	candidate.pitch_confidence = 0.70f;
	candidate.periodicity = 0.55f;
	candidate.other_score = 0.0f;
	candidate.guitar_score = 1.0f;
	candidate.lower_subharmonic_product_ratio = 0.0f;
	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Keyboard, candidate,
								 empty_ownership) != 28,
			      "low acoustic piano E1: expected bass-like high-energy control to avoid E1 projection");
	runner.expect(!full_mix_display_mirror_supported(FullMixDisplayRow::Keyboard, candidate, 28),
			      "low acoustic piano E1: expected bass-like high-energy control to stay out");
}

void check_clean_acoustic_guitar_piano_confusion_recovery(Runner &runner)
{
	NoteEvidence evidence = {};
	evidence.pitch_confidence = 0.923f;
	evidence.periodicity = 0.815f;
	evidence.harmonic_fit_error = 0.077f;
	evidence.local_noise_level = 0.044f;
	evidence.spectral_centroid = 0.217f;
	evidence.spectral_slope = 0.228f;
	runner.expect(measured_clean_guitar_piano_confusion_supported(
			evidence, 61, 0.217f, 0.046f, 0.224f, 0.007f),
		      "clean acoustic guitar/piano confusion: expected measured guitar profile");

	NoteEvidence piano = evidence;
	piano.spectral_centroid = 0.061f;
	piano.spectral_slope = 0.025f;
	runner.expect(!measured_clean_guitar_piano_confusion_supported(
			piano, 77, 0.116f, 0.026f, 0.002f, 0.001f),
		      "clean acoustic guitar/piano confusion: expected piano control rejection");
}

void check_initial_generic_snare_onset_recovery(Runner &runner)
{
	runner.expect(initial_generic_snare_onset_supported(
			false, false, false, true, true, false, false,
			1.185f, 1.791f, 1.420f, 0.887f, 0.072f,
			5.287f, 6.067f, 1.638f, 2.013f),
		      "initial generic snare: expected measured acoustic snare profile");
	runner.expect(initial_generic_snare_onset_supported(
			false, false, false, true, true, true, false,
			1.185f, 1.791f, 1.420f, 0.887f, 0.072f,
			5.287f, 6.067f, 1.638f, 2.013f),
		      "initial generic snare: accepts a suppressed but corroborated profile");
	runner.expect(initial_generic_snare_onset_supported(
			false, false, false, true, true, true, false,
			1.319f, 1.725f, 1.420f, 0.773f, 0.074f,
			3.837f, 5.430f, 0.413f, 2.103f),
		      "initial generic snare: accepts a suppressed low-crack profile");
	runner.expect(!initial_generic_snare_onset_supported(
			false, false, false, true, true, true, false,
			1.185f, 1.791f, 1.420f, 0.887f, 0.072f,
			5.287f, 6.067f, 0.10f, 2.013f),
		      "initial generic snare: rejects a suppressed sub-floor crack profile");
	runner.expect(initial_generic_snare_onset_supported(
			false, false, false, true, true, false, false,
			1.134f, 1.821f, 1.420f, 0.939f, 0.035f,
			4.267f, 6.531f, 0.534f, 2.373f),
		      "initial generic snare: expected low-crack snare profile");
	runner.expect(!initial_generic_snare_onset_supported(
			false, false, false, true, true, false, true,
			1.497f, 1.463f, 1.420f, 0.553f, 0.188f,
			39.173f, 72.105f, 5.230f, 31.311f),
		      "initial generic snare: expected hihat-shaped control rejection");
	runner.expect(!initial_generic_snare_onset_supported(
			false, false, false, true, true, false, false,
			1.345f, 1.727f, 1.420f, 0.776f, 0.189f,
			2.481f, 4.800f, 0.495f, 1.095f),
		      "initial generic snare: expected weak shell-body control rejection");
	runner.expect(!initial_generic_snare_onset_supported(
			false, true, false, true, true, false, false,
			1.185f, 1.791f, 1.420f, 0.887f, 0.072f,
			5.287f, 6.067f, 1.638f, 2.013f),
		      "initial generic snare: expected named drum source to use scoped path");
}

void check_low_wind_other_octave_alias_without_lower_level(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Other;
	candidate.midi = 49;
	candidate.ownership_confidence = 0.862f;
	candidate.other_score = 0.862f;
	candidate.spectral_level = 0.443f;
	candidate.pitch_confidence = 0.273f;
	candidate.periodicity = 0.651f;
	candidate.harmonicity = 4.402f;
	candidate.harmonic_fit_error = 0.596f;
	candidate.local_noise_level = 0.324f;
	candidate.spectral_centroid = 0.527f;
	candidate.spectral_slope = 1.051f;
	candidate.harmonic_ratios = {1.0f, 1.634f, 1.656f, 0.616f, 0.496f};

	FullMixOwnership ownership = {};
	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Other, candidate, ownership) == 37,
			      "low-wind Other alias: expected lower octave without lower global level");
	runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Other, candidate, 37),
			      "low-wind Other alias: expected lower octave display support");
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = candidate;
	const NoteCandidateList candidates =
		full_mix_display_candidates(ownership, FullMixDisplayRow::Other);
	runner.expect(candidate_list_has_midi(candidates, 37),
			      "low-wind Other alias: expected full display assembly to retain lower octave");

	candidate.harmonic_ratios[1] = 0.10f;
	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Other, candidate, ownership) != 37,
			      "low-wind Other alias: expected weak upper partial profile to stay out");
}

void check_low_acoustic_bass_suboctave_display(Runner &runner)
{
	NoteGrid grid = {};
	InstrumentState state = {};
	std::array<float, kNoteProbeCount> powers = {};
	set_midi(grid, 40, 0.96f); // E2 selected octave
	set_probe_level(powers, 28, 0.08f); // E1 acoustic body
	set_probe_level(powers, 40, 1.00f);
	prefer_low_acoustic_bass_suboctave_primary(grid, state, powers, -1);
	runner.expect(grid.cells[4].midi == 28,
		      "low acoustic bass suboctave: expected E1 beneath bounded E2 octave alias");

	grid = {};
	state = {};
	powers.fill(0.0f);
	set_midi(grid, 40, 0.96f);
	set_probe_level(powers, 28, 0.03f); // too weak for the measured profile
	set_probe_level(powers, 40, 1.00f);
	prefer_low_acoustic_bass_suboctave_primary(grid, state, powers, -1);
	runner.expect(grid.cells[4].midi == 40,
		      "low acoustic bass suboctave: expected sub-floor body to stay at E2");

	grid = {};
	state = {};
	powers.fill(0.0f);
	set_midi(grid, 36, 0.96f); // C2 selected octave
	set_probe_level(powers, 24, 0.025f); // C1 bowed-acoustic body
	set_probe_level(powers, 36, 1.00f);
	set_probe_level(powers, 43, 0.20f); // G2 fifth from the bowed harmonic stack
	prefer_low_acoustic_bass_suboctave_primary(grid, state, powers, -1);
	runner.expect(grid.cells[0].midi == 24,
		      "low acoustic bass suboctave: expected bounded bowed C1 body beneath C2 octave alias");

	grid = {};
	state = {};
	powers.fill(0.0f);
	set_midi(grid, 36, 0.96f);
	set_probe_level(powers, 24, 0.006f); // below the bowed-acoustic body floor
	set_probe_level(powers, 36, 1.00f);
	set_probe_level(powers, 43, 0.20f);
	prefer_low_acoustic_bass_suboctave_primary(grid, state, powers, -1);
	runner.expect(grid.cells[0].midi == 36,
		      "low acoustic bass suboctave: expected sub-floor C1 body to stay at C2");

	grid = {};
	state = {};
	powers.fill(0.0f);
	set_midi(grid, 36, 0.96f);
	set_probe_level(powers, 24, 0.025f);
	set_probe_level(powers, 36, 1.00f);
	prefer_low_acoustic_bass_suboctave_primary(grid, state, powers, -1);
	runner.expect(grid.cells[0].midi == 36,
		      "low acoustic bass suboctave: expected fifth-free C2 to stay at C2");
}

void check_other_owned_electric_bass_body_recovery(Runner &runner)
{
	static constexpr int kBassMidi = 41; // F2
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kBassMidi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.87f;
	debug.other_score = 0.87f;
	debug.guitar_score = 0.13f;
	debug.spectral_level = 0.82f;
	debug.pitch_confidence = 0.54f;
	debug.periodicity = 0.70f;
	debug.harmonic_fit_error = 0.30f;
	debug.local_noise_level = 0.50f;
	debug.harmonic_ratios = {1.0f, 1.10f, 0.72f, 0.30f, 0.08f};
	ownership.global_note_levels[static_cast<std::size_t>(kBassMidi - kFirstMidi)] = 0.82f;

	NoteGrid grid = {};
	InstrumentState state = {};
	restore_full_mix_other_owned_electric_bass_bodies(grid, state, ownership, -1);
	runner.expect(note_grid_midi_level(grid, kBassMidi) >= 0.70f,
		      "other-owned electric bass body: expected F2 to populate the bass grid");

	FullMixOwnership weak = ownership;
	weak.debug_candidates[0].harmonic_ratios[1] = 0.50f;
	grid = {};
	state = {};
	restore_full_mix_other_owned_electric_bass_bodies(grid, state, weak, -1);
	runner.expect(!note_grid_midi_level(grid, kBassMidi),
		      "other-owned electric bass body: expected thin non-bass shape to remain absent");

	FullMixOwnership clean_contrabass = {};
	clean_contrabass.debug_candidate_count = 1;
	FullMixDebugCandidate &clean_debug = clean_contrabass.debug_candidates[0];
	clean_debug.midi = 49;
	clean_debug.owner = InstrumentKind::Other;
	clean_debug.ownership_confidence = 0.70f;
	clean_debug.other_score = 0.70f;
	clean_debug.spectral_level = 1.00f;
	clean_debug.pitch_confidence = 0.83f;
	clean_debug.periodicity = 0.85f;
	clean_debug.harmonic_fit_error = 0.10f;
	clean_debug.local_noise_level = 0.27f;
	clean_debug.spectral_centroid = 0.34f;
	clean_debug.harmonic_ratios = {1.0f, 0.61f, 0.35f, 0.22f, 0.09f};
	clean_contrabass.global_note_levels[static_cast<std::size_t>(clean_debug.midi - kFirstMidi)] =
		0.90f;
	grid = {};
	state = {};
	restore_full_mix_other_owned_electric_bass_bodies(grid, state, clean_contrabass, -1);
	runner.expect(note_grid_midi_level(grid, clean_debug.midi) >= 0.80f,
		      "other-owned clean contrabass body: expected C#3 to populate the bass grid");

	clean_contrabass.debug_candidates[0].harmonic_ratios[1] = 0.75f;
	grid = {};
	state = {};
	restore_full_mix_other_owned_electric_bass_bodies(grid, state, clean_contrabass, -1);
	runner.expect(!note_grid_midi_level(grid, clean_debug.midi),
		      "other-owned clean contrabass body: expected dense low Other shape to remain absent");

	FullMixOwnership textured_contrabass = clean_contrabass;
	FullMixDebugCandidate &textured_debug = textured_contrabass.debug_candidates[0];
	textured_debug.harmonic_ratios = {1.0f, 0.80f, 0.39f, 0.22f, 0.09f};
	grid = {};
	state = {};
	restore_full_mix_other_owned_electric_bass_bodies(grid, state, textured_contrabass, -1);
	runner.expect(note_grid_midi_level(grid, textured_debug.midi) >= 0.80f,
		      "other-owned textured contrabass body: expected C#3 to populate the bass grid");

	textured_contrabass.debug_candidates[0].harmonic_ratios[4] = 0.02f;
	grid = {};
	state = {};
	restore_full_mix_other_owned_electric_bass_bodies(grid, state, textured_contrabass, -1);
	runner.expect(!note_grid_midi_level(grid, textured_debug.midi),
		      "other-owned textured contrabass body: expected a weak fifth partial to remain absent");

	NoteGrid bass_shadow_grid = {};
	NoteGrid other_shadow_grid = {};
	InstrumentState bass_shadow_state = {};
	set_midi(bass_shadow_grid, kBassMidi, 0.80f);
	set_midi(other_shadow_grid, kBassMidi, 1.00f);
	suppress_other_dominant_same_pitch_bass_shadows(bass_shadow_grid, bass_shadow_state,
								     other_shadow_grid, ownership, -1);
	runner.expect(note_grid_midi_level(bass_shadow_grid, kBassMidi) > 0.0f,
		      "other-owned electric bass body: expected recovered F2 to survive Other shadow cleanup");

	FullMixOwnership generic_other_shadow = ownership;
	generic_other_shadow.debug_candidates[0].harmonic_ratios[1] = 0.50f;
	bass_shadow_grid = {};
	bass_shadow_state = {};
	set_midi(bass_shadow_grid, kBassMidi, 0.80f);
	suppress_other_dominant_same_pitch_bass_shadows(bass_shadow_grid, bass_shadow_state,
								     other_shadow_grid, generic_other_shadow, -1);
	runner.expect(note_grid_midi_level(bass_shadow_grid, kBassMidi) <= 0.0f,
		      "other-owned electric bass body: expected unqualified Other shadow to keep existing cleanup");

	FullMixDebugCandidate ambiguous_choir = {};
	ambiguous_choir.midi = 64;
	ambiguous_choir.owner = InstrumentKind::Ambiguous;
	ambiguous_choir.ownership_confidence = 0.80f;
	ambiguous_choir.other_score = 0.90f;
	runner.expect(!measured_ambiguous_choir_vocal_mirror_supported(ambiguous_choir),
		      "ambiguous choir mirror: expected instrumental Other-only candidate to stay out of vocal row");
	ambiguous_choir.vocal_score = 0.18f;
	runner.expect(!measured_ambiguous_choir_vocal_mirror_supported(ambiguous_choir),
		      "ambiguous choir mirror: expected a nonzero vocal score without a vocal tone profile to stay out");
	ambiguous_choir.vocal_tone_profile_supported = true;
	runner.expect(measured_ambiguous_choir_vocal_mirror_supported(ambiguous_choir),
		      "ambiguous choir mirror: expected independently vocal-supported candidate to remain eligible");

	NoteEvidence clean_guitar_vocal_confusion = {};
	clean_guitar_vocal_confusion.pitch_confidence = 0.92f;
	clean_guitar_vocal_confusion.periodicity = 0.75f;
	clean_guitar_vocal_confusion.harmonic_fit_error = 0.03f;
	clean_guitar_vocal_confusion.local_noise_level = 0.04f;
	clean_guitar_vocal_confusion.spectral_centroid = 0.06f;
	clean_guitar_vocal_confusion.spectral_slope = 0.03f;
	runner.expect(measured_clean_guitar_vocal_confusion_supported(clean_guitar_vocal_confusion, 64, 0.008f),
		      "clean guitar vocal confusion: expected measured clean guitar profile to route away from vocals");
	clean_guitar_vocal_confusion.local_noise_level = 0.08f;
	runner.expect(!measured_clean_guitar_vocal_confusion_supported(clean_guitar_vocal_confusion, 64, 0.008f),
		      "clean guitar vocal confusion: expected noisy vocal body to retain vocal eligibility");

	NoteEvidence clean_guitar_piano_confusion = {};
	clean_guitar_piano_confusion.pitch_confidence = 0.85f;
	clean_guitar_piano_confusion.periodicity = 0.68f;
	clean_guitar_piano_confusion.harmonic_fit_error = 0.05f;
	clean_guitar_piano_confusion.local_noise_level = 0.11f;
	clean_guitar_piano_confusion.spectral_centroid = 0.04f;
	clean_guitar_piano_confusion.spectral_slope = 0.01f;
	runner.expect(measured_clean_guitar_piano_confusion_supported(
			      clean_guitar_piano_confusion, 64, 0.05f, 0.006f, 0.002f, 0.002f),
		      "clean guitar piano confusion: expected measured clean guitar profile to route away from piano");
	clean_guitar_piano_confusion.local_noise_level = 0.002f;
	runner.expect(!measured_clean_guitar_piano_confusion_supported(
			      clean_guitar_piano_confusion, 64, 0.05f, 0.006f, 0.002f, 0.002f),
		      "clean guitar piano confusion: expected quiet piano body to retain piano eligibility");

}

void check_ambiguous_full_mix_display_fallback(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Ambiguous;
	candidate.ownership_confidence = 0.48f;
	candidate.spectral_level = 0.72f;
	candidate.pitch_confidence = 0.80f;
	candidate.periodicity = 0.70f;
	candidate.harmonic_fit_error = 0.12f;
	candidate.local_noise_level = 0.08f;
	candidate.keyboard_score = 0.82f;
	candidate.guitar_score = 0.35f;
	candidate.vocal_score = 0.10f;
	candidate.other_score = 0.20f;
	runner.expect(full_mix_ambiguous_display_fallback_supported(
			candidate, FullMixDisplayRow::Keyboard),
		      "ambiguous display fallback: expected a clear keyboard score leader to be recoverable");
	runner.expect(!full_mix_ambiguous_display_fallback_supported(
			candidate, FullMixDisplayRow::Guitar),
		      "ambiguous display fallback: expected a non-winning row to stay suppressed");

	candidate.guitar_score = 0.79f;
	candidate.keyboard_score = 0.82f;
	runner.expect(!full_mix_ambiguous_display_fallback_supported(
			candidate, FullMixDisplayRow::Keyboard),
		      "ambiguous display fallback: expected a near-tied score to stay ambiguous");

	candidate.guitar_score = 0.20f;
	candidate.local_noise_level = 0.46f;
	runner.expect(!full_mix_ambiguous_display_fallback_supported(
			candidate, FullMixDisplayRow::Keyboard),
		      "ambiguous display fallback: expected a noisy pitch to stay suppressed");
}

void check_direct_full_mix_bass_survives_alias_cleanup(Runner &runner)
{
	RangeResult displayed = {};
	displayed.midi = 40;
	displayed.confidence = 0.62f;
	displayed.score = 0.22f;
	RangeResult spectral = displayed;
	FullMixOwnership ownership = {};

	NoteGrid grid = {};
	InstrumentState state = {};
	runner.expect(restore_direct_full_mix_bass_after_alias_cleanup(
			grid, state, ownership, displayed, spectral, 0.25f, 0.10f),
		      "direct full-mix bass recovery: expected matching strong spectral note to restore");
	runner.expect(note_grid_midi_visual_level(grid, displayed.midi) > 0.0f,
		      "direct full-mix bass recovery: expected restored bass cell to be visible");

	RangeResult weak_spectral = spectral;
	weak_spectral.confidence = 0.27f;
	grid = {};
	state = {};
	runner.expect(!restore_direct_full_mix_bass_after_alias_cleanup(
			grid, state, ownership, displayed, weak_spectral, 0.25f, 0.10f),
		      "direct full-mix bass recovery: expected weak spectral candidate to stay suppressed");

	RangeResult competing_spectral = spectral;
	competing_spectral.midi = displayed.midi + 1;
	grid = {};
	state = {};
	runner.expect(!restore_direct_full_mix_bass_after_alias_cleanup(
			grid, state, ownership, displayed, competing_spectral, 0.25f, 0.10f),
		      "direct full-mix bass recovery: expected mismatched pitch to stay suppressed");

	FullMixOwnership named_owner = {};
	named_owner.debug_candidate_count = 1;
	named_owner.debug_candidates[0].midi = displayed.midi;
	named_owner.debug_candidates[0].owner = InstrumentKind::Guitar;
	grid = {};
	state = {};
	runner.expect(!restore_direct_full_mix_bass_after_alias_cleanup(
			grid, state, named_owner, displayed, spectral, 0.25f, 0.10f),
		      "direct full-mix bass recovery: expected exact guitar owner to remain suppressed");
}

void check_low_brass_suboctave_display(Runner &runner)
{
	NoteGrid grid = {};
	InstrumentState state = {};
	std::array<float, kNoteProbeCount> powers = {};
	set_midi(grid, 38, 0.96f); // D2 selected octave
	set_probe_level(powers, 26, 0.72f); // D1 direct brass body
	set_probe_level(powers, 38, 1.00f);
	prefer_low_brass_suboctave_primary(grid, state, powers, -1);
	runner.expect(grid.cells[2].midi == 26,
		      "low brass suboctave: expected bounded D1 body beneath D2 octave alias");

	grid = {};
	state = {};
	powers.fill(0.0f);
	set_midi(grid, 38, 0.96f);
	set_probe_level(powers, 26, 0.40f); // below the direct-body floor
	set_probe_level(powers, 38, 1.00f);
	prefer_low_brass_suboctave_primary(grid, state, powers, -1);
	runner.expect(grid.cells[2].midi == 38,
		      "low brass suboctave: expected weak D1 body to stay at D2");

	grid = {};
	state = {};
	powers.fill(0.0f);
	set_midi(grid, 40, 0.96f); // E2 is intentionally outside this profile
	set_probe_level(powers, 28, 0.72f);
	set_probe_level(powers, 40, 1.00f);
	prefer_low_brass_suboctave_primary(grid, state, powers, -1);
	runner.expect(grid.cells[4].midi == 40,
		      "low brass suboctave: expected E2 outside D2--D#2 profile to stay at E2");
}

void check_quiet_monophonic_other_recovery_bounds(Runner &runner)
{
	runner.expect(is_quiet_monophonic_other_recovery_candidate(36, 0.0030f),
		      "quiet monophonic other recovery: expected direct C2 peak at the lower RMS floor");
	runner.expect(!is_quiet_monophonic_other_recovery_candidate(35, 0.0040f),
		      "quiet monophonic other recovery: expected sub-C2 leakage to stay rejected");
	runner.expect(!is_quiet_monophonic_other_recovery_candidate(60, 0.0029f),
		      "quiet monophonic other recovery: expected sub-floor peak to stay rejected");
	runner.expect(!is_quiet_monophonic_other_recovery_candidate(60, 0.0055f),
		      "quiet monophonic other recovery: expected normal-level peak to use the regular route");
	runner.expect(is_strong_quiet_monophonic_other_recovery_candidate(61, 0.0023f, 2.10f),
		      "strong quiet monophonic recovery: expected a dominant C#4-class body below the usual RMS floor");
	runner.expect(!is_strong_quiet_monophonic_other_recovery_candidate(61, 0.0023f, 1.79f),
		      "strong quiet monophonic recovery: expected a weaker quiet peak to stay rejected");
	runner.expect(!is_strong_quiet_monophonic_other_recovery_candidate(35, 0.0023f, 2.10f),
		      "strong quiet monophonic recovery: expected sub-C2 leakage to stay rejected");
	runner.expect(!is_strong_quiet_monophonic_other_recovery_candidate(61, 0.0019f, 2.10f),
		      "strong quiet monophonic recovery: expected sub-floor audio to stay rejected");
	runner.expect(is_quiet_named_brass_d4_recovery_candidate("brass track", 62, 0.0021f, 0.70f),
		      "quiet named brass D4 recovery: expected measured direct D4 tail to remain eligible");
	runner.expect(!is_quiet_named_brass_d4_recovery_candidate("wind track", 62, 0.0021f, 0.70f),
		      "quiet named brass D4 recovery: expected non-brass tail to stay rejected");
	runner.expect(!is_quiet_named_brass_d4_recovery_candidate("brass track", 61, 0.0021f, 0.70f),
		      "quiet named brass D4 recovery: expected neighboring pitch to stay rejected");
	runner.expect(!is_quiet_named_brass_d4_recovery_candidate("brass track", 62, 0.0021f, 0.69f),
		      "quiet named brass D4 recovery: expected weak direct body to stay rejected");
	runner.expect(is_quiet_named_string_d3_recovery_candidate("string track", 50, 0.0018f, 0.81f),
		      "quiet named string D3 recovery: expected measured direct D3 tail to remain eligible");
	runner.expect(!is_quiet_named_string_d3_recovery_candidate("brass track", 50, 0.0018f, 0.81f),
		      "quiet named string D3 recovery: expected non-string tail to stay rejected");
	runner.expect(!is_quiet_named_string_d3_recovery_candidate("string track", 50, 0.0017f, 0.81f),
		      "quiet named string D3 recovery: expected sub-floor tail to stay rejected");
	runner.expect(!is_quiet_named_string_d3_recovery_candidate("string track", 50, 0.0018f, 0.79f),
		      "quiet named string D3 recovery: expected weak direct body to stay rejected");
	runner.expect(is_quiet_named_wind_as3_recovery_candidate("wind track", 58, 0.0027f, 0.96f),
		      "quiet named wind A#3 recovery: expected measured direct tail to remain eligible");
	runner.expect(!is_quiet_named_wind_as3_recovery_candidate("string track", 58, 0.0027f, 0.96f),
		      "quiet named wind A#3 recovery: expected non-wind tail to stay rejected");
	runner.expect(!is_quiet_named_wind_as3_recovery_candidate("wind track", 57, 0.0027f, 0.96f),
		      "quiet named wind A#3 recovery: expected neighboring pitch to stay rejected");
	runner.expect(!is_quiet_named_wind_as3_recovery_candidate("wind track", 58, 0.0025f, 0.96f),
		      "quiet named wind A#3 recovery: expected sub-floor tail to stay rejected");
	runner.expect(!is_quiet_named_wind_as3_recovery_candidate("wind track", 58, 0.0027f, 0.89f),
		      "quiet named wind A#3 recovery: expected weak direct body to stay rejected");
	runner.expect(is_quiet_named_string_g4_recovery_candidate("string track", 67, 0.0027f, 2.05f),
		      "quiet named string G4 recovery: expected measured direct tail to remain eligible");
	runner.expect(!is_quiet_named_string_g4_recovery_candidate("wind track", 67, 0.0027f, 2.05f),
		      "quiet named string G4 recovery: expected non-string tail to stay rejected");
	runner.expect(!is_quiet_named_string_g4_recovery_candidate("string track", 66, 0.0027f, 2.05f),
		      "quiet named string G4 recovery: expected neighboring pitch to stay rejected");
	runner.expect(!is_quiet_named_string_g4_recovery_candidate("string track", 67, 0.0025f, 2.05f),
		      "quiet named string G4 recovery: expected sub-floor tail to stay rejected");
	runner.expect(!is_quiet_named_string_g4_recovery_candidate("string track", 67, 0.0027f, 1.99f),
		      "quiet named string G4 recovery: expected weak direct body to stay rejected");
}

void check_quiet_monophonic_other_visual_floor(Runner &runner)
{
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 55, 1.00f); // G3 direct monophonic peak
	NoteGrid grid = {};
	InstrumentState state = {};
	constexpr float rms = 0.0034f;
	set_instrument_note_set(grid, state, powers, kMonophonicOtherMinMidi, kOtherMaxMidi,
						-1, 1.0f, rms, 1, nullptr, nullptr, false, nullptr, 0.30f,
						false, true, kMonophonicOtherQuietRecoveryFloor,
						note_visual_loudness(rms, kMonophonicOtherQuietRecoveryFloor));
	const NoteCell g3 = grid.cells[midi_pitch_class(55)];
	runner.expect(g3.active && g3.midi == 55,
		      "quiet monophonic other visual floor: expected admitted G3 peak to retain a visible cell");
	runner.expect(g3.level >= kNoteEnvelopeNewNoteFloor,
		      "quiet monophonic other visual floor: expected admitted G3 peak to clear immediate confirmation");
	std::array<NoteTrackingState, kNoteProbeCount> tracking = {};
	smooth_note_grid_envelope(grid, state, tracking, -1, 0.10f, 1, nullptr,
				 kNoteAttackConfirmFrames, kMonophonicOtherImmediateConfirmFloor,
				 kNoteEnvelopeReleaseSeconds, kMonophonicOtherImmediateConfirmFloor);
	const NoteCell &smoothed_g3 = grid.cells[midi_pitch_class(55)];
	runner.expect(smoothed_g3.active && smoothed_g3.midi == 55,
		      "quiet monophonic other visual floor: expected immediately confirmed G3 to remain visible");

	powers.fill(0.0f);
	set_probe_level(powers, 61, 2.10f); // C#4 strong direct monophonic body
	grid = {};
	state = {};
	constexpr float strong_quiet_rms = 0.0023f;
	const bool strong_quiet_recovery =
		is_strong_quiet_monophonic_other_recovery_candidate(61, strong_quiet_rms, 2.10f);
	const float strong_quiet_floor = strong_quiet_recovery ?
		kMonophonicOtherStrongQuietRecoveryFloor : kMonophonicOtherQuietRecoveryFloor;
	const float strong_quiet_visual_loudness =
		std::max(note_visual_loudness(strong_quiet_rms, strong_quiet_floor),
			 strong_quiet_recovery ? kNoteEnvelopeNewNoteFloor * 1.05f : 0.0f);
	set_instrument_note_set(grid, state, powers, kMonophonicOtherMinMidi, kOtherMaxMidi,
				-1, 1.0f, strong_quiet_rms, 1, nullptr, nullptr, false, nullptr, 0.30f,
				false, true, strong_quiet_floor, strong_quiet_visual_loudness);
	const NoteCell &cs4 = grid.cells[midi_pitch_class(61)];
	runner.expect(cs4.active && cs4.midi == 61,
		      "strong quiet monophonic visual floor: expected C#4 peak below the usual RMS floor to reach the grid");
	runner.expect(cs4.level >= kNoteEnvelopeNewNoteFloor,
		      "strong quiet monophonic visual floor: expected C#4 peak to clear immediate confirmation");
}

void check_recovered_monophonic_fundamental_blocks_lower_repromotion(Runner &runner)
{
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 45, 0.60f); // A2 raw subharmonic
	set_probe_level(powers, 57, 1.00f); // A3 recovered physical fundamental
	NoteGrid recovered_grid = {};
	InstrumentState recovered_state = {};
	write_note_grid_cell(recovered_grid, NoteCandidate{57, 1.00f}, 1.00f, 1.00f);
	prefer_supported_lower_octave_display(recovered_grid, recovered_state, powers,
							      kOtherMinMidi, 52, -1, false);
	const NoteCell &recovered_a = recovered_grid.cells[midi_pitch_class(57)];
	runner.expect(recovered_a.active && recovered_a.midi == 57,
		      "recovered monophonic fundamental: expected A3 to resist raw A2 re-promotion");
	NoteGrid ordinary_grid = {};
	InstrumentState ordinary_state = {};
	write_note_grid_cell(ordinary_grid, NoteCandidate{57, 1.00f}, 1.00f, 1.00f);
	prefer_supported_lower_octave_display(ordinary_grid, ordinary_state, powers,
							      kOtherMinMidi, 52, -1, true);
	const NoteCell &ordinary_a = ordinary_grid.cells[midi_pitch_class(57)];
	runner.expect(ordinary_a.active && ordinary_a.midi == 45,
		      "ordinary monophonic octave support: expected raw A2 promotion to remain available");
}

void check_supported_low_monophonic_other_fundamental(Runner &runner)
{
	RangeResult spectral = {55, 0.265f, 40.0f};
	RangeResult periodic = {43, 0.805f, 62.0f};
	runner.expect(choose_isolated_bass_note(spectral, periodic, kBassMaxMidi).midi == 55,
		      "isolated bass arbitration: expected bounded tuba G3 suboctave alias to retain spectral G3");
	periodic.score = 65.0f;
	runner.expect(choose_isolated_bass_note(spectral, periodic, kBassMaxMidi).midi == 43,
		      "isolated bass arbitration: expected out-of-band tuba periodic score to retain normal periodic G2");
	spectral = {37, 0.24f, 160.0f};
	periodic = {49, 0.51f, 334.0f};
	runner.expect(choose_isolated_bass_note(spectral, periodic,
						  kIsolatedBassPeriodicReplacementMaxMidi).midi == 49,
		      "isolated bass arbitration: expected strong upright octave periodic candidate to replace low spectral lobe");
	periodic.score = 166.0f;
	runner.expect(choose_isolated_bass_note(spectral, periodic,
						  kIsolatedBassPeriodicReplacementMaxMidi).midi == 37,
		      "isolated bass arbitration: expected non-decisive upright octave periodic candidate to stay rejected");
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 58, 0.09f); // A#3 direct brass body
	set_probe_level(powers, 70, 1.00f); // A#4 selected octave
	set_probe_level(powers, 77, 1.10f); // F5 rich fifth
	set_probe_level(powers, 82, 0.55f); // A#5 second octave
	set_probe_level(powers, 86, 0.45f); // C6 upper major third
	set_probe_level(powers, 89, 0.60f); // F6 upper fifth
	runner.expect(supported_named_brass_rich_octave_fundamental("brass track", powers, 70) == 58,
		      "named brass octave recovery: expected bounded rich A#3 ladder");
	runner.expect(supported_named_brass_rich_octave_fundamental("wind track", powers, 70) < 0,
		      "named brass octave recovery: expected non-brass A#4 peak to stay rejected");
	set_probe_level(powers, 77, 0.70f);
	runner.expect(supported_named_brass_rich_octave_fundamental("brass track", powers, 70) < 0,
		      "named brass octave recovery: expected weak A#3 fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 58, 0.080f); // A#3 compact Surprise body
	set_probe_level(powers, 70, 1.00f); // A#4 selected octave
	set_probe_level(powers, 77, 0.55f); // F5 compact fifth
	set_probe_level(powers, 82, 0.24f); // A#5 second octave
	set_probe_level(powers, 86, 0.14f); // C6 upper major third
	set_probe_level(powers, 89, 0.040f); // F6 upper fifth
	runner.expect(supported_named_brass_rich_octave_fundamental("brass track", powers, 70) == 58,
		      "named brass octave recovery: expected bounded compact A#3 ladder");
	set_probe_level(powers, 77, 0.70f);
	runner.expect(supported_named_brass_rich_octave_fundamental("brass track", powers, 70) < 0,
		      "named brass octave recovery: expected over-bright compact A#3 fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 58, 0.047f); // A#3 tiny-ladder bassoon body
	set_probe_level(powers, 70, 1.00f); // A#4 selected octave
	set_probe_level(powers, 77, 0.020f); // F5 quiet fifth
	set_probe_level(powers, 82, 0.024f); // A#5 second octave
	set_probe_level(powers, 86, 0.030f); // C6 upper major third
	set_probe_level(powers, 89, 0.001f); // F6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) == 58,
		      "low monophonic other recovery: expected bounded A#3 bassoon tiny ladder");
	set_probe_level(powers, 77, 0.035f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) != 58,
		      "low monophonic other recovery: expected bright A#3 bassoon fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 67, 0.160f); // G4 direct oboe body
	set_probe_level(powers, 79, 1.00f); // G5 selected octave
	set_probe_level(powers, 86, 0.240f); // D6 fifth
	set_probe_level(powers, 91, 0.10f); // G6 second octave
	set_probe_level(powers, 95, 0.70f); // B6 upper major third
	set_probe_level(powers, 98, 0.015f); // D7 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) == 67,
		      "low monophonic other recovery: expected bounded G4 oboe broad octave stack");
	set_probe_level(powers, 95, 0.80f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) != 67,
		      "low monophonic other recovery: expected over-bright G4 oboe upper third to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 62, 0.295f); // D4 violin partial
	set_probe_level(powers, 74, 1.00f); // D5 selected octave
	set_probe_level(powers, 81, 0.018f); // A5 quiet fifth
	set_probe_level(powers, 86, 0.158f); // D6 second octave
	set_probe_level(powers, 90, 0.009f); // F#6 upper major third
	set_probe_level(powers, 93, 0.018f); // A6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 74) != 62,
		      "low monophonic other recovery: expected bounded D5 violin octave profile not to fabricate D4");
	set_probe_level(powers, 81, 0.030f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 74) == 62,
		      "low monophonic other recovery: expected outside D5 profile to retain regular D4 octave recovery");
	powers.fill(0.0f);
	set_probe_level(powers, 65, 0.192f); // F4 flute partial
	set_probe_level(powers, 77, 1.00f); // F5 selected octave
	set_probe_level(powers, 84, 0.007f); // C6 quiet fifth
	set_probe_level(powers, 89, 0.036f); // F6 second octave
	set_probe_level(powers, 93, 0.006f); // A6 upper major third
	set_probe_level(powers, 96, 0.002f); // C7 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 77) != 65,
		      "low monophonic other recovery: expected bounded F5 flute octave profile not to fabricate F4");
	set_probe_level(powers, 84, 0.020f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 77) == 65,
		      "low monophonic other recovery: expected outside F5 profile to retain regular F4 octave recovery");
	powers.fill(0.0f);
	set_probe_level(powers, 63, 0.036f); // D#4 direct trumpet body
	set_probe_level(powers, 75, 1.00f); // D#5 selected octave
	set_probe_level(powers, 82, 0.38f); // A#5 fifth
	set_probe_level(powers, 87, 0.18f); // D#6 second octave
	set_probe_level(powers, 91, 0.09f); // G6 upper major third
	set_probe_level(powers, 94, 0.009f); // A#6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 75) == 63,
		      "low monophonic other recovery: expected bounded D#4 trumpet weak-body octave stack");
	set_probe_level(powers, 82, 0.42f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 75) != 63,
		      "low monophonic other recovery: expected over-bright D#4 trumpet fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 58, 0.024f); // A#3 direct trumpet body
	set_probe_level(powers, 70, 1.00f); // A#4 selected octave
	set_probe_level(powers, 77, 0.332f); // F5 fifth
	set_probe_level(powers, 82, 0.082f); // A#5 second octave
	set_probe_level(powers, 86, 0.111f); // D6 upper major third
	set_probe_level(powers, 89, 0.004f); // F6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) == 58,
		      "low monophonic other recovery: expected bounded A#3 trumpet tiny-body octave stack");
	set_probe_level(powers, 86, 0.125f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) != 58,
		      "low monophonic other recovery: expected bright A#3 trumpet upper third to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 62, 0.218f); // D4 direct viola body
	set_probe_level(powers, 74, 0.100f); // D5 octave
	set_probe_level(powers, 81, 0.122f); // A5 fifth
	set_probe_level(powers, 86, 1.00f); // D6 selected second octave
	set_probe_level(powers, 90, 0.049f); // F#6 upper major third
	set_probe_level(powers, 93, 0.171f); // A6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 86) == 62,
		      "low monophonic other recovery: expected bounded D4 viola compact second-octave stack");
	set_probe_level(powers, 81, 0.14f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 86) != 62,
		      "low monophonic other recovery: expected bright D4 viola fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 21, 1.00f); // A0 leakage, outside monophonic Other range
	set_probe_level(powers, 64, 0.62f); // E4 musical peak
	const NoteCandidateList monophonic_range_candidates =
		note_peak_candidates(powers, kMonophonicOtherMinMidi, kOtherMaxMidi, 1);
	runner.expect(!monophonic_range_candidates.empty() && monophonic_range_candidates.front().midi == 64,
	      "low monophonic other recovery: expected A0 leakage excluded before peak selection");
	powers.fill(0.0f);
	set_probe_level(powers, 50, 0.112f); // D3 direct bassoon body
	set_probe_level(powers, 62, 0.300f); // D4 octave
	set_probe_level(powers, 69, 1.00f); // A4 selected fifth
	set_probe_level(powers, 74, 0.41f); // D5 second octave
	set_probe_level(powers, 78, 0.045f); // F#5 upper major third
	set_probe_level(powers, 81, 0.037f); // A5 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) == 50,
		      "low monophonic other recovery: expected bounded D3 bassoon fifth stack");
	set_probe_level(powers, 62, 0.295f); // D4 just below the generic octave floor
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) == 50,
		      "low monophonic other recovery: expected bounded D3 bassoon boundary octave stack");
	set_probe_level(powers, 62, 0.288f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) != 50,
		      "low monophonic other recovery: expected sub-boundary D3 octave to stay rejected");
	set_probe_level(powers, 62, 0.300f);
	set_probe_level(powers, 78, 0.060f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) != 50,
		      "low monophonic other recovery: expected bright D3 bassoon upper third to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 52, 0.057f); // E3 direct bassoon body
	set_probe_level(powers, 64, 0.181f); // E4 faint octave
	set_probe_level(powers, 71, 1.00f); // B4 selected fifth
	set_probe_level(powers, 76, 0.10f); // E5 second octave
	set_probe_level(powers, 80, 0.013f); // G#5 upper major third
	set_probe_level(powers, 83, 0.014f); // B5 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 71) == 52,
		      "low monophonic other recovery: expected bounded E3 bassoon suppressed-octave fifth stack");
	set_probe_level(powers, 80, 0.017f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 71) != 52,
		      "low monophonic other recovery: expected bright E3 bassoon upper third to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 50, 0.300f); // D3 direct trombone body
	set_probe_level(powers, 62, 0.270f); // D4 octave below generic floor
	set_probe_level(powers, 69, 1.00f);  // A4 selected fifth
	set_probe_level(powers, 74, 0.65f);  // D5 second octave
	set_probe_level(powers, 78, 0.70f);  // F#5 upper major third
	set_probe_level(powers, 81, 0.66f);  // A5 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) == 50,
		      "low monophonic other recovery: expected bounded D3 trombone rich fifth stack");
	set_probe_level(powers, 62, 0.249f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) != 50,
		      "low monophonic other recovery: expected sub-boundary D3 trombone octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 46, 0.142f); // A#2 direct trombone body
	set_probe_level(powers, 58, 0.038f); // A#3 faint octave
	set_probe_level(powers, 65, 0.210f); // F4 fifth
	set_probe_level(powers, 70, 1.00f);  // A#4 selected second octave
	set_probe_level(powers, 74, 0.52f);  // D5 upper major third
	set_probe_level(powers, 77, 0.36f);  // F5 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) == 46,
		      "low monophonic other recovery: expected bounded A#2 trombone second-octave stack");
	set_probe_level(powers, 46, 0.134f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) != 46,
		      "low monophonic other recovery: expected sub-boundary A#2 trombone body to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 58, 0.088f); // A#3 direct Arioso trumpet body
	set_probe_level(powers, 70, 0.280f); // A#4 octave
	set_probe_level(powers, 77, 1.00f);  // F5 selected fifth
	set_probe_level(powers, 82, 0.89f);  // A#5 second octave
	set_probe_level(powers, 86, 0.29f);  // D6 upper major third
	set_probe_level(powers, 89, 0.42f);  // F6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 77) == 58,
		      "low monophonic other recovery: expected bounded A#3 Arioso trumpet fifth ladder");
	set_probe_level(powers, 89, 0.50f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 77) != 58,
		      "low monophonic other recovery: expected over-bright A#3 Arioso upper fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 58, 0.35f); // A#3 clarinet body
	set_probe_level(powers, 70, 0.05f); // A#4 weak octave
	set_probe_level(powers, 77, 1.00f); // F5 selected fifth
	set_probe_level(powers, 82, 0.06f); // A#5 second octave
	set_probe_level(powers, 86, 0.25f); // C6 upper major third
	set_probe_level(powers, 89, 0.40f); // F6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 77) == 58,
		      "low monophonic other recovery: expected bounded A#3 clarinet fifth stack");
	set_probe_level(powers, 70, 0.08f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 77) != 58,
		      "low monophonic other recovery: expected bright A#3 clarinet octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 59, 0.095f); // B3 direct trombone body
	set_probe_level(powers, 71, 1.00f); // B4 selected octave
	set_probe_level(powers, 78, 0.60f); // F#5 broad fifth
	set_probe_level(powers, 83, 0.20f); // B5 second octave
	set_probe_level(powers, 87, 0.040f); // D#6 upper major third
	set_probe_level(powers, 90, 0.060f); // F#6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 71) == 59,
		      "low monophonic other recovery: expected bounded B3 trombone octave stack");
	set_probe_level(powers, 78, 0.75f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 71) != 59,
		      "low monophonic other recovery: expected over-bright B3 trombone fifth to stay rejected");
	powers.fill(0.0f);
	powers[static_cast<std::size_t>(50 - kFirstMidi)] = 0.155f; // D3 fundamental
	powers[static_cast<std::size_t>(62 - kFirstMidi)] = 0.77f;  // D4 octave
	powers[static_cast<std::size_t>(69 - kFirstMidi)] = 1.0f;   // A4 fifth / selected peak
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) == 50,
		      "low monophonic other recovery: expected D3 from octave/fifth pair");
	runner.expect(supported_low_monophonic_other_fundamental(powers, 62) == 50,
		      "low monophonic other recovery: expected D3 when octave is the selected peak");
	powers[static_cast<std::size_t>(62 - kFirstMidi)] = 0.04f;
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) < 0,
		      "low monophonic other recovery: expected weak octave pair to stay rejected");
	powers.fill(0.0f);
	powers[static_cast<std::size_t>(55 - kFirstMidi)] = 0.20f; // G3 fundamental
	powers[static_cast<std::size_t>(67 - kFirstMidi)] = 0.55f; // G4 octave
	powers[static_cast<std::size_t>(74 - kFirstMidi)] = 0.24f; // D5 fifth
	powers[static_cast<std::size_t>(79 - kFirstMidi)] = 1.00f; // G5 selected octave
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) == 55,
		      "low monophonic other recovery: expected G3 from second-octave stack");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.22f); // G3 fundamental
	set_probe_level(powers, 74, 0.24f); // D5 fifth
	set_probe_level(powers, 83, 1.00f); // B5 fifth partial / selected peak
	runner.expect(supported_low_monophonic_other_fundamental(powers, 83) == 55,
		      "low monophonic other recovery: expected G3 from sparse fifth-partial stack");
	set_probe_level(powers, 74, 0.15f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 83) < 0,
		      "low monophonic other recovery: expected unsupported sparse fifth partial to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 67, 0.16f); // G4 direct fundamental
	set_probe_level(powers, 79, 1.00f); // G5 selected octave
	set_probe_level(powers, 86, 0.10f); // D6 weak fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) == 67,
		      "low monophonic other recovery: expected G4 from bounded octave-only wind profile");
	set_probe_level(powers, 67, 0.12f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) < 0,
		      "low monophonic other recovery: expected weak G4 octave body to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 67, 0.07f); // G4 weak upper-wind body
	set_probe_level(powers, 79, 1.00f); // G5 selected octave
	set_probe_level(powers, 86, 0.20f); // D6 bounded fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) == 67,
		      "low monophonic other recovery: expected bounded weak G4 wind fifth stack");
	set_probe_level(powers, 86, 0.25f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) != 67,
		      "low monophonic other recovery: expected over-rich G4 fifth stack to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 67, 0.045f); // G4 sparse cor-anglais body
	set_probe_level(powers, 79, 1.00f);  // G5 selected octave
	set_probe_level(powers, 86, 0.16f);  // D6 compact fifth
	set_probe_level(powers, 91, 0.01f);  // G6 quiet second octave
	set_probe_level(powers, 95, 0.008f); // B6 quiet upper major third
	set_probe_level(powers, 98, 0.006f); // D7 quiet upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) == 67,
		      "low monophonic other recovery: expected bounded sparse G4 cor-anglais octave stack");
	set_probe_level(powers, 91, 0.021f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) != 67,
		      "low monophonic other recovery: expected bright sparse G4 second octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 67, 0.04f);  // G4 direct cor-anglais body
	set_probe_level(powers, 79, 1.00f);  // G5 selected octave
	set_probe_level(powers, 86, 0.22f);  // D6 rich measured fifth
	set_probe_level(powers, 91, 0.01f);  // G6 quiet second octave
	set_probe_level(powers, 95, 0.01f);  // B6 restrained upper major third
	set_probe_level(powers, 98, 0.01f);  // D7 restrained upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) == 67,
		      "low monophonic other recovery: expected bounded mezzo-piano G4 cor-anglais octave stack");
	set_probe_level(powers, 86, 0.27f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) != 67,
		      "low monophonic other recovery: expected over-rich mezzo-piano G4 fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 71, 0.015f); // B4 ultraweak cor-anglais body
	set_probe_level(powers, 83, 1.00f);  // B5 selected octave
	set_probe_level(powers, 90, 0.035f); // F#6 narrow fifth
	set_probe_level(powers, 95, 0.028f); // B6 bounded second octave
	set_probe_level(powers, 99, 0.001f); // D#7 almost absent upper major third
	set_probe_level(powers, 102, 0.001f); // F#7 almost absent upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 83) == 71,
		      "low monophonic other recovery: expected bounded ultraweak B4 cor-anglais octave stack");
	set_probe_level(powers, 95, 0.031f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 83) != 71,
		      "low monophonic other recovery: expected bright B4 second octave to stay rejected");
	set_probe_level(powers, 95, 0.028f);
	set_probe_level(powers, 99, 0.003f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 83) != 71,
		      "low monophonic other recovery: expected bright B4 upper ladder to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 34, 0.16f); // A#1 direct low-bassoon body
	set_probe_level(powers, 46, 1.00f); // A#2 selected octave
	set_probe_level(powers, 53, 0.72f); // F3 fifth
	set_probe_level(powers, 58, 0.94f); // A#3 second octave
	set_probe_level(powers, 62, 0.58f); // D4 upper major third
	runner.expect(supported_low_monophonic_other_fundamental(powers, 46) == 34,
		      "low monophonic other recovery: expected bounded A#1 bassoon harmonic ladder");
	set_probe_level(powers, 62, 0.49f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 46) != 34,
		      "low monophonic other recovery: expected incomplete A#1 ladder to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.09f); // G3 weak cor-anglais root
	set_probe_level(powers, 67, 0.07f); // G4 almost absent octave
	set_probe_level(powers, 74, 0.33f); // D5 substantial fifth
	set_probe_level(powers, 83, 1.00f); // B5 selected upper major third
	runner.expect(supported_low_monophonic_other_fundamental(powers, 83) == 55,
		      "low monophonic other recovery: expected bounded weak G3 rich-third wind stack");
	set_probe_level(powers, 67, 0.11f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 83) != 55,
		      "low monophonic other recovery: expected visible G3 octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 60, 0.09f); // C4 trombone body
	set_probe_level(powers, 67, 1.00f); // G4 selected third harmonic
	set_probe_level(powers, 72, 0.42f); // C5 octave
	set_probe_level(powers, 79, 0.30f); // G5 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) == 60,
		      "low monophonic other recovery: expected bounded C4 trombone third harmonic to outrank C3 alias");
	set_probe_level(powers, 72, 0.53f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) != 60,
		      "low monophonic other recovery: expected over-bright C4 octave to stay outside trombone bridge");
	powers.fill(0.0f);
	set_probe_level(powers, 60, 0.20f); // C4 rich trombone body
	set_probe_level(powers, 67, 1.00f); // G4 selected third harmonic
	set_probe_level(powers, 72, 0.37f); // C5 octave
	set_probe_level(powers, 79, 0.45f); // G5 rich upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) == 60,
		      "low monophonic other recovery: expected rich C4 trombone third harmonic to outrank C3 alias");
	set_probe_level(powers, 60, 0.28f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) != 60,
		      "low monophonic other recovery: expected over-strong C4 body to stay outside trombone bridge");
	powers.fill(0.0f);
	set_probe_level(powers, 57, 0.04f); // A3 weak bassoon body
	set_probe_level(powers, 69, 1.00f); // A4 selected octave
	set_probe_level(powers, 76, 0.38f); // E5 fifth
	set_probe_level(powers, 81, 0.14f); // A5 second octave
	set_probe_level(powers, 85, 0.03f); // C#6 upper major third
	set_probe_level(powers, 88, 0.03f); // E6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) == 57,
		      "low monophonic other recovery: expected bounded weak A3 bassoon stack");
	set_probe_level(powers, 81, 0.17f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) != 57,
		      "low monophonic other recovery: expected over-bright A3 second octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 57, 0.04f); // A3 sparse bassoon body
	set_probe_level(powers, 69, 1.00f); // A4 selected octave
	set_probe_level(powers, 76, 0.21f); // E5 sparse fifth
	set_probe_level(powers, 81, 0.24f); // A5 sparse second octave
	set_probe_level(powers, 85, 0.03f); // C#6 quiet upper major third
	set_probe_level(powers, 88, 0.02f); // E6 quiet upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) == 57,
		      "low monophonic other recovery: expected bounded sparse A3 bassoon stack");
	set_probe_level(powers, 76, 0.25f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) != 57,
		      "low monophonic other recovery: expected gap between A3 bassoon stack bands to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 57, 0.04f);  // A3 measured bassoon body
	set_probe_level(powers, 69, 1.00f);  // A4 selected octave
	set_probe_level(powers, 76, 0.40f);  // E5 breath-supported fifth
	set_probe_level(powers, 81, 0.145f); // A5 compact second octave
	set_probe_level(powers, 85, 0.06f);  // C#6 restrained upper major third
	set_probe_level(powers, 88, 0.05f);  // E6 restrained upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) == 57,
		      "low monophonic other recovery: expected bounded A3 bassoon breath ladder");
	set_probe_level(powers, 76, 0.48f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) != 57,
		      "low monophonic other recovery: expected over-rich A3 bassoon fifth to stay rejected");
	set_probe_level(powers, 76, 0.40f);
	set_probe_level(powers, 85, 0.08f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) != 57,
		      "low monophonic other recovery: expected bright A3 bassoon upper third to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 54, 0.11f); // F#3 boundary bassoon body
	set_probe_level(powers, 66, 1.00f); // F#4 selected octave
	set_probe_level(powers, 73, 0.39f); // C#5 fifth
	set_probe_level(powers, 78, 0.05f); // F#5 quiet second octave
	set_probe_level(powers, 82, 0.09f); // A#5 upper major third
	set_probe_level(powers, 85, 0.04f); // C#6 quiet upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 66) == 54,
		      "low monophonic other recovery: expected bounded F#3 bassoon boundary stack");
	set_probe_level(powers, 78, 0.09f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 66) != 54,
		      "low monophonic other recovery: expected bright F#3 second octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 54, 0.10f); // F#3 bright-third bassoon body
	set_probe_level(powers, 66, 1.00f); // F#4 selected octave
	set_probe_level(powers, 73, 0.37f); // C#5 fifth
	set_probe_level(powers, 78, 0.04f); // F#5 selected second octave
	set_probe_level(powers, 82, 0.20f); // A#5 bright upper major third
	set_probe_level(powers, 85, 0.07f); // C#6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 66) == 54,
		      "low monophonic other recovery: expected bounded bright-third F#3 bassoon stack");
	set_probe_level(powers, 85, 0.11f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 66) != 54,
		      "low monophonic other recovery: expected over-bright F#3 upper fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 69, 0.10f); // A4 sparse bassoon body
	set_probe_level(powers, 81, 1.00f); // A5 selected octave
	set_probe_level(powers, 88, 0.08f); // E6 small fifth
	set_probe_level(powers, 93, 0.01f); // A6 nearly absent second octave
	set_probe_level(powers, 97, 0.003f); // C#7 quiet upper major third
	set_probe_level(powers, 100, 0.001f); // E7 quiet upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 81) == 69,
		      "low monophonic other recovery: expected bounded sparse A4 bassoon octave stack");
	set_probe_level(powers, 93, 0.012f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 81) != 69,
		      "low monophonic other recovery: expected bright A4 second octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 59, 0.18f); // B3 compact bassoon body
	set_probe_level(powers, 71, 1.00f); // B4 selected octave
	set_probe_level(powers, 78, 0.19f); // F#5 compact fifth
	set_probe_level(powers, 83, 0.10f); // B5 compact second octave
	set_probe_level(powers, 87, 0.04f); // D#6 quiet upper major third
	set_probe_level(powers, 90, 0.01f); // F#6 quiet upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 71) == 59,
		      "low monophonic other recovery: expected bounded compact B3 bassoon octave stack");
	set_probe_level(powers, 78, 0.23f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 71) != 59,
		      "low monophonic other recovery: expected over-bright B3 fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.16f); // G3 boundary bassoon body
	set_probe_level(powers, 67, 1.00f); // G4 selected octave
	set_probe_level(powers, 74, 0.28f); // D5 boundary fifth
	set_probe_level(powers, 79, 0.03f); // G5 compact second octave
	set_probe_level(powers, 83, 0.22f); // B5 upper major third
	set_probe_level(powers, 86, 0.07f); // D6 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) == 55,
		      "low monophonic other recovery: expected bounded G3 bassoon boundary stack");
	set_probe_level(powers, 86, 0.09f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) != 55,
		      "low monophonic other recovery: expected bright G3 upper fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.085f); // G3 quiet violin body
	set_probe_level(powers, 67, 0.80f);  // G4 substantial octave
	set_probe_level(powers, 74, 1.00f);  // D5 selected fifth
	set_probe_level(powers, 79, 0.25f);  // G5 second octave
	set_probe_level(powers, 83, 0.34f);  // B5 upper major third
	set_probe_level(powers, 86, 0.50f);  // D6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 74) == 55,
		      "low monophonic other recovery: expected bounded quiet G3 violin fifth stack");
	set_probe_level(powers, 86, 0.57f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 74) != 55,
		      "low monophonic other recovery: expected over-rich G3 violin fifth stack to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.025f); // G3 ultra-weak violin body
	set_probe_level(powers, 67, 1.00f); // G4 selected octave
	set_probe_level(powers, 74, 0.52f); // D5 bounded fifth
	set_probe_level(powers, 79, 0.13f); // G5 compact second octave
	set_probe_level(powers, 83, 0.50f); // B5 upper major third
	set_probe_level(powers, 86, 0.10f); // D6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) == 55,
		      "low monophonic other recovery: expected bounded ultra-weak G3 violin octave stack");
	set_probe_level(powers, 86, 0.14f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) != 55,
		      "low monophonic other recovery: expected bright G3 ultra-weak upper fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.024f); // G3 forte violin body
	set_probe_level(powers, 67, 1.00f); // G4 selected octave
	set_probe_level(powers, 74, 0.68f); // D5 strong fifth
	set_probe_level(powers, 79, 0.21f); // G5 second octave
	set_probe_level(powers, 83, 0.40f); // B5 upper major third
	set_probe_level(powers, 86, 0.18f); // D6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) == 55,
		      "low monophonic other recovery: expected bounded forte G3 violin fifth ladder");
	set_probe_level(powers, 83, 0.44f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) != 55,
		      "low monophonic other recovery: expected bright forte G3 upper third to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.025f); // G3 even forte violin body
	set_probe_level(powers, 67, 1.00f); // G4 selected octave
	set_probe_level(powers, 74, 0.62f); // D5 even fifth
	set_probe_level(powers, 79, 0.13f); // G5 compact second octave
	set_probe_level(powers, 83, 0.43f); // B5 bounded upper major third
	set_probe_level(powers, 86, 0.07f); // D6 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) == 55,
		      "low monophonic other recovery: expected bounded even forte G3 violin ladder");
	set_probe_level(powers, 79, 0.17f);
	set_probe_level(powers, 83, 0.44f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) != 55,
		      "low monophonic other recovery: expected out-of-range even forte G3 ladder to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.024f); // G3 mezzo-forte violin body
	set_probe_level(powers, 67, 1.00f); // G4 selected octave
	set_probe_level(powers, 74, 0.55f); // D5 bounded fifth
	set_probe_level(powers, 79, 0.13f); // G5 compact second octave
	set_probe_level(powers, 83, 0.24f); // B5 low upper major third
	set_probe_level(powers, 86, 0.06f); // D6 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) == 55,
		      "low monophonic other recovery: expected bounded mezzo-forte G3 violin ladder");
	set_probe_level(powers, 79, 0.19f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) != 55,
		      "low monophonic other recovery: expected bright mezzo-forte G3 second octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.038f); // G3 fortissimo violin body
	set_probe_level(powers, 67, 1.00f); // G4 selected octave
	set_probe_level(powers, 74, 0.68f); // D5 rich fifth
	set_probe_level(powers, 79, 0.18f); // G5 compact second octave
	set_probe_level(powers, 83, 0.56f); // B5 rich upper major third
	set_probe_level(powers, 86, 0.12f); // D6 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) == 55,
		      "low monophonic other recovery: expected bounded fortissimo G3 violin ladder");
	set_probe_level(powers, 83, 0.71f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) != 55,
		      "low monophonic other recovery: expected over-rich fortissimo G3 upper third to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 58, 0.09f);  // A#3 sparse violin body
	set_probe_level(powers, 70, 1.00f);  // A#4 selected octave
	set_probe_level(powers, 77, 0.04f);  // F5 small fifth
	set_probe_level(powers, 82, 0.18f);  // A#5 second octave
	set_probe_level(powers, 86, 0.05f);  // C6 upper major third
	set_probe_level(powers, 89, 0.007f); // F6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) == 58,
		      "low monophonic other recovery: expected bounded sparse A#3 violin octave stack");
	set_probe_level(powers, 89, 0.012f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) != 58,
		      "low monophonic other recovery: expected over-bright A#3 violin upper fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 70, 0.11f);  // A#4 oboe body
	set_probe_level(powers, 82, 0.15f);  // A#5 modest octave
	set_probe_level(powers, 89, 1.00f);  // F6 selected fifth
	set_probe_level(powers, 94, 0.055f); // A#6 compact second octave
	set_probe_level(powers, 98, 0.008f); // C7 upper major third
	set_probe_level(powers, 101, 0.004f); // F7 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 89) == 70,
		      "low monophonic other recovery: expected bounded sparse A#4 oboe fifth stack");
	set_probe_level(powers, 98, 0.013f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 89) != 70,
		      "low monophonic other recovery: expected bright A#4 oboe upper third to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 58, 0.09f); // A#3 trumpet body
	set_probe_level(powers, 70, 1.00f); // A#4 selected octave
	set_probe_level(powers, 77, 0.14f); // F5 fifth
	set_probe_level(powers, 82, 0.50f); // A#5 second octave
	set_probe_level(powers, 86, 0.06f); // C6 upper major third
	set_probe_level(powers, 89, 0.33f); // F6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) == 58,
		      "low monophonic other recovery: expected bounded A#3 trumpet octave ladder");
	set_probe_level(powers, 58, 0.07f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) != 58,
		      "low monophonic other recovery: expected weak A#3 trumpet body to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 58, 0.07f); // A#3 mezzo-forte violin body
	set_probe_level(powers, 70, 1.00f); // A#4 selected octave
	set_probe_level(powers, 77, 0.018f); // F5 sparse fifth
	set_probe_level(powers, 82, 0.17f); // A#5 compact second octave
	set_probe_level(powers, 86, 0.04f); // C6 restrained upper major third
	set_probe_level(powers, 89, 0.01f); // F6 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) == 58,
		      "low monophonic other recovery: expected bounded mezzo-forte A#3 violin octave stack");
	set_probe_level(powers, 77, 0.031f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 70) != 58,
		      "low monophonic other recovery: expected bright A#3 violin fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 59, 0.085f); // B3 quiet trumpet body
	set_probe_level(powers, 71, 1.00f);  // B4 selected octave
	set_probe_level(powers, 78, 0.18f);  // F#5 compact fifth
	set_probe_level(powers, 83, 0.28f);  // B5 compact second octave
	set_probe_level(powers, 87, 0.18f);  // D#6 bounded upper major third
	set_probe_level(powers, 90, 0.22f);  // F#6 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 71) == 59,
		      "low monophonic other recovery: expected bounded forte B3 trumpet octave ladder");
	set_probe_level(powers, 83, 0.34f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 71) != 59,
		      "low monophonic other recovery: expected bright B3 trumpet second octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 56, 0.05f); // G#3 quiet violin body
	set_probe_level(powers, 68, 1.00f); // G#4 selected octave
	set_probe_level(powers, 75, 0.23f); // D#5 fifth
	set_probe_level(powers, 80, 0.17f); // G#5 second octave
	set_probe_level(powers, 84, 0.36f); // B5 upper major third
	set_probe_level(powers, 87, 0.06f); // D#6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 68) == 56,
		      "low monophonic other recovery: expected bounded rich G#3 violin octave stack");
	set_probe_level(powers, 87, 0.10f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 68) != 56,
		      "low monophonic other recovery: expected bright G#3 violin upper fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 56, 0.068f); // G#3 compact violin body
	set_probe_level(powers, 68, 1.00f); // G#4 selected octave
	set_probe_level(powers, 75, 0.24f); // D#5 fifth
	set_probe_level(powers, 80, 0.25f); // G#5 compact second octave
	set_probe_level(powers, 84, 0.34f); // B5 rich upper major third
	set_probe_level(powers, 87, 0.06f); // D#6 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 68) == 56,
		      "low monophonic other recovery: expected compact G#3 violin upper ladder");
	set_probe_level(powers, 56, 0.071f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 68) != 56,
		      "low monophonic other recovery: expected strong G#3 body to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 53, 0.10f); // F3 viola body
	set_probe_level(powers, 65, 1.00f); // F4 selected octave
	set_probe_level(powers, 72, 0.15f); // C5 faint fifth
	set_probe_level(powers, 77, 0.10f); // F5 second octave
	set_probe_level(powers, 81, 0.02f); // A5 upper major third
	set_probe_level(powers, 84, 0.03f); // C6 upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 65) == 53,
		      "low monophonic other recovery: expected bounded F3 viola octave stack");
	set_probe_level(powers, 72, 0.22f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 65) != 53,
		      "low monophonic other recovery: expected bright F3 viola fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 53, 0.10f); // F3 sustained forte viola body
	set_probe_level(powers, 65, 1.00f); // F4 selected octave
	set_probe_level(powers, 72, 0.20f); // C5 full fifth
	set_probe_level(powers, 77, 0.32f); // F5 full second octave
	set_probe_level(powers, 81, 0.05f); // A5 bounded upper major third
	set_probe_level(powers, 84, 0.05f); // C6 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 65) == 53,
		      "low monophonic other recovery: expected bounded full F3 viola octave stack");
	set_probe_level(powers, 77, 0.36f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 65) != 53,
		      "low monophonic other recovery: expected over-bright F3 viola upper octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 57, 0.08f); // A3 compact violin body
	set_probe_level(powers, 69, 1.00f); // A4 selected octave
	set_probe_level(powers, 76, 0.15f); // E5 restrained fifth
	set_probe_level(powers, 81, 0.20f); // A5 compact second octave
	set_probe_level(powers, 85, 0.10f); // C#6 bounded upper major third
	set_probe_level(powers, 88, 0.05f); // E6 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) == 57,
		      "low monophonic other recovery: expected bounded compact A3 violin octave stack");
	set_probe_level(powers, 76, 0.25f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 69) != 57,
		      "low monophonic other recovery: expected rich A3 violin fifth to stay rejected");
	set_probe_level(powers, 55, 0.14f); // G3 direct fundamental
	set_probe_level(powers, 67, 1.00f); // G4 selected octave
	set_probe_level(powers, 74, 0.10f); // D5 weak fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) == 55,
		      "low monophonic other recovery: expected bounded G3 octave-only wind profile");
	set_probe_level(powers, 55, 0.12f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 67) != 55,
		      "low monophonic other recovery: expected weak G3 octave-only body to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 55, 0.09f); // G3 direct fundamental
	set_probe_level(powers, 67, 0.18f); // G4 direct lower octave
	set_probe_level(powers, 74, 0.22f); // D5 direct fifth
	set_probe_level(powers, 79, 1.00f); // G5 selected second octave
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) == 55,
		      "low monophonic other recovery: expected G3 from bounded second-octave wind stack");
	set_probe_level(powers, 55, 0.08f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 79) != 55,
		      "low monophonic other recovery: expected weak G3 second-octave root to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 65, 0.16f); // F4 direct oboe body
	set_probe_level(powers, 77, 0.13f); // F5 restrained octave
	set_probe_level(powers, 84, 0.29f); // C6 compact fifth
	set_probe_level(powers, 89, 1.00f); // F6 selected second octave
	runner.expect(supported_low_monophonic_other_fundamental(powers, 89) == 65,
		      "low monophonic other recovery: expected bounded direct F4 oboe second-octave stack");
	set_probe_level(powers, 84, 0.32f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 89) != 65,
		      "low monophonic other recovery: expected over-bright F4 oboe fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 77, 0.13f);  // F5 direct oboe body
	set_probe_level(powers, 89, 1.00f);  // F6 selected octave
	set_probe_level(powers, 96, 0.011f); // C6 restrained fifth
	set_probe_level(powers, 101, 0.05f); // F7 compact second octave
	set_probe_level(powers, 105, 0.001f); // A7 quiet upper major third
	set_probe_level(powers, 108, 0.02f); // C8 bounded upper fifth
	runner.expect(supported_low_monophonic_other_fundamental(powers, 89) == 77,
		      "low monophonic other recovery: expected bounded direct F5 oboe octave stack");
	set_probe_level(powers, 108, 0.032f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 89) != 77,
		      "low monophonic other recovery: expected over-bright F5 oboe upper fifth to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 29, 0.052f); // F1 faint tuba body
	set_probe_level(powers, 41, 0.465f); // F2 compact direct octave
	set_probe_level(powers, 53, 1.00f); // F3 selected second octave
	runner.expect(supported_low_monophonic_other_fundamental(powers, 53) == 29,
		      "low monophonic other recovery: expected bounded F1 tuba second-octave stack");
	set_probe_level(powers, 29, 0.056f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 53) != 29,
		      "low monophonic other recovery: expected over-body F1 second-octave stack to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 40, 0.172f); // E2 direct low-brass body
	set_probe_level(powers, 52, 0.295f); // E3 octave, narrowly below the general floor
	set_probe_level(powers, 59, 1.00f);  // B3 selected fifth partial
	runner.expect(supported_low_monophonic_other_fundamental(powers, 59) == 40,
		      "low monophonic other recovery: expected bounded E2 brass fifth stack");
	set_probe_level(powers, 52, 0.289f);
	runner.expect(supported_low_monophonic_other_fundamental(powers, 59) != 40,
		      "low monophonic other recovery: expected sub-boundary E2 brass octave to stay rejected");
	powers.fill(0.0f);
	set_probe_level(powers, 72, 0.22f); // C5 lies above the bounded recovery range
	set_probe_level(powers, 84, 1.00f); // C6 selected octave
	runner.expect(supported_low_monophonic_other_fundamental(powers, 84) < 0,
		      "low monophonic other recovery: expected C5 octave-only profile to stay out of range");
}

void check_direct_upper_other_octave_primary(Runner &runner)
{
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 51, 1.00f); // D#3 harmonic-score primary
	set_probe_level(powers, 63, 0.60f); // D#4 direct body
	NoteGrid recovered = {};
	write_note_grid_cell(recovered, NoteCandidate{51, 1.00f}, 1.00f, 1.00f);
	InstrumentState recovered_state = {};
	prefer_direct_upper_other_octave_primary(recovered, recovered_state, powers, -1);
	runner.expect(recovered.cells[midi_pitch_class(63)].midi == 63,
		      "direct upper other octave: expected substantial D#4 body to replace D#3 alias");

	set_probe_level(powers, 63, 0.29f);
	NoteGrid guarded = {};
	write_note_grid_cell(guarded, NoteCandidate{51, 1.00f}, 1.00f, 1.00f);
	InstrumentState guarded_state = {};
	prefer_direct_upper_other_octave_primary(guarded, guarded_state, powers, -1);
	runner.expect(guarded.cells[midi_pitch_class(51)].midi == 51,
		      "direct upper other octave: expected weak D#4 harmonic to stay unpromoted");

	powers.fill(0.0f);
	set_probe_level(powers, 43, 1.00f); // G2 selected low alias
	set_probe_level(powers, 55, 0.80f); // G3 direct muted-brass body
	NoteGrid low_recovered = {};
	write_note_grid_cell(low_recovered, NoteCandidate{43, 1.00f}, 1.00f, 1.00f);
	InstrumentState low_recovered_state = {};
	prefer_direct_upper_other_octave_primary(low_recovered, low_recovered_state, powers, -1);
	runner.expect(low_recovered.cells[midi_pitch_class(55)].midi == 55,
		      "direct upper other octave: expected strong G3 body to replace G2 low alias");

	set_probe_level(powers, 55, 0.69f);
	NoteGrid low_guarded = {};
	write_note_grid_cell(low_guarded, NoteCandidate{43, 1.00f}, 1.00f, 1.00f);
	InstrumentState low_guarded_state = {};
	prefer_direct_upper_other_octave_primary(low_guarded, low_guarded_state, powers, -1);
	runner.expect(low_guarded.cells[midi_pitch_class(43)].midi == 43,
		      "direct upper other octave: expected weak low upper octave to stay unpromoted");
}

void check_crowded_guitar_prune_modes(Runner &runner)
{
	static constexpr const char *kCrowdedLabel = "Csus2=Gsus4=C=Cm=Cmaj7=Cpow=Caug";

	ChordResult isolated = make_crowded_chord(kCrowdedLabel);
	prune_crowded_guitar_chord_label(isolated, false);
	runner.expect(chord_label_has_exact_component(isolated.label, "Csus2"),
		      std::string("isolated crowded guitar prune: expected primary, got `") + isolated.label +
			      "`");
	runner.expect(chord_label_has_exact_component(isolated.label, "Gsus4"),
		      std::string("isolated crowded guitar prune: expected equivalent sus alias, got `") +
			      isolated.label + "`");
	runner.expect(chord_label_has_exact_component(isolated.label, "Cpow"),
		      std::string("isolated crowded guitar prune: expected no-third alias, got `") +
			      isolated.label + "`");
	runner.expect(chord_label_has_exact_component(isolated.label, "Caug"),
		      std::string("isolated crowded guitar prune: expected same-root altered alias, got `") +
			      isolated.label + "`");

	ChordResult mixed = make_crowded_chord(kCrowdedLabel);
	prune_crowded_guitar_chord_label(mixed, true);
	runner.expect(std::strcmp(mixed.label, "Csus2=Gsus4=C=Cm") == 0,
		      std::string("mixed crowded guitar prune: expected strict primary/equivalent/plain label, got `") +
			      mixed.label + "`");
	runner.expect(chord_label_component_count(mixed.label) < chord_label_component_count(isolated.label),
		      std::string("mixed crowded guitar prune: expected fewer components than isolated, got mixed `") +
			      mixed.label + "` isolated `" + isolated.label + "`");
	runner.expect(!chord_label_has_exact_component(mixed.label, "Cpow"),
		      std::string("mixed crowded guitar prune: expected no-third alias pruned, got `") +
			      mixed.label + "`");
	runner.expect(!chord_label_has_exact_component(mixed.label, "Caug"),
		      std::string("mixed crowded guitar prune: expected altered alias pruned, got `") +
			      mixed.label + "`");
	runner.expect(!chord_label_has_exact_component(mixed.label, "Cmaj7"),
		      std::string("mixed crowded guitar prune: expected extension alias pruned, got `") +
			      mixed.label + "`");

	ChordResult medium_mixed = make_crowded_chord("A=A7=Amaj7=Am");
	prune_crowded_guitar_chord_label(medium_mixed, true);
	runner.expect(std::strcmp(medium_mixed.label, "A=Am") == 0,
		      std::string("mixed medium guitar prune: expected plain major/minor aliases only, got `") +
			      medium_mixed.label + "`");

	InstrumentState displayed = {};
	std::snprintf(displayed.label, sizeof(displayed.label),
		      "C=Cmaj7=C7=C6=C13=Csus4=Gsus4=Em");
	NoteGrid display_grid = {};
	set_pitch(display_grid, 0, 0.92f);
	set_pitch(display_grid, 4, 0.81f);
	set_pitch(display_grid, 7, 0.76f);
	set_pitch(display_grid, 10, 0.70f);
	NoteGrid analysis_grid = display_grid;
	prune_crowded_guitar_display_label(displayed, display_grid, analysis_grid);
	runner.expect(std::strcmp(displayed.label, "C=C7=Em") == 0,
		      std::string("display crowded guitar prune: expected supported common aliases only, got `") +
			      displayed.label + "`");
	runner.expect(!chord_label_has_exact_component(displayed.label, "C13"),
		      std::string("display crowded guitar prune: expected unknown suffix pruned, got `") +
			      displayed.label + "`");

	InstrumentState unsupported_display = {};
	std::snprintf(unsupported_display.label, sizeof(unsupported_display.label),
		      "C=Cmaj7=F#7=G#7=A#7=Em=Csus4=C13");
	NoteGrid compact_c_major_seventh = {};
	set_midi(compact_c_major_seventh, 48, 0.92f);
	set_midi(compact_c_major_seventh, 52, 0.81f);
	set_midi(compact_c_major_seventh, 55, 0.76f);
	set_midi(compact_c_major_seventh, 59, 0.70f);
	prune_crowded_guitar_display_label(unsupported_display, compact_c_major_seventh,
					   compact_c_major_seventh);
	runner.expect(std::strcmp(unsupported_display.label, "C=Cmaj7=Em") == 0,
		      std::string("display crowded guitar prune: expected unsupported aliases pruned, got `") +
			      unsupported_display.label + "`");

	InstrumentState medium_unsupported_display = {};
	std::snprintf(medium_unsupported_display.label, sizeof(medium_unsupported_display.label),
		      "C=C13=Cmaj7=Cpow=Em");
	NoteGrid compact_c_major = {};
	set_midi(compact_c_major, 48, 0.92f);
	set_midi(compact_c_major, 52, 0.81f);
	set_midi(compact_c_major, 55, 0.76f);
	prune_crowded_guitar_display_label(medium_unsupported_display, compact_c_major,
					   compact_c_major);
	runner.expect(std::strcmp(medium_unsupported_display.label, "C=Cpow=Em") == 0,
		      std::string("display medium guitar prune: expected unsupported extensions pruned, got `") +
			      medium_unsupported_display.label + "`");

	InstrumentState compact_supported_display = {};
	std::snprintf(compact_supported_display.label, sizeof(compact_supported_display.label),
		      "C=Cmaj7=Em");
	prune_crowded_guitar_display_label(compact_supported_display, compact_c_major_seventh,
					   compact_c_major_seventh);
	runner.expect(std::strcmp(compact_supported_display.label, "C=Cmaj7=Em") == 0,
		      std::string("display compact guitar prune: expected compact extension label preserved, got `") +
			      compact_supported_display.label + "`");
}

void check_displayed_same_root_plain_guitar_primary(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "Cm=G=Cpow=C");
	state.confidence = 0.55f;
	NoteGrid display_grid = {};
	set_pitch(display_grid, 0, 1.00f);
	set_pitch(display_grid, 7, 0.47f);
	set_pitch(display_grid, 11, 0.76f);
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 0, 1.00f);
	set_pitch(analysis_grid, 2, 0.01f);
	set_pitch(analysis_grid, 4, 0.01f);
	set_pitch(analysis_grid, 7, 0.59f);
	set_pitch(analysis_grid, 8, 0.05f);
	set_pitch(analysis_grid, 11, 0.61f);
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 51, 0.002f);
	set_probe_level(powers, 52, 0.010f);

	promote_displayed_same_root_plain_guitar_primary(state, display_grid, analysis_grid,
							 powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(std::strcmp(state.label, "C=Cm=G=Cpow") == 0,
		      std::string("displayed same-root guitar primary: expected C promoted, got `") +
			      state.label + "`");

	InstrumentState protected_state = {};
	std::snprintf(protected_state.label, sizeof(protected_state.label), "C=Cm");
	protected_state.confidence = 0.62f;
	NoteGrid protected_grid = {};
	set_pitch(protected_grid, 0, 1.00f);
	set_pitch(protected_grid, 4, 0.80f);
	set_pitch(protected_grid, 7, 0.70f);
	std::array<float, kNoteProbeCount> protected_powers = {};
	set_probe_level(protected_powers, 63, 0.002f);
	set_probe_level(protected_powers, 64, 0.024f);

	promote_displayed_same_root_plain_guitar_primary(protected_state, protected_grid,
							 protected_grid, protected_powers,
							 kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(std::strcmp(protected_state.label, "C=Cm") == 0,
		      std::string("displayed same-root guitar primary: expected protected C primary, got `") +
			      protected_state.label + "`");
}

void check_displayed_supported_plain_guitar_primary(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "D#m=B");
	state.confidence = 0.62f;
	NoteGrid display_grid = {};
	set_pitch(display_grid, 3, 0.30f);
	set_pitch(display_grid, 6, 0.84f);
	set_pitch(display_grid, 11, 1.00f);
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 3, 0.26f);
	set_pitch(analysis_grid, 4, 0.06f);
	set_pitch(analysis_grid, 5, 0.08f);
	set_pitch(analysis_grid, 6, 0.73f);
	set_pitch(analysis_grid, 7, 0.11f);
	set_pitch(analysis_grid, 11, 1.00f);

	promote_displayed_supported_plain_guitar_primary(state, display_grid, analysis_grid);
	runner.expect(std::strcmp(state.label, "B=D#m") == 0,
		      std::string("displayed supported guitar primary: expected B promoted, got `") +
			      state.label + "`");

	InstrumentState protected_state = {};
	std::snprintf(protected_state.label, sizeof(protected_state.label), "Am=E");
	protected_state.confidence = 0.68f;
	NoteGrid protected_grid = {};
	set_pitch(protected_grid, 0, 0.84f);
	set_pitch(protected_grid, 4, 0.74f);
	set_pitch(protected_grid, 7, 0.62f);
	set_pitch(protected_grid, 9, 0.93f);
	promote_displayed_supported_plain_guitar_primary(protected_state, protected_grid,
							protected_grid);
	runner.expect(std::strcmp(protected_state.label, "Am=E") == 0,
			      std::string("displayed supported guitar primary: expected protected Am primary, got `") +
			      protected_state.label + "`");
}

void check_guitar_major_triad_analysis_flat_seventh_recovery(Runner &runner)
{
	NoteGrid display_grid = {};
	set_midi(display_grid, 45, 1.00f); // A2
	set_midi(display_grid, 49, 0.78f); // C#3
	set_midi(display_grid, 52, 0.70f); // E3
	NoteGrid recovered_analysis = display_grid;
	write_note_grid_cell(recovered_analysis, NoteCandidate{55, 0.50f}, 1.00f, 1.00f); // G3, A's b7
	InstrumentState recovered_state = {};
	restore_very_strong_guitar_analysis_note_after_chord_resolution(
		display_grid, recovered_state, recovered_analysis, 0.10f);
	runner.expect(note_grid_pitch_level(display_grid, 7) >= 0.50f,
		      "guitar major-triad analysis recovery: expected G flat seventh restored at 0.50");

	NoteGrid protected_grid = {};
	set_midi(protected_grid, 45, 1.00f);
	set_midi(protected_grid, 49, 0.78f);
	set_midi(protected_grid, 52, 0.70f);
	NoteGrid weak_analysis = protected_grid;
	write_note_grid_cell(weak_analysis, NoteCandidate{55, 0.49f}, 1.00f, 1.00f);
	InstrumentState protected_state = {};
	restore_very_strong_guitar_analysis_note_after_chord_resolution(
		protected_grid, protected_state, weak_analysis, 0.10f);
	runner.expect(note_grid_pitch_level(protected_grid, 7) == 0.0f,
		      "guitar major-triad analysis recovery: expected 0.49 flat seventh rejected");

	NoteGrid minor_grid = {};
	set_midi(minor_grid, 51, 1.00f); // D#3
	set_midi(minor_grid, 54, 0.78f); // F#3
	set_midi(minor_grid, 58, 0.71f); // A#3
	NoteGrid minor_analysis = minor_grid;
	write_note_grid_cell(minor_analysis, NoteCandidate{60, 0.70f}, 1.00f, 1.00f); // C4, D#'s sixth
	InstrumentState minor_state = {};
	restore_very_strong_guitar_analysis_note_after_chord_resolution(
		minor_grid, minor_state, minor_analysis, 0.10f);
	runner.expect(note_grid_pitch_level(minor_grid, 0) >= 0.70f,
		      "guitar minor-triad analysis recovery: expected C sixth restored at 0.70");

	NoteGrid weak_minor_grid = {};
	set_midi(weak_minor_grid, 51, 1.00f);
	set_midi(weak_minor_grid, 54, 0.78f);
	set_midi(weak_minor_grid, 58, 0.71f);
	NoteGrid weak_minor_analysis = weak_minor_grid;
	write_note_grid_cell(weak_minor_analysis, NoteCandidate{60, 0.69f}, 1.00f, 1.00f);
	InstrumentState weak_minor_state = {};
	restore_very_strong_guitar_analysis_note_after_chord_resolution(
		weak_minor_grid, weak_minor_state, weak_minor_analysis, 0.10f);
	runner.expect(note_grid_pitch_level(weak_minor_grid, 0) == 0.0f,
		      "guitar minor-triad analysis recovery: expected 0.69 sixth rejected");
}

void check_tightly_labeled_plain_major_guitar_third_recovery(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "F");
	NoteGrid display_grid = {};
	set_midi(display_grid, 53, 1.00f); // F3
	set_midi(display_grid, 60, 0.72f); // C4
	NoteGrid analysis_grid = display_grid;
	set_midi(analysis_grid, 57, 0.08f); // A3
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 57, 0.10f);
	restore_tightly_labeled_plain_major_guitar_third_from_analysis(
		display_grid, state, analysis_grid, powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(note_grid_pitch_level(display_grid, 9) >= 0.08f,
		      "plain major guitar third recovery: expected A restored at analysis/probe boundary");

	NoteGrid protected_grid = {};
	set_midi(protected_grid, 53, 1.00f);
	set_midi(protected_grid, 60, 0.72f);
	NoteGrid protected_analysis = protected_grid;
	set_midi(protected_analysis, 57, 0.08f);
	std::array<float, kNoteProbeCount> weak_powers = {};
	set_probe_level(weak_powers, 57, 0.09f);
	restore_tightly_labeled_plain_major_guitar_third_from_analysis(
		protected_grid, state, protected_analysis, weak_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(note_grid_pitch_level(protected_grid, 9) == 0.0f,
		      "plain major guitar third recovery: expected sub-threshold probe rejected");
}

void check_source_supported_plain_guitar_alias_recovery(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "B=Bmaj7");
	state.confidence = 0.58f;
	ChordResult source = make_crowded_chord("B=D#m=Bmaj7");
	source.root = 11;
	source.confidence = 0.64f;
	NoteGrid display_grid = {};
	set_pitch(display_grid, 3, 0.42f);
	set_pitch(display_grid, 6, 0.84f);
	set_pitch(display_grid, 11, 1.00f);
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 3, 0.38f);
	set_pitch(analysis_grid, 6, 0.82f);
	set_pitch(analysis_grid, 10, 0.54f);
	set_pitch(analysis_grid, 11, 1.00f);

	append_source_supported_plain_guitar_aliases_after_prune(state, source,
								 display_grid, analysis_grid);
	runner.expect(chord_label_has_exact_component(state.label, "D#m"),
		      std::string("source-supported guitar alias recovery: expected D#m appended, got `") +
			      state.label + "`");
	runner.expect(state.confidence >= source.confidence,
		      "source-supported guitar alias recovery: expected confidence updated from source");

	InstrumentState protected_state = {};
	std::snprintf(protected_state.label, sizeof(protected_state.label),
		      "E=Esus4=Asus2=Edim=Apow=Emaj7");
	protected_state.confidence = 0.62f;
	ChordResult protected_source = make_crowded_chord("E=Esus4=Asus2=Edim=Am=Apow");
	protected_source.root = 4;
	protected_source.confidence = 0.69f;
	NoteGrid protected_display = {};
	set_pitch(protected_display, 4, 0.88f);
	set_pitch(protected_display, 9, 0.71f);
	set_pitch(protected_display, 11, 0.56f);
	NoteGrid protected_analysis = protected_display;
	set_pitch(protected_analysis, 0, 0.37f);

	append_source_supported_plain_guitar_aliases_after_prune(protected_state, protected_source,
								 protected_display, protected_analysis);
	runner.expect(!chord_label_has_exact_component(protected_state.label, "Am"),
		      std::string("source-supported guitar alias recovery: expected root-fifth-only Am protected, got `") +
			      protected_state.label + "`");

	InstrumentState probe_state = {};
	std::snprintf(probe_state.label, sizeof(probe_state.label), "Gm=Gm7");
	probe_state.confidence = 0.43f;
	ChordResult probe_source = make_crowded_chord("F#=F#maj7=F#add9");
	probe_source.root = 6;
	probe_source.confidence = 0.43f;
	NoteGrid probe_display = {};
	set_pitch(probe_display, 6, 1.00f);
	set_pitch(probe_display, 7, 0.74f);
	set_pitch(probe_display, 9, 0.38f);
	set_pitch(probe_display, 10, 0.39f);
	NoteGrid probe_analysis = {};
	set_pitch(probe_analysis, 6, 1.00f);
	set_pitch(probe_analysis, 7, 0.61f);
	set_pitch(probe_analysis, 9, 0.32f);
	set_pitch(probe_analysis, 10, 0.35f);
	std::array<float, kNoteProbeCount> probe_powers = {};
	set_probe_level(probe_powers, 42, 1.00f);
	set_probe_level(probe_powers, 46, 0.39f);
	set_probe_level(probe_powers, 49, 0.30f);
	set_probe_level(probe_powers, 57, 0.38f);
	append_source_supported_plain_guitar_aliases_after_prune(
		probe_state, probe_source, probe_display, probe_analysis, &probe_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(probe_state.label, "F#"),
		      std::string("source-supported guitar alias recovery: expected probe-backed F#, got `") +
			      probe_state.label + "`");

	InstrumentState no_display_state = {};
	std::snprintf(no_display_state.label, sizeof(no_display_state.label), "--");
	ChordResult no_display_source = make_crowded_chord("A=Amaj7");
	no_display_source.root = 9;
	no_display_source.confidence = 0.62f;
	NoteGrid no_display_grid = {};
	set_pitch(no_display_grid, 9, 0.02f);
	NoteGrid no_display_analysis = no_display_grid;
	set_pitch(no_display_analysis, 9, 1.00f);
	set_pitch(no_display_analysis, 1, 0.18f);
	set_pitch(no_display_analysis, 4, 0.51f);
	set_pitch(no_display_analysis, 8, 0.02f);
	append_source_supported_plain_guitar_aliases_after_prune(
		no_display_state, no_display_source, no_display_grid, no_display_analysis);
	runner.expect(chord_label_has_exact_component(no_display_state.label, "A"),
		      std::string("source-supported guitar alias recovery: expected no-display A, got `") +
			      no_display_state.label + "`");

	InstrumentState opposite_third_state = {};
	std::snprintf(opposite_third_state.label, sizeof(opposite_third_state.label), "--");
	NoteGrid opposite_third_analysis = no_display_analysis;
	set_pitch(opposite_third_analysis, 0, 0.22f);
	append_source_supported_plain_guitar_aliases_after_prune(
		opposite_third_state, no_display_source, no_display_grid,
		opposite_third_analysis);
	runner.expect(!chord_label_has_exact_component(opposite_third_state.label, "A"),
		      std::string("source-supported guitar alias recovery: expected opposite-third protection, got `") +
			      opposite_third_state.label + "`");
}

void check_crowded_probe_supported_guitar_rootless_plain_alias(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label),
		      "B=A#sus2=Fsus4=F=Fm=A#=A#m=Fsus2=Bpow=Bmaj7=Badd9=B7=F7");
	state.confidence = 0.50f;

	NoteGrid display_grid = {};
	set_pitch(display_grid, 0, 0.12f);
	set_pitch(display_grid, 5, 0.14f);
	set_pitch(display_grid, 6, 0.77f);
	set_pitch(display_grid, 7, 0.98f);
	set_pitch(display_grid, 10, 1.00f);
	set_pitch(display_grid, 11, 0.52f);
	NoteGrid analysis_grid = {};
	for (int pitch = 0; pitch < 12; ++pitch)
		set_pitch(analysis_grid, pitch, 0.025f);
	set_pitch(analysis_grid, 3, 0.27f);
	set_pitch(analysis_grid, 6, 0.77f);
	set_pitch(analysis_grid, 7, 0.58f);
	set_pitch(analysis_grid, 10, 1.00f);

	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 51, 0.25f);
	set_probe_level(powers, 54, 0.35f);
	set_probe_level(powers, 55, 0.03f);
	set_probe_level(powers, 58, 1.00f);

	append_crowded_probe_supported_guitar_rootless_plain_alias(
		state, display_grid, analysis_grid, powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(state.label, "D#m"),
		      std::string("crowded rootless guitar plain alias: expected D#m recovered, got `") +
			      state.label + "`");

	InstrumentState missing_upper = {};
	std::snprintf(missing_upper.label, sizeof(missing_upper.label), "%s", "B=Bmaj7");
	NoteGrid missing_upper_display = {};
	set_pitch(missing_upper_display, 6, 0.77f);
	set_pitch(missing_upper_display, 11, 0.52f);
	append_crowded_probe_supported_guitar_rootless_plain_alias(
		missing_upper, missing_upper_display, analysis_grid, powers, kGuitarMinMidi,
		kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(missing_upper.label, "D#m"),
		      std::string("crowded rootless guitar plain alias: expected missing upper tone to block D#m, got `") +
			      missing_upper.label + "`");

	InstrumentState opposite_third = {};
	std::snprintf(opposite_third.label, sizeof(opposite_third.label), "%s", "B=Bmaj7");
	NoteGrid opposite_analysis_grid = analysis_grid;
	set_pitch(opposite_analysis_grid, 7, 0.90f);
	append_crowded_probe_supported_guitar_rootless_plain_alias(
		opposite_third, display_grid, opposite_analysis_grid, powers, kGuitarMinMidi,
		kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(opposite_third.label, "D#m"),
		      std::string("crowded rootless guitar plain alias: expected analysis opposite third to block D#m, got `") +
			      opposite_third.label + "`");
}

void check_probe_supported_guitar_extension_base_alias_recovery(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label),
		      "E=Em=A#m=A#dim=E7=E6=C#m7");
	state.confidence = 0.60f;
	NoteGrid display_grid = {};
	set_pitch(display_grid, 1, 0.72f);
	set_pitch(display_grid, 4, 1.00f);
	set_pitch(display_grid, 8, 0.18f);
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 1, 1.00f);
	set_pitch(analysis_grid, 4, 0.57f);
	set_pitch(analysis_grid, 8, 0.42f);
	set_pitch(analysis_grid, 11, 0.18f);
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 49, 1.00f);
	set_probe_level(powers, 52, 0.57f);
	set_probe_level(powers, 56, 0.42f);
	set_probe_level(powers, 53, 0.02f);

	append_probe_supported_guitar_base_triad_aliases_for_extensions_after_prune(
		state, display_grid, analysis_grid, powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(state.label, "C#m"),
		      std::string("probe-supported guitar extension base alias: expected C#m recovered, got `") +
			      state.label + "`");

	InstrumentState diminished_state = {};
	std::snprintf(diminished_state.label, sizeof(diminished_state.label), "Bm7b5");
	diminished_state.confidence = 0.60f;
	NoteGrid diminished_grid = {};
	set_pitch(diminished_grid, 11, 1.00f);
	set_pitch(diminished_grid, 2, 0.72f);
	set_pitch(diminished_grid, 6, 0.64f);
	std::array<float, kNoteProbeCount> diminished_powers = {};
	set_probe_level(diminished_powers, 47, 1.00f);
	set_probe_level(diminished_powers, 50, 0.72f);
	set_probe_level(diminished_powers, 54, 0.64f);
	append_probe_supported_guitar_base_triad_aliases_for_extensions_after_prune(
		diminished_state, diminished_grid, diminished_grid, diminished_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(diminished_state.label, "Bm"),
		      std::string("probe-supported guitar extension base alias: expected Bm7b5 not to become Bm, got `") +
			      diminished_state.label + "`");

	InstrumentState opposite_third_state = {};
	std::snprintf(opposite_third_state.label, sizeof(opposite_third_state.label), "C#m7");
	opposite_third_state.confidence = 0.60f;
	NoteGrid opposite_grid = {};
	set_pitch(opposite_grid, 1, 0.72f);
	set_pitch(opposite_grid, 4, 0.18f);
	set_pitch(opposite_grid, 5, 0.40f);
	set_pitch(opposite_grid, 8, 0.42f);
	std::array<float, kNoteProbeCount> opposite_powers = {};
	set_probe_level(opposite_powers, 49, 1.00f);
	set_probe_level(opposite_powers, 52, 0.12f);
	set_probe_level(opposite_powers, 53, 0.24f);
	set_probe_level(opposite_powers, 56, 0.42f);
	append_probe_supported_guitar_base_triad_aliases_for_extensions_after_prune(
		opposite_third_state, opposite_grid, opposite_grid, opposite_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(opposite_third_state.label, "C#m"),
		      std::string("probe-supported guitar extension base alias: expected opposite third to block C#m, got `") +
			      opposite_third_state.label + "`");
}

void check_probe_supported_guitar_plain_triad_replaces_weak_relative_primary(Runner &runner)
{
	NoteGrid display_grid = {};
	set_pitch(display_grid, 1, 0.48f);
	set_pitch(display_grid, 2, 1.00f);
	set_pitch(display_grid, 3, 0.78f);
	set_pitch(display_grid, 4, 0.14f);
	set_pitch(display_grid, 6, 0.46f);
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 1, 0.37f);
	set_pitch(analysis_grid, 2, 1.00f);
	set_pitch(analysis_grid, 3, 0.68f);
	set_pitch(analysis_grid, 4, 0.10f);
	set_pitch(analysis_grid, 6, 0.35f);
	set_pitch(analysis_grid, 10, 0.05f);
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 49, 0.48f);
	set_probe_level(powers, 50, 1.00f);
	set_probe_level(powers, 51, 0.68f);
	set_probe_level(powers, 52, 0.14f);
	set_probe_level(powers, 57, 0.15f);
	set_probe_level(powers, 66, 0.46f);

	const ChordResult recovered = detect_probe_supported_guitar_plain_triad(
		display_grid, analysis_grid, powers, kGuitarMinMidi, kGuitarMaxMidi, -1);
	runner.expect(std::strcmp(recovered.label, "D") == 0,
		      std::string("probe-supported guitar plain triad: expected D over weak relative aliases, got `") +
			      recovered.label + "`");

	ChordResult weak_relative = make_guitar_plain_triad(6, false, 0.58f);
	std::snprintf(weak_relative.label, sizeof(weak_relative.label), "F#=D#m=D#m7=F#6=F#7");
	runner.expect(probe_supported_guitar_triad_should_replace(
			      weak_relative, recovered, display_grid, analysis_grid),
		      "probe-supported guitar plain triad: expected D to replace weak F# primary");

	NoteGrid clean_display = {};
	set_pitch(clean_display, 1, 0.72f);
	set_pitch(clean_display, 6, 1.00f);
	set_pitch(clean_display, 10, 0.68f);
	NoteGrid clean_analysis = clean_display;
	ChordResult clean_fsharp = make_guitar_plain_triad(6, false, 0.60f);
	ChordResult weak_d = make_guitar_plain_triad(2, false, 0.54f);
	runner.expect(!probe_supported_guitar_triad_should_replace(
			      clean_fsharp, weak_d, clean_display, clean_analysis),
		      "probe-supported guitar plain triad: expected clean F# primary to be protected");
}

void check_probe_only_guitar_plain_triad_recovery(Runner &runner)
{
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 49, 0.57f);
	set_probe_level(powers, 52, 0.63f);
	set_probe_level(powers, 56, 1.00f);
	set_probe_level(powers, 53, 0.012f);
	NoteGrid support_grid = {};

	const ChordResult recovered =
		detect_probe_only_guitar_plain_triad(powers, kGuitarMinMidi, kGuitarMaxMidi, -1,
						     &support_grid);
	runner.expect(std::strcmp(recovered.label, "C#m") == 0,
		      std::string("probe-only guitar plain triad: expected C#m, got `") +
			      recovered.label + "`");
	runner.expect(note_grid_pitch_active(support_grid, 1) && note_grid_pitch_active(support_grid, 4) &&
			      note_grid_pitch_active(support_grid, 8),
		      "probe-only guitar plain triad: expected support grid to contain C#, E, and G#");
	runner.expect(primary_guitar_chord_has_playable_voicing(recovered, support_grid, support_grid),
		      "probe-only guitar plain triad: expected recovered support grid to pass guitar voicing");

	std::array<float, kNoteProbeCount> ambiguous = {};
	set_probe_level(ambiguous, 49, 0.57f);
	set_probe_level(ambiguous, 52, 0.40f);
	set_probe_level(ambiguous, 53, 0.42f);
	set_probe_level(ambiguous, 56, 1.00f);
	const ChordResult blocked_by_opposite =
		detect_probe_only_guitar_plain_triad(ambiguous, kGuitarMinMidi, kGuitarMaxMidi, -1);
	runner.expect(!valid_chord_result(blocked_by_opposite),
		      std::string("probe-only guitar plain triad: expected opposite third to block, got `") +
			      blocked_by_opposite.label + "`");

	std::array<float, kNoteProbeCount> impossible_span = {};
	set_probe_level(impossible_span, 49, 0.70f);
	set_probe_level(impossible_span, 76, 0.60f);
	set_probe_level(impossible_span, 80, 1.00f);
	const ChordResult blocked_by_voicing =
		detect_probe_only_guitar_plain_triad(impossible_span, kGuitarMinMidi, kGuitarMaxMidi, -1);
	runner.expect(!valid_chord_result(blocked_by_voicing),
		      std::string("probe-only guitar plain triad: expected wide voicing to block, got `") +
			      blocked_by_voicing.label + "`");
}

void check_visible_diminished_guitar_alias_recovery(Runner &runner)
{
	NoteGrid display_grid = {};
	set_pitch(display_grid, 4, 0.18f);
	set_pitch(display_grid, 7, 0.16f);
	set_pitch(display_grid, 10, 0.14f);
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 4, 0.82f);
	set_pitch(analysis_grid, 7, 0.71f);
	set_pitch(analysis_grid, 10, 0.94f);

	ChordResult chord = make_crowded_chord("A#=Em=A#pow=A#m");
	chord.root = 10;
	chord.confidence = 0.64f;
	append_supported_guitar_diminished_triad_aliases(chord, display_grid, analysis_grid);
	runner.expect(chord_label_has_exact_component(chord.label, "Edim"),
		      std::string("visible diminished guitar alias recovery: expected Edim chord alias, got `") +
			      chord.label + "`");

	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "A#=Em=A#pow=A#m");
	state.confidence = 0.62f;
	append_supported_guitar_diminished_triad_display_aliases(state, display_grid, analysis_grid);
	runner.expect(chord_label_has_exact_component(state.label, "Edim"),
		      std::string("visible diminished guitar alias recovery: expected Edim display alias, got `") +
			      state.label + "`");

	InstrumentState protected_state = {};
	std::snprintf(protected_state.label, sizeof(protected_state.label), "Em=A#");
	protected_state.confidence = 0.62f;
	NoteGrid natural_fifth_analysis = analysis_grid;
	set_pitch(natural_fifth_analysis, 11, 0.80f);
	append_supported_guitar_diminished_triad_display_aliases(protected_state, display_grid,
								  natural_fifth_analysis);
	runner.expect(!chord_label_has_exact_component(protected_state.label, "Edim"),
		      std::string("visible diminished guitar alias recovery: expected natural fifth to block Edim, got `") +
			      protected_state.label + "`");

	// Guitar Techs music has recorded Bdim voicings where B and D remain
	// visible while the weak F only survives in the analysis grid.  Recover the
	// alias from that complete analysis shape, but retain the natural-fifth
	// conflict guard.
	InstrumentState analysis_dropout_state = {};
	std::snprintf(analysis_dropout_state.label, sizeof(analysis_dropout_state.label),
		      "E=Epow=Em");
	analysis_dropout_state.confidence = 0.53f;
	NoteGrid analysis_dropout_display = {};
	set_pitch(analysis_dropout_display, 11, 0.98f);
	set_pitch(analysis_dropout_display, 2, 0.77f);
	set_pitch(analysis_dropout_display, 4, 1.00f);
	NoteGrid analysis_dropout_analysis = analysis_dropout_display;
	set_pitch(analysis_dropout_analysis, 5, 0.05f);
	append_supported_guitar_diminished_triad_display_aliases(
		analysis_dropout_state, analysis_dropout_display, analysis_dropout_analysis);
	runner.expect(chord_label_has_exact_component(analysis_dropout_state.label, "Bdim"),
		      std::string("analysis-complete diminished guitar alias recovery: expected Bdim, got `") +
			      analysis_dropout_state.label + "`");

	InstrumentState analysis_dropout_conflict = {};
	std::snprintf(analysis_dropout_conflict.label, sizeof(analysis_dropout_conflict.label),
		      "E=Epow=Em");
	analysis_dropout_conflict.confidence = 0.53f;
	NoteGrid analysis_dropout_natural_fifth = analysis_dropout_analysis;
	set_pitch(analysis_dropout_natural_fifth, 6, 0.16f);
	append_supported_guitar_diminished_triad_display_aliases(
		analysis_dropout_conflict, analysis_dropout_display, analysis_dropout_natural_fifth);
	runner.expect(!chord_label_has_exact_component(analysis_dropout_conflict.label, "Bdim"),
		      std::string("analysis-complete diminished guitar alias recovery: expected natural fifth to block Bdim, got `") +
			      analysis_dropout_conflict.label + "`");

	InstrumentState rootless_state = {};
	std::snprintf(rootless_state.label, sizeof(rootless_state.label), "G#=Cm");
	rootless_state.confidence = 0.54f;
	NoteGrid rootless_display = {};
	set_pitch(rootless_display, 0, 0.22f);
	set_pitch(rootless_display, 3, 0.18f);
	set_pitch(rootless_display, 8, 0.09f);
	NoteGrid rootless_analysis = {};
	set_pitch(rootless_analysis, 9, 0.025f);
	set_pitch(rootless_analysis, 0, 0.22f);
	set_pitch(rootless_analysis, 3, 0.18f);
	append_rootless_analysis_complete_guitar_diminished_triad_display_aliases(
		rootless_state, rootless_display, rootless_analysis);
	runner.expect(chord_label_has_exact_component(rootless_state.label, "Adim"),
		      std::string("rootless diminished guitar alias recovery: expected Adim display alias, got `") +
			      rootless_state.label + "`");

	InstrumentState conflict_state = {};
	std::snprintf(conflict_state.label, sizeof(conflict_state.label), "G#=Cm");
	conflict_state.confidence = 0.54f;
	NoteGrid conflict_analysis = rootless_analysis;
	set_pitch(conflict_analysis, 4, 0.17f);
	append_rootless_analysis_complete_guitar_diminished_triad_display_aliases(
		conflict_state, rootless_display, conflict_analysis);
	runner.expect(!chord_label_has_exact_component(conflict_state.label, "Adim"),
		      std::string("rootless diminished guitar alias recovery: expected natural fifth conflict protected, got `") +
			      conflict_state.label + "`");

	InstrumentState crowded_state = {};
	std::snprintf(crowded_state.label, sizeof(crowded_state.label),
		      "G#=Cm=Cdim=F#dim=G#sus4=G#pow");
	crowded_state.confidence = 0.54f;
	append_rootless_analysis_complete_guitar_diminished_triad_display_aliases(
		crowded_state, rootless_display, rootless_analysis);
	runner.expect(!chord_label_has_exact_component(crowded_state.label, "Adim"),
		      std::string("rootless diminished guitar alias recovery: expected crowded label protected, got `") +
			      crowded_state.label + "`");

	InstrumentState post_prune_state = {};
	std::snprintf(post_prune_state.label, sizeof(post_prune_state.label),
		      "A#m=A#m7=A#m6=Gm7b5=C#6");
	post_prune_state.confidence = 0.58f;
	ChordResult post_prune_source = make_crowded_chord("A#m=Gm7b5=A#m6=A#m7=C#6");
	post_prune_source.root = 10;
	post_prune_source.confidence = 0.66f;
	NoteGrid post_prune_display = {};
	set_pitch(post_prune_display, 1, 0.30f);
	set_pitch(post_prune_display, 10, 0.25f);
	NoteGrid post_prune_analysis = post_prune_display;
	set_pitch(post_prune_analysis, 7, 0.38f);
	append_source_supported_guitar_diminished_triad_aliases_after_prune(
		post_prune_state, post_prune_source, post_prune_display, post_prune_analysis);
	runner.expect(chord_label_has_exact_component(post_prune_state.label, "Gdim"),
		      std::string("source-backed post-prune diminished recovery: expected Gdim, got `") +
			      post_prune_state.label + "`");

	InstrumentState unsupported_source_state = {};
	std::snprintf(unsupported_source_state.label, sizeof(unsupported_source_state.label), "A#m=C#6");
	unsupported_source_state.confidence = 0.58f;
	ChordResult unsupported_source = make_crowded_chord("A#m=C#6");
	unsupported_source.root = 10;
	unsupported_source.confidence = 0.66f;
	append_source_supported_guitar_diminished_triad_aliases_after_prune(
		unsupported_source_state, unsupported_source, post_prune_display,
		post_prune_analysis);
	runner.expect(!chord_label_has_exact_component(unsupported_source_state.label, "Gdim"),
		      std::string("source-backed post-prune diminished recovery: expected source guard, got `") +
			      unsupported_source_state.label + "`");

	InstrumentState natural_fifth_state = {};
	std::snprintf(natural_fifth_state.label, sizeof(natural_fifth_state.label), "Gm7b5");
	natural_fifth_state.confidence = 0.58f;
	NoteGrid natural_fifth_grid = post_prune_analysis;
	set_pitch(natural_fifth_grid, 2, 0.45f);
	append_source_supported_guitar_diminished_triad_aliases_after_prune(
		natural_fifth_state, post_prune_source, post_prune_display, natural_fifth_grid);
	runner.expect(!chord_label_has_exact_component(natural_fifth_state.label, "Gdim"),
		      std::string("source-backed post-prune diminished recovery: expected natural fifth protected, got `") +
			      natural_fifth_state.label + "`");

	InstrumentState crowded_post_prune_state = {};
	std::snprintf(crowded_post_prune_state.label, sizeof(crowded_post_prune_state.label),
		      "G#=Cm=Cdim=F#dim=G#sus4=G#pow");
	crowded_post_prune_state.confidence = 0.58f;
	append_source_supported_guitar_diminished_triad_aliases_after_prune(
		crowded_post_prune_state, post_prune_source, post_prune_display,
		post_prune_analysis);
	runner.expect(!chord_label_has_exact_component(crowded_post_prune_state.label, "Gdim"),
		      std::string("source-backed post-prune diminished recovery: expected crowded label protected, got `") +
			      crowded_post_prune_state.label + "`");

	InstrumentState weak_probe_dim_state = {};
	std::snprintf(weak_probe_dim_state.label, sizeof(weak_probe_dim_state.label), "D#m");
	weak_probe_dim_state.confidence = 0.58f;
	NoteGrid weak_probe_dim_display = {};
	set_pitch(weak_probe_dim_display, 3, 0.19f);
	set_pitch(weak_probe_dim_display, 6, 0.12f);
	NoteGrid weak_probe_dim_analysis = weak_probe_dim_display;
	set_pitch(weak_probe_dim_analysis, 7, 0.02f);
	std::array<float, kNoteProbeCount> weak_probe_dim_powers = {};
	set_probe_level(weak_probe_dim_powers, 51, 1.00f);
	set_probe_level(weak_probe_dim_powers, 54, 0.61f);
	set_probe_level(weak_probe_dim_powers, 57, 0.18f);
	append_probe_supported_guitar_weak_diminished_triad_alias_after_prune(
		weak_probe_dim_state, weak_probe_dim_display, weak_probe_dim_analysis,
		weak_probe_dim_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(weak_probe_dim_state.label, "D#dim"),
		      std::string("weak probe diminished triad: expected D#dim, got `") +
			      weak_probe_dim_state.label + "`");

	InstrumentState weak_probe_dim_natural_fifth = {};
	std::snprintf(weak_probe_dim_natural_fifth.label,
		      sizeof(weak_probe_dim_natural_fifth.label), "D#m");
	NoteGrid weak_probe_dim_natural_grid = weak_probe_dim_analysis;
	set_pitch(weak_probe_dim_natural_grid, 10, 0.14f);
	append_probe_supported_guitar_weak_diminished_triad_alias_after_prune(
		weak_probe_dim_natural_fifth, weak_probe_dim_display, weak_probe_dim_natural_grid,
		weak_probe_dim_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(weak_probe_dim_natural_fifth.label, "D#dim"),
		      std::string("weak probe diminished triad: expected natural fifth to block D#dim, got `") +
			      weak_probe_dim_natural_fifth.label + "`");

	InstrumentState weak_probe_dim_major_third = {};
	std::snprintf(weak_probe_dim_major_third.label, sizeof(weak_probe_dim_major_third.label), "D#m");
	NoteGrid weak_probe_dim_major_grid = weak_probe_dim_analysis;
	set_pitch(weak_probe_dim_major_grid, 7, 0.12f);
	append_probe_supported_guitar_weak_diminished_triad_alias_after_prune(
		weak_probe_dim_major_third, weak_probe_dim_display, weak_probe_dim_major_grid,
		weak_probe_dim_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(weak_probe_dim_major_third.label, "D#dim"),
		      std::string("weak probe diminished triad: expected major third to block D#dim, got `") +
			      weak_probe_dim_major_third.label + "`");

	InstrumentState diminished_seventh_state = {};
	std::snprintf(diminished_seventh_state.label, sizeof(diminished_seventh_state.label), "Adim=Am");
	diminished_seventh_state.confidence = 1.00f;
	NoteGrid diminished_seventh_display = {};
	set_pitch(diminished_seventh_display, 0, 0.78f);
	set_pitch(diminished_seventh_display, 3, 1.00f);
	set_pitch(diminished_seventh_display, 9, 0.90f);
	NoteGrid diminished_seventh_analysis = diminished_seventh_display;
	std::array<float, kNoteProbeCount> diminished_seventh_powers = {};
	set_probe_level(diminished_seventh_powers, 45, 0.90f);
	set_probe_level(diminished_seventh_powers, 48, 0.78f);
	set_probe_level(diminished_seventh_powers, 51, 1.00f);
	set_probe_level(diminished_seventh_powers, 54, 0.25f);
	append_probe_supported_guitar_diminished_seventh_aliases_after_prune(
		diminished_seventh_state, diminished_seventh_display, diminished_seventh_analysis,
		diminished_seventh_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(diminished_seventh_state.label, "Adim7"),
		      std::string("probe-backed post-prune diminished seventh: expected Adim7, got `") +
			      diminished_seventh_state.label + "`");

	InstrumentState missing_diminished_seventh = {};
	std::snprintf(missing_diminished_seventh.label, sizeof(missing_diminished_seventh.label),
		      "Adim=Am");
	missing_diminished_seventh.confidence = 1.00f;
	std::array<float, kNoteProbeCount> missing_diminished_seventh_powers = diminished_seventh_powers;
	set_probe_level(missing_diminished_seventh_powers, 54, 0.04f);
	append_probe_supported_guitar_diminished_seventh_aliases_after_prune(
		missing_diminished_seventh, diminished_seventh_display, diminished_seventh_analysis,
		missing_diminished_seventh_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(missing_diminished_seventh.label, "Adim7"),
		      std::string("probe-backed post-prune diminished seventh: expected weak extension protected, got `") +
			      missing_diminished_seventh.label + "`");

	InstrumentState half_diminished_state = {};
	std::snprintf(half_diminished_state.label, sizeof(half_diminished_state.label), "Am7b5");
	half_diminished_state.confidence = 1.00f;
	append_probe_supported_guitar_diminished_seventh_aliases_after_prune(
		half_diminished_state, diminished_seventh_display, diminished_seventh_analysis,
		diminished_seventh_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(half_diminished_state.label, "Adim7"),
		      std::string("probe-backed post-prune diminished seventh: expected m7b5 not promoted, got `") +
			      half_diminished_state.label + "`");
}

void check_visible_augmented_guitar_alias_recovery(Runner &runner)
{
	NoteGrid display_grid = {};
	set_pitch(display_grid, 0, 0.20f);
	set_pitch(display_grid, 4, 0.18f);
	set_pitch(display_grid, 8, 0.16f);
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 0, 0.78f);
	set_pitch(analysis_grid, 4, 0.83f);
	set_pitch(analysis_grid, 8, 0.74f);

	ChordResult chord = make_crowded_chord("C=Em=Cmaj7");
	chord.root = 0;
	chord.confidence = 0.64f;
	append_supported_guitar_augmented_triad_aliases(chord, display_grid, analysis_grid);
	runner.expect(chord_label_has_exact_component(chord.label, "Caug"),
		      std::string("visible augmented guitar alias recovery: expected Caug chord alias, got `") +
			      chord.label + "`");
	runner.expect(chord_label_has_exact_component(chord.label, "Eaug"),
		      std::string("visible augmented guitar alias recovery: expected Eaug equivalent, got `") +
			      chord.label + "`");
	runner.expect(chord_label_has_exact_component(chord.label, "G#aug"),
		      std::string("visible augmented guitar alias recovery: expected G#aug equivalent, got `") +
			      chord.label + "`");

	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "C=Em=Cmaj7");
	state.confidence = 0.62f;
	append_supported_guitar_augmented_triad_display_aliases(state, display_grid, analysis_grid);
	runner.expect(chord_label_has_exact_component(state.label, "Caug"),
		      std::string("visible augmented guitar alias recovery: expected Caug display alias, got `") +
			      state.label + "`");
	runner.expect(chord_label_has_exact_component(state.label, "Eaug"),
		      std::string("visible augmented guitar alias recovery: expected Eaug display alias, got `") +
			      state.label + "`");
	runner.expect(chord_label_has_exact_component(state.label, "G#aug"),
		      std::string("visible augmented guitar alias recovery: expected G#aug display alias, got `") +
			      state.label + "`");

	InstrumentState protected_state = {};
	std::snprintf(protected_state.label, sizeof(protected_state.label), "C=Em");
	protected_state.confidence = 0.62f;
	NoteGrid natural_fifth_analysis = analysis_grid;
	set_pitch(natural_fifth_analysis, 7, 0.82f);
	append_supported_guitar_augmented_triad_display_aliases(protected_state, display_grid,
								 natural_fifth_analysis);
	runner.expect(!chord_label_has_exact_component(protected_state.label, "Caug"),
		      std::string("visible augmented guitar alias recovery: expected natural fifth to block Caug, got `") +
			      protected_state.label + "`");
}

void check_mixed_global_superset_extension_aliases(Runner &runner)
{
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "Em");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[0] = 0.42f;
		chroma[4] = 0.86f;
		chroma[7] = 0.70f;
		chroma[11] = 0.68f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(chord_label_has_exact_component(state.label, "Cmaj7"),
			      std::string("mixed global superset extension alias: expected Em to include Cmaj7, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "Em");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[0] = 0.11f;
		chroma[4] = 0.68f;
		chroma[7] = 0.48f;
		chroma[11] = 1.00f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(chord_label_has_exact_component(state.label, "Cmaj7"),
			      std::string("mixed global weak-root extension alias: expected Em to include Cmaj7, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "Am=Am7=C6");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[0] = 0.53f;
		chroma[4] = 0.35f;
		chroma[5] = 0.17f;
		chroma[7] = 0.19f;
		chroma[9] = 1.00f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(chord_label_has_exact_component(state.label, "Fmaj7"),
			      std::string("mixed global weak-root extension alias: expected Am to include Fmaj7, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "Em");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[0] = 0.16f;
		chroma[4] = 0.27f;
		chroma[7] = 0.67f;
		chroma[10] = 1.00f;
		chroma[11] = 0.89f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(chord_label_has_exact_component(state.label, "C7"),
			      std::string("mixed global weak-root dominant alias: expected Em to include C7, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "Em");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[0] = 0.16f;
		chroma[4] = 0.68f;
		chroma[7] = 0.48f;
		chroma[10] = 0.30f;
		chroma[11] = 1.00f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(!chord_label_has_exact_component(state.label, "C7"),
			      std::string("mixed global weak-root dominant alias: expected Cmaj7-like chroma to block C7, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "F");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[0] = 0.68f;
		chroma[2] = 0.46f;
		chroma[5] = 0.82f;
		chroma[9] = 0.70f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(chord_label_has_exact_component(state.label, "F6"),
			      std::string("mixed global superset extension alias: expected F to include F6, got `") +
				      state.label + "`");
		runner.expect(chord_label_has_exact_component(state.label, "Dm7"),
			      std::string("mixed global superset extension alias: expected F to include Dm7, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "A#=A#add9");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[10] = 0.90f;
		chroma[2] = 1.00f;
		chroma[5] = 0.57f;
		chroma[7] = 0.22f;
		chroma[0] = 0.38f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(chord_label_has_exact_component(state.label, "A#6"),
			      std::string("mixed global weak primary sixth alias: expected A# to include A#6, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "A#=A#add9");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[10] = 0.90f;
		chroma[2] = 1.00f;
		chroma[5] = 0.57f;
		chroma[7] = 0.22f;
		chroma[8] = 0.24f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(!chord_label_has_exact_component(state.label, "A#6"),
			      std::string("mixed global weak primary sixth alias: expected seventh conflict to block A#6, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "Asus2=Esus4");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[2] = 0.48f;
		chroma[4] = 0.30f;
		chroma[8] = 0.55f;
		chroma[9] = 1.00f;
		chroma[11] = 0.58f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(chord_label_has_exact_component(state.label, "E7"),
			      std::string("mixed global sus-polluted dominant alias: expected Asus2/Esus4 to include E7, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "Esus4=Asus2");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[2] = 0.48f;
		chroma[4] = 0.30f;
		chroma[8] = 0.20f;
		chroma[9] = 1.00f;
		chroma[11] = 0.58f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(!chord_label_has_exact_component(state.label, "E7"),
			      std::string("mixed global sus-polluted dominant alias: expected missing third to block E7, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "Asus2=Esus4");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[0] = 0.39f;
		chroma[2] = 0.48f;
		chroma[4] = 0.30f;
		chroma[8] = 0.55f;
		chroma[9] = 1.00f;
		chroma[11] = 0.58f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(!chord_label_has_exact_component(state.label, "E7"),
			      std::string("mixed global sus-polluted dominant alias: expected crowded chroma to block E7, got `") +
				      state.label + "`");
	}
	{
		InstrumentState state = {};
		std::snprintf(state.label, sizeof(state.label), "Em");
		state.confidence = 0.62f;
		std::array<float, 12> chroma = {};
		chroma[0] = 0.08f;
		chroma[4] = 0.86f;
		chroma[7] = 0.70f;
		chroma[11] = 0.68f;
		append_mixed_global_extension_aliases(state, chroma, -1);
		runner.expect(!chord_label_has_exact_component(state.label, "Cmaj7"),
			      std::string("mixed global superset extension alias: expected weak root guard, got `") +
				      state.label + "`");
	}
}

void check_strict_symmetric_dim7_global_recovery(Runner &runner)
{
	std::array<float, 12> chroma = {};
	chroma[2] = 1.00f;
	chroma[5] = 0.39f;
	chroma[8] = 0.50f;
	chroma[11] = 0.56f;
	chroma[3] = 0.22f;
	ChordResult diminished = detect_strict_symmetric_dim7_chord(chroma);
	runner.expect(valid_chord_result(diminished),
		      "strict mixed global dim7 recovery: expected complete dim7 chroma to be valid");
	runner.expect(chord_label_has_exact_component(diminished.label, "Ddim7") &&
			      chord_label_has_exact_component(diminished.label, "Fdim7") &&
			      chord_label_has_exact_component(diminished.label, "G#dim7") &&
			      chord_label_has_exact_component(diminished.label, "Bdim7"),
		      std::string("strict mixed global dim7 recovery: expected all equivalent labels, got `") +
			      diminished.label + "`");

	std::array<float, 12> misleading_minor_chroma = {};
	misleading_minor_chroma[0] = 0.37f;
	misleading_minor_chroma[2] = 0.63f;
	misleading_minor_chroma[5] = 0.40f;
	misleading_minor_chroma[8] = 1.00f;
	misleading_minor_chroma[11] = 0.41f;
	ChordResult misleading_minor = make_crowded_chord("Fm");
	misleading_minor.root = 5;
	misleading_minor.confidence = 0.63f;
	misleading_minor.uncertain = false;
	ChordResult recovered =
		prefer_strict_symmetric_dim7_global_chord(misleading_minor, misleading_minor_chroma);
	runner.expect(chord_label_has_exact_component(recovered.label, "Ddim7") &&
			      chord_label_has_exact_component(recovered.label, "G#dim7"),
		      std::string("strict mixed global dim7 recovery: expected dim7 to replace weak-extra Fm, got `") +
			      recovered.label + "`");

	std::array<float, 12> crowded_chroma = chroma;
	crowded_chroma[0] = 0.70f;
	ChordResult crowded = detect_strict_symmetric_dim7_chord(crowded_chroma);
	runner.expect(!valid_chord_result(crowded),
		      std::string("strict mixed global dim7 recovery: expected strong extra tone to block, got `") +
			      crowded.label + "`");

	std::array<float, 12> incomplete_chroma = chroma;
	incomplete_chroma[11] = 0.12f;
	ChordResult incomplete = detect_strict_symmetric_dim7_chord(incomplete_chroma);
	runner.expect(!valid_chord_result(incomplete),
		      std::string("strict mixed global dim7 recovery: expected missing fourth tone to block, got `") +
			      incomplete.label + "`");
}

void check_strict_weak_root_dominant_global_recovery(Runner &runner)
{
	std::array<float, 12> chroma = {};
	chroma[2] = 0.80f;
	chroma[4] = 0.17f;
	chroma[8] = 0.55f;
	chroma[11] = 1.00f;
	ChordResult dominant = detect_strict_weak_root_dominant_chord(chroma);
	runner.expect(valid_chord_result(dominant) &&
			      chord_label_has_exact_component(dominant.label, "E7"),
		      std::string("strict weak-root dominant global recovery: expected E7, got `") +
			      dominant.label + "`");

	std::array<float, 12> missing_third = {};
	missing_third[0] = 0.17f;
	missing_third[2] = 0.28f;
	missing_third[7] = 1.00f;
	missing_third[9] = 1.00f;
	ChordResult missing = detect_strict_weak_root_dominant_chord(missing_third);
	runner.expect(!valid_chord_result(missing),
		      std::string("strict weak-root dominant global recovery: expected weak third to block, got `") +
			      missing.label + "`");

	std::array<float, 12> strong_extra = chroma;
	strong_extra[9] = 0.80f;
	ChordResult crowded = detect_strict_weak_root_dominant_chord(strong_extra);
	runner.expect(!valid_chord_result(crowded),
		      std::string("strict weak-root dominant global recovery: expected strong extra tone to block, got `") +
			      crowded.label + "`");
}

void check_mixed_global_display_chord_fallback(Runner &runner)
{
	NoteGrid bass = {};
	NoteGrid keyboard = {};
	NoteGrid guitar = {};
	NoteGrid vocal = {};
	NoteGrid other = {};
	NoteGrid ambiguous = {};
	set_pitch(bass, 2, 0.85f);
	set_pitch(keyboard, 5, 1.00f);
	set_pitch(ambiguous, 9, 0.52f);

	const std::array<float, 12> chroma =
		mixed_global_display_chroma(bass, keyboard, guitar, vocal, other, ambiguous);
	ChordResult display = detect_mixed_display_global_chord(chroma, 2);
	runner.expect(chord_label_has_exact_component(display.label, "Dm"),
		      std::string("mixed global display fallback: expected visible D-F-A to recover Dm, got `") +
			      display.label + "`");

	ChordResult empty;
	ChordResult recovered = prefer_mixed_display_global_chord(empty, display);
	runner.expect(chord_label_has_exact_component(recovered.label, "Dm"),
		      std::string("mixed global display fallback: expected invalid global to use Dm, got `") +
			      recovered.label + "`");

	ChordResult power = make_crowded_chord("Dpow");
	power.root = 2;
	power.confidence = 0.50f;
	recovered = prefer_mixed_display_global_chord(power, display);
	runner.expect(chord_label_has_exact_component(recovered.label, "Dm"),
		      std::string("mixed global display fallback: expected Dpow to upgrade to Dm, got `") +
			      recovered.label + "`");

	ChordResult existing_minor = make_crowded_chord("Em");
	existing_minor.root = 4;
	existing_minor.confidence = 0.50f;
	recovered = prefer_mixed_display_global_chord(existing_minor, display);
	runner.expect(chord_label_has_exact_component(recovered.label, "Em") &&
			      !chord_label_has_exact_component(recovered.label, "Dm"),
		      std::string("mixed global display fallback: expected established Em to be preserved, got `") +
			      recovered.label + "`");
}

void check_plain_guitar_voicing_rejects_crowded_root_fifth_quality(Runner &runner)
{
	ChordResult f_major = make_crowded_chord("F");
	f_major.root = 5;

	NoteGrid compact_root_fifth = {};
	set_midi(compact_root_fifth, 41, 0.95f);
	set_midi(compact_root_fifth, 48, 0.72f);

	NoteGrid compact_with_third = compact_root_fifth;
	set_midi(compact_with_third, 45, 0.28f);
	runner.expect(primary_guitar_chord_has_playable_voicing(f_major, compact_root_fifth,
								compact_with_third),
		      "plain guitar voicing: expected compact hidden-third F chord to remain playable");

	NoteGrid crowded_analysis = compact_with_third;
	set_midi(crowded_analysis, 46, 0.18f);
	set_midi(crowded_analysis, 50, 0.16f);
	set_midi(crowded_analysis, 53, 0.14f);
	set_midi(crowded_analysis, 55, 0.13f);
	set_midi(crowded_analysis, 56, 0.12f);
	runner.expect(!primary_guitar_chord_has_playable_voicing(f_major, compact_root_fifth,
								 crowded_analysis),
		      "plain guitar voicing: expected crowded root-fifth harmonics not to validate F");

	ChordResult c_minor = make_crowded_chord("Cm");
	c_minor.root = 0;
	NoteGrid single_visible_root = {};
	set_midi(single_visible_root, 48, 0.92f);
	NoteGrid analysis_only_minor = single_visible_root;
	set_midi(analysis_only_minor, 51, 0.44f);
	set_midi(analysis_only_minor, 55, 0.67f);
	set_midi(analysis_only_minor, 59, 0.22f);
	runner.expect(!primary_guitar_chord_has_playable_voicing(c_minor, single_visible_root,
								 analysis_only_minor),
		      "plain guitar voicing: expected one visible pitch class not to validate analysis-only Cm");

	NoteGrid visible_root_third = {};
	set_midi(visible_root_third, 41, 0.95f);
	set_midi(visible_root_third, 45, 0.52f);
	runner.expect(primary_guitar_chord_has_playable_voicing(f_major, visible_root_third,
								crowded_analysis),
		      "plain guitar voicing: expected visible root-third F chord to remain playable");

	ChordResult f_power = make_crowded_chord("Fpow");
	f_power.root = 5;
	runner.expect(primary_guitar_chord_has_playable_voicing(f_power, compact_root_fifth,
								crowded_analysis),
		      "plain guitar voicing: expected root-fifth power chord to remain playable");
}

void check_displayed_guitar_single_note_probe_profile(Runner &runner)
{
	InstrumentState displayed = {};
	std::snprintf(displayed.label, sizeof(displayed.label), "Fm=Fpow");
	displayed.confidence = 1.00f;
	InstrumentState empty_smoothed = {};
	std::snprintf(empty_smoothed.label, sizeof(empty_smoothed.label), "--");
	empty_smoothed.confidence = 0.0f;

	std::array<float, kNoteProbeCount> weak_third_powers = {};
	set_probe_level(weak_third_powers, 53, 0.95f);
	set_probe_level(weak_third_powers, 56, 0.20f);
	set_probe_level(weak_third_powers, 60, 0.52f);
	NoteGrid empty_analysis = {};
	runner.expect(displayed_guitar_chord_has_single_note_probe_profile(
			      displayed, empty_smoothed, empty_analysis, weak_third_powers, kGuitarMinMidi,
			      kGuitarMaxMidi),
		      "displayed guitar single-note profile: expected weak-third Fm probe profile to suppress");

	InstrumentState smoothed = displayed;
	runner.expect(!displayed_guitar_chord_has_single_note_probe_profile(
			      displayed, smoothed, empty_analysis, weak_third_powers, kGuitarMinMidi,
			      kGuitarMaxMidi),
		      "displayed guitar single-note profile: expected valid smoothed chord to be preserved");

	std::array<float, kNoteProbeCount> strong_third_powers = weak_third_powers;
	set_probe_level(strong_third_powers, 56, 0.44f);
	runner.expect(!displayed_guitar_chord_has_single_note_probe_profile(
			      displayed, empty_smoothed, empty_analysis, strong_third_powers, kGuitarMinMidi,
			      kGuitarMaxMidi),
		      "displayed guitar single-note profile: expected strong third probe to be preserved");

	NoteGrid full_analysis = {};
	set_pitch(full_analysis, 5, 1.00f);
	set_pitch(full_analysis, 8, 0.22f);
	set_pitch(full_analysis, 0, 0.54f);
	runner.expect(!displayed_guitar_chord_has_single_note_probe_profile(
			      displayed, empty_smoothed, full_analysis, weak_third_powers, kGuitarMinMidi,
			      kGuitarMaxMidi),
		      "displayed guitar single-note profile: expected analysis-supported Fm triad to be preserved");

	NoteGrid smoothed_f_minor = {};
	set_pitch(smoothed_f_minor, 5, 0.82f);
	set_pitch(smoothed_f_minor, 8, 0.64f);
	set_pitch(smoothed_f_minor, 0, 0.58f);
	set_pitch(smoothed_f_minor, 2, 0.22f);
	set_pitch(smoothed_f_minor, 11, 0.20f);
	set_pitch(smoothed_f_minor, 10, 0.18f);
	InstrumentState noisy_displayed = {};
	std::snprintf(noisy_displayed.label, sizeof(noisy_displayed.label), "Fm=C#dim");
	noisy_displayed.confidence = 1.00f;
	std::array<float, kNoteProbeCount> noisy_opposite_third = {};
	set_probe_level(noisy_opposite_third, 53, 0.80f);
	set_probe_level(noisy_opposite_third, 56, 0.68f);
	set_probe_level(noisy_opposite_third, 57, 0.95f);
	runner.expect(displayed_guitar_chord_has_noisy_smoothed_single_note_residue(
			      noisy_displayed, smoothed_f_minor, smoothed_f_minor, smoothed_f_minor,
			      noisy_opposite_third, kGuitarMinMidi, kGuitarMaxMidi, 0.34f, 0.30f),
		      "displayed guitar noisy smoothed residue: expected opposite-third probe to suppress");

	std::array<float, kNoteProbeCount> clean_smoothed_triad = {};
	set_probe_level(clean_smoothed_triad, 53, 0.80f);
	set_probe_level(clean_smoothed_triad, 56, 0.68f);
	set_probe_level(clean_smoothed_triad, 60, 0.72f);
	runner.expect(!displayed_guitar_chord_has_noisy_smoothed_single_note_residue(
			      noisy_displayed, smoothed_f_minor, smoothed_f_minor, smoothed_f_minor,
			      clean_smoothed_triad, kGuitarMinMidi, kGuitarMaxMidi, 0.34f, 0.30f),
		      "displayed guitar noisy smoothed residue: expected clean smoothed triad to remain");

	InstrumentState extension_first_displayed = {};
	std::snprintf(extension_first_displayed.label, sizeof(extension_first_displayed.label),
		      "E=E7=A=Asus2");
	extension_first_displayed.confidence = 0.70f;
	NoteGrid smoothed_e_major = {};
	set_pitch(smoothed_e_major, 4, 0.55f);
	set_pitch(smoothed_e_major, 8, 1.00f);
	set_pitch(smoothed_e_major, 11, 0.48f);
	set_pitch(smoothed_e_major, 9, 0.18f);
	std::array<float, kNoteProbeCount> low_mid_extension_residue = {};
	set_probe_level(low_mid_extension_residue, 52, 0.55f);
	set_probe_level(low_mid_extension_residue, 56, 1.00f);
	set_probe_level(low_mid_extension_residue, 55, 0.24f);
	runner.expect(displayed_guitar_chord_has_low_mid_smoothed_single_note_residue(
			      extension_first_displayed, smoothed_e_major, low_mid_extension_residue,
			      kGuitarMinMidi, kGuitarMaxMidi, 0.213f, 0.096f),
		      "displayed guitar low-mid residue: expected plain-primary E single-note residue to suppress");

	InstrumentState diminished_displayed = {};
	std::snprintf(diminished_displayed.label, sizeof(diminished_displayed.label), "Edim=Em");
	diminished_displayed.confidence = 0.50f;
	NoteGrid smoothed_e_diminished = {};
	set_pitch(smoothed_e_diminished, 4, 0.12f);
	set_pitch(smoothed_e_diminished, 7, 1.00f);
	set_pitch(smoothed_e_diminished, 10, 0.10f);
	set_pitch(smoothed_e_diminished, 2, 0.11f);
	std::array<float, kNoteProbeCount> low_mid_dim_residue = {};
	set_probe_level(low_mid_dim_residue, 52, 0.12f);
	set_probe_level(low_mid_dim_residue, 55, 1.00f);
	set_probe_level(low_mid_dim_residue, 56, 0.08f);
	runner.expect(displayed_guitar_chord_has_low_mid_smoothed_single_note_residue(
			      diminished_displayed, smoothed_e_diminished, low_mid_dim_residue,
			      kGuitarMinMidi, kGuitarMaxMidi, 0.302f, 0.040f),
		      "displayed guitar low-mid residue: expected diminished-primary single-note residue to suppress");

	runner.expect(!displayed_guitar_chord_has_low_mid_smoothed_single_note_residue(
			      extension_first_displayed, smoothed_e_major, clean_smoothed_triad,
			      kGuitarMinMidi, kGuitarMaxMidi, 0.213f, 0.096f),
		      "displayed guitar low-mid residue: expected clean triad probe to remain");

	NoteGrid exact_e_major = {};
	set_pitch(exact_e_major, 4, 0.55f);
	set_pitch(exact_e_major, 8, 1.00f);
	set_pitch(exact_e_major, 11, 0.48f);
	runner.expect(!displayed_guitar_chord_has_low_mid_smoothed_single_note_residue(
			      extension_first_displayed, exact_e_major, low_mid_extension_residue,
			      kGuitarMinMidi, kGuitarMaxMidi, 0.213f, 0.096f),
		      "displayed guitar low-mid residue: expected exact triad without residue to remain");

	InstrumentState stronger_later_root_displayed = {};
	std::snprintf(stronger_later_root_displayed.label,
		      sizeof(stronger_later_root_displayed.label), "F#=F#sus4=F#dim=Bpow=B");
	stronger_later_root_displayed.confidence = 0.68f;
	NoteGrid smoothed_b_root_fifth = {};
	set_pitch(smoothed_b_root_fifth, 11, 1.00f);
	set_pitch(smoothed_b_root_fifth, 6, 0.23f);
	set_pitch(smoothed_b_root_fifth, 10, 0.58f);
	set_pitch(smoothed_b_root_fifth, 1, 0.25f);
	std::array<float, kNoteProbeCount> stronger_b_probe = {};
	set_probe_level(stronger_b_probe, 47, 1.00f);
	set_probe_level(stronger_b_probe, 54, 0.23f);
	set_probe_level(stronger_b_probe, 46, 0.65f);
	set_probe_level(stronger_b_probe, 49, 0.25f);
	set_probe_level(stronger_b_probe, 45, 0.20f);
	runner.expect(!displayed_guitar_chord_has_low_mid_smoothed_single_note_residue(
			      stronger_later_root_displayed, smoothed_b_root_fifth, stronger_b_probe,
			      kGuitarMinMidi, kGuitarMaxMidi, 0.350f, 0.401f),
		      "displayed guitar low-mid residue: expected stronger later B root/fifth alias to remain");
	runner.expect(!displayed_guitar_chord_has_noisy_smoothed_single_note_residue(
			      stronger_later_root_displayed, smoothed_b_root_fifth,
			      smoothed_b_root_fifth, smoothed_b_root_fifth, stronger_b_probe,
			      kGuitarMinMidi, kGuitarMaxMidi, 0.350f, 0.401f),
		      "displayed guitar noisy smoothed residue: expected stronger later B root/fifth alias to remain");

	InstrumentState blank_after_residue = {};
	std::snprintf(blank_after_residue.label, sizeof(blank_after_residue.label), "--");
	ChordResult smoothed_am_source = make_guitar_plain_triad(9, true, 1.00f);
	std::snprintf(smoothed_am_source.label, sizeof(smoothed_am_source.label), "Am=Am7=C6");
	NoteGrid measured_am_display = {};
	set_midi(measured_am_display, 45, 1.00f);
	set_midi(measured_am_display, 57, 1.00f);
	set_midi(measured_am_display, 64, 0.33f);
	NoteGrid measured_am_analysis = {};
	set_midi(measured_am_analysis, 72, 0.09f);
	set_midi(measured_am_analysis, 73, 0.06f);
	set_midi(measured_am_analysis, 86, 0.01f);
	set_midi(measured_am_analysis, 75, 0.03f);
	set_midi(measured_am_analysis, 64, 0.30f);
	set_midi(measured_am_analysis, 56, 0.06f);
	set_midi(measured_am_analysis, 57, 1.00f);
	NoteGrid measured_am_smoothed = {};
	set_midi(measured_am_smoothed, 72, 0.09f);
	set_midi(measured_am_smoothed, 64, 0.30f);
	set_midi(measured_am_smoothed, 57, 1.00f);
	std::array<float, kNoteProbeCount> measured_am_probe = {};
	set_probe_level(measured_am_probe, 45, 1.00f);
	set_probe_level(measured_am_probe, 60, 0.447f);
	set_probe_level(measured_am_probe, 64, 0.407f);
	set_probe_level(measured_am_probe, 61, 0.043f);
	set_probe_level(measured_am_probe, 68, 0.220f);
	runner.expect(recover_clean_smoothed_plain_guitar_display(
		      blank_after_residue, smoothed_am_source, measured_am_display,
		      measured_am_analysis, measured_am_smoothed, measured_am_probe,
		      kGuitarMinMidi, kGuitarMaxMidi, 0.050f),
		      "displayed guitar clean smoothed recovery: expected measured root/fifth Am to recover");
	runner.expect(std::strcmp(blank_after_residue.label, "Am") == 0,
		      std::string("displayed guitar clean smoothed recovery: expected Am label, got `") +
			      blank_after_residue.label + "`");

	InstrumentState blocked_opposite_third = {};
	std::snprintf(blocked_opposite_third.label, sizeof(blocked_opposite_third.label), "--");
	NoteGrid opposite_third_analysis = measured_am_analysis;
	set_midi(opposite_third_analysis, 61, 0.24f);
	std::array<float, kNoteProbeCount> opposite_third_probe = measured_am_probe;
	set_probe_level(opposite_third_probe, 61, 0.40f);
	runner.expect(!recover_clean_smoothed_plain_guitar_display(
		      blocked_opposite_third, smoothed_am_source, measured_am_display,
		      opposite_third_analysis, measured_am_smoothed, opposite_third_probe,
		      kGuitarMinMidi, kGuitarMaxMidi, 0.050f),
		      "displayed guitar clean smoothed recovery: expected opposite-third evidence to block");

	InstrumentState incomplete_stronger_root_display = {};
	std::snprintf(incomplete_stronger_root_display.label,
		      sizeof(incomplete_stronger_root_display.label), "F#=F#sus4=F#dim");
	incomplete_stronger_root_display.confidence = 0.68f;
	ChordResult stronger_root_source = make_crowded_chord("F#=F#sus4=F#dim=Bpow=B");
	stronger_root_source.confidence = 0.68f;
	runner.expect(recover_stronger_later_plain_guitar_root_alias_from_source(
			      incomplete_stronger_root_display, stronger_root_source,
			      smoothed_b_root_fifth, stronger_b_probe, kGuitarMinMidi,
			      kGuitarMaxMidi),
		      "displayed guitar source rescue: expected stronger later B root/fifth alias to recover");
	runner.expect(std::strcmp(incomplete_stronger_root_display.label, "B") == 0,
		      std::string("displayed guitar source rescue: expected B label, got `") +
			      incomplete_stronger_root_display.label + "`");

	InstrumentState distorted_am_residue = {};
	std::snprintf(distorted_am_residue.label, sizeof(distorted_am_residue.label),
		      "Am=Am9=Am7=Asus2=C6");
	distorted_am_residue.confidence = 0.68f;
	NoteGrid distorted_am_display = {};
	set_pitch(distorted_am_display, 9, 1.00f);
	set_pitch(distorted_am_display, 7, 0.20f);
	NoteGrid distorted_am_analysis = distorted_am_display;
	set_pitch(distorted_am_analysis, 1, 0.34f);
	set_pitch(distorted_am_analysis, 4, 0.02f);
	set_pitch(distorted_am_analysis, 0, 0.18f);
	std::array<float, kNoteProbeCount> distorted_am_probe = {};
	set_probe_level(distorted_am_probe, 57, 1.00f);
	set_probe_level(distorted_am_probe, 61, 0.34f);
	set_probe_level(distorted_am_probe, 64, 0.02f);
	set_probe_level(distorted_am_probe, 60, 0.18f);
	runner.expect(displayed_guitar_chord_has_distorted_opposite_third_single_note_residue(
			      distorted_am_residue, distorted_am_display, distorted_am_analysis,
			      distorted_am_analysis, distorted_am_probe, kGuitarMinMidi, kGuitarMaxMidi,
			      0.424f, 0.182f),
		      "displayed guitar distorted opposite-third residue: expected Am single-note residue to suppress");

	InstrumentState distorted_dim_residue = {};
	std::snprintf(distorted_dim_residue.label, sizeof(distorted_dim_residue.label), "Edim=Em");
	distorted_dim_residue.confidence = 0.50f;
	NoteGrid distorted_dim_grid = {};
	set_pitch(distorted_dim_grid, 4, 0.10f);
	set_pitch(distorted_dim_grid, 7, 1.00f);
	set_pitch(distorted_dim_grid, 10, 0.02f);
	std::array<float, kNoteProbeCount> distorted_dim_probe = {};
	set_probe_level(distorted_dim_probe, 55, 1.00f);
	set_probe_level(distorted_dim_probe, 56, 0.08f);
	runner.expect(!displayed_guitar_chord_has_distorted_opposite_third_single_note_residue(
			      distorted_dim_residue, distorted_dim_grid, distorted_dim_grid,
			      distorted_dim_grid, distorted_dim_probe, kGuitarMinMidi, kGuitarMaxMidi,
			      0.302f, 0.040f),
		      "displayed guitar distorted opposite-third residue: expected compact diminished label to remain");

	InstrumentState distorted_e_residue = {};
	std::snprintf(distorted_e_residue.label, sizeof(distorted_e_residue.label),
		      "E7=E=A=Asus2=Asus4=Em");
	distorted_e_residue.confidence = 0.68f;
	NoteGrid distorted_e_display = {};
	set_pitch(distorted_e_display, 4, 0.29f);
	set_pitch(distorted_e_display, 8, 0.26f);
	set_pitch(distorted_e_display, 11, 0.48f);
	set_pitch(distorted_e_display, 7, 0.50f);
	NoteGrid distorted_e_analysis = distorted_e_display;
	set_pitch(distorted_e_analysis, 9, 0.42f);
	std::array<float, kNoteProbeCount> distorted_e_probe = {};
	set_probe_level(distorted_e_probe, 52, 0.29f);
	set_probe_level(distorted_e_probe, 56, 0.26f);
	set_probe_level(distorted_e_probe, 59, 0.48f);
	set_probe_level(distorted_e_probe, 55, 0.70f);
	runner.expect(displayed_guitar_chord_has_distorted_opposite_third_single_note_residue(
			      distorted_e_residue, distorted_e_display, distorted_e_analysis,
			      distorted_e_analysis, distorted_e_probe, kGuitarMinMidi, kGuitarMaxMidi,
			      0.431f, 0.379f),
		      "displayed guitar distorted opposite-third residue: expected E opposite-third residue to suppress");

	InstrumentState low_rms_sus_displayed = {};
	std::snprintf(low_rms_sus_displayed.label, sizeof(low_rms_sus_displayed.label),
		      "D=Dsus4=Gsus2=Dpow=Gpow");
	low_rms_sus_displayed.confidence = 0.70f;
	NoteGrid low_rms_sus_grid = {};
	set_pitch(low_rms_sus_grid, 2, 0.66f);
	set_pitch(low_rms_sus_grid, 7, 0.78f);
	std::array<float, kNoteProbeCount> low_rms_sus_probe = {};
	set_probe_level(low_rms_sus_probe, 62, 0.66f);
	set_probe_level(low_rms_sus_probe, 65, 0.30f);
	set_probe_level(low_rms_sus_probe, 69, 0.78f);
	runner.expect(!displayed_guitar_chord_has_distorted_opposite_third_single_note_residue(
			      low_rms_sus_displayed, low_rms_sus_grid, low_rms_sus_grid,
			      low_rms_sus_grid, low_rms_sus_probe, kGuitarMinMidi, kGuitarMaxMidi,
			      0.350f, 0.20f),
		      "displayed guitar distorted opposite-third residue: expected low-RMS sus label to remain");
	runner.expect(!displayed_guitar_chord_has_distorted_opposite_third_single_note_residue(
			      low_rms_sus_displayed, low_rms_sus_grid, low_rms_sus_grid,
			      low_rms_sus_grid, low_rms_sus_probe, kGuitarMinMidi, kGuitarMaxMidi,
			      0.387f, 0.999f),
		      "displayed guitar distorted opposite-third residue: expected clean high-mid sus label to remain");

	runner.expect(!displayed_guitar_chord_has_distorted_opposite_third_single_note_residue(
			      stronger_later_root_displayed, smoothed_b_root_fifth,
			      smoothed_b_root_fifth, smoothed_b_root_fifth, stronger_b_probe,
			      kGuitarMinMidi, kGuitarMaxMidi, 0.350f, 0.401f),
		      "displayed guitar distorted opposite-third residue: expected stronger later B root/fifth alias to remain");
}

void check_displayed_guitar_root_residue_rejects_harmonic_stack(Runner &runner)
{
	InstrumentState displayed = {};
	std::snprintf(displayed.label, sizeof(displayed.label), "G=Gmaj7");
	displayed.confidence = 0.70f;
	InstrumentState smoothed = displayed;
	smoothed.confidence = 0.60f;

	NoteGrid harmonic_stack = {};
	set_midi(harmonic_stack, 42, 0.34f);
	set_midi(harmonic_stack, 43, 1.00f);
	set_midi(harmonic_stack, 44, 0.32f);
	set_midi(harmonic_stack, 62, 0.70f);
	set_midi(harmonic_stack, 71, 0.38f);
	runner.expect(displayed_guitar_chord_has_distorted_single_note_root_residue(
			      displayed, smoothed, harmonic_stack, harmonic_stack, 0.46f),
		      "displayed guitar root residue: expected flanked low-root harmonic stack to suppress G");

	InstrumentState unflanked_displayed = {};
	std::snprintf(unflanked_displayed.label, sizeof(unflanked_displayed.label), "A#");
	unflanked_displayed.confidence = 1.00f;
	InstrumentState unflanked_smoothed = unflanked_displayed;
	unflanked_smoothed.confidence = 1.00f;
	NoteGrid unflanked_harmonic_stack = {};
	set_midi(unflanked_harmonic_stack, 46, 0.62f);
	set_midi(unflanked_harmonic_stack, 65, 1.00f);
	set_midi(unflanked_harmonic_stack, 74, 0.26f);
	runner.expect(displayed_guitar_chord_has_distorted_single_note_root_residue(
			      unflanked_displayed, unflanked_smoothed, unflanked_harmonic_stack,
			      unflanked_harmonic_stack, 0.44f),
		      "displayed guitar root residue: expected compact harmonic-only A# triad to suppress");

	InstrumentState noisy_harmonic_displayed = {};
	std::snprintf(noisy_harmonic_displayed.label, sizeof(noisy_harmonic_displayed.label), "F#");
	noisy_harmonic_displayed.confidence = 1.00f;
	InstrumentState noisy_harmonic_smoothed = noisy_harmonic_displayed;
	noisy_harmonic_smoothed.confidence = 1.00f;
	NoteGrid noisy_harmonic_display = {};
	set_midi(noisy_harmonic_display, 42, 0.62f);
	set_midi(noisy_harmonic_display, 61, 0.90f);
	set_midi(noisy_harmonic_display, 70, 0.28f);
	NoteGrid noisy_harmonic_analysis = noisy_harmonic_display;
	set_midi(noisy_harmonic_analysis, 48, 0.16f);
	set_midi(noisy_harmonic_analysis, 50, 0.14f);
	runner.expect(displayed_guitar_chord_has_distorted_single_note_root_residue(
			      noisy_harmonic_displayed, noisy_harmonic_smoothed, noisy_harmonic_display,
			      noisy_harmonic_analysis, 0.46f),
		      "displayed guitar root residue: expected noisy high-RMS harmonic-only F# triad to suppress");

	NoteGrid played_voicing = {};
	set_midi(played_voicing, 42, 0.12f);
	set_midi(played_voicing, 43, 0.95f);
	set_midi(played_voicing, 44, 0.12f);
	set_midi(played_voicing, 47, 0.58f);
	set_midi(played_voicing, 50, 0.64f);
	runner.expect(!displayed_guitar_chord_has_distorted_single_note_root_residue(
			      displayed, smoothed, played_voicing, played_voicing, 0.46f),
		      "displayed guitar root residue: expected nearby G-B-D voicing to remain valid");

	NoteGrid layered_played_voicing = {};
	set_midi(layered_played_voicing, 43, 0.30f);
	set_midi(layered_played_voicing, 55, 0.62f);
	set_midi(layered_played_voicing, 59, 0.50f);
	set_midi(layered_played_voicing, 62, 0.50f);
	set_midi(layered_played_voicing, 71, 0.30f);
	runner.expect(!displayed_guitar_chord_has_distorted_single_note_root_residue(
			      displayed, smoothed, layered_played_voicing, layered_played_voicing,
			      0.46f),
		      "displayed guitar root residue: expected higher G-B-D voicing to remain valid");
}

void check_supported_guitar_candidate_alias_merge(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "D=Bm");
	state.confidence = 0.55f;
	ChordResult source = make_crowded_chord("D=Bm=D6=Bm7");
	source.root = 2;
	source.confidence = 0.62f;

	NoteGrid display_grid = {};
	set_pitch(display_grid, 2, 0.88f);
	set_pitch(display_grid, 6, 0.74f);
	set_pitch(display_grid, 9, 0.69f);
	set_pitch(display_grid, 11, 0.64f);
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 2, 0.91f);
	set_pitch(analysis_grid, 6, 0.80f);
	set_pitch(analysis_grid, 9, 0.71f);
	set_pitch(analysis_grid, 11, 0.67f);

	append_supported_guitar_candidate_aliases_to_display(state, source,
							     display_grid, analysis_grid);
	runner.expect(chord_label_has_exact_component(state.label, "D6"),
		      std::string("supported guitar alias merge: expected D6 appended, got `") +
			      state.label + "`");
	runner.expect(chord_label_has_exact_component(state.label, "Bm7"),
		      std::string("supported guitar alias merge: expected Bm7 appended, got `") +
			      state.label + "`");
	runner.expect(state.confidence >= source.confidence,
		      "supported guitar alias merge: expected confidence updated from source");

	InstrumentState weak_minor_state = {};
	std::snprintf(weak_minor_state.label, sizeof(weak_minor_state.label), "A#m");
	weak_minor_state.confidence = 0.52f;
	ChordResult weak_minor_source = make_crowded_chord("A#m=A#m7=C#6");
	weak_minor_source.root = 10;
	weak_minor_source.confidence = 0.63f;
	NoteGrid weak_minor_display = {};
	set_pitch(weak_minor_display, 10, 0.22f);
	set_pitch(weak_minor_display, 1, 0.20f);
	set_pitch(weak_minor_display, 5, 0.18f);
	NoteGrid weak_minor_analysis = weak_minor_display;
	std::array<float, kNoteProbeCount> weak_minor_powers = {};
	set_probe_level(weak_minor_powers, 46, 1.00f);
	set_probe_level(weak_minor_powers, 49, 0.80f);
	set_probe_level(weak_minor_powers, 53, 0.70f);
	set_probe_level(weak_minor_powers, 56, 0.16f);
	append_supported_guitar_candidate_aliases_to_display(
		weak_minor_state, weak_minor_source, weak_minor_display, weak_minor_analysis,
		&weak_minor_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(weak_minor_state.label, "A#m7"),
		      std::string("supported guitar alias merge: expected weak probe-backed A#m7, got `") +
			      weak_minor_state.label + "`");
	runner.expect(chord_label_has_exact_component(weak_minor_state.label, "C#6"),
		      std::string("supported guitar alias merge: expected equivalent C#6 partner, got `") +
			      weak_minor_state.label + "`");

	InstrumentState post_prune_state = {};
	std::snprintf(post_prune_state.label, sizeof(post_prune_state.label), "A#m=A#m7=C#6");
	post_prune_state.confidence = 0.60f;
	prune_crowded_guitar_display_label(post_prune_state, weak_minor_display, weak_minor_analysis);
	runner.expect(!chord_label_has_exact_component(post_prune_state.label, "A#m7") &&
			      !chord_label_has_exact_component(post_prune_state.label, "C#6"),
		      std::string("supported guitar alias merge: expected prune to remove weak-grid extensions, got `") +
			      post_prune_state.label + "`");
	append_probe_supported_guitar_source_extension_aliases_after_prune(
		post_prune_state, weak_minor_source, weak_minor_display, weak_minor_analysis,
		weak_minor_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(post_prune_state.label, "A#m7"),
		      std::string("supported guitar alias merge: expected post-prune A#m7 recovery, got `") +
			      post_prune_state.label + "`");
	runner.expect(chord_label_has_exact_component(post_prune_state.label, "C#6"),
		      std::string("supported guitar alias merge: expected post-prune C#6 recovery, got `") +
			      post_prune_state.label + "`");

	InstrumentState weak_extension_state = {};
	std::snprintf(weak_extension_state.label, sizeof(weak_extension_state.label), "A#m");
	weak_extension_state.confidence = 0.52f;
	std::array<float, kNoteProbeCount> weak_extension_powers = weak_minor_powers;
	set_probe_level(weak_extension_powers, 56, 0.07f);
	append_supported_guitar_candidate_aliases_to_display(
		weak_extension_state, weak_minor_source, weak_minor_display, weak_minor_analysis,
		&weak_extension_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(weak_extension_state.label, "A#m7"),
		      std::string("supported guitar alias merge: expected weak seventh pruned, got `") +
			      weak_extension_state.label + "`");
	runner.expect(!chord_label_has_exact_component(weak_extension_state.label, "C#6"),
		      std::string("supported guitar alias merge: expected weak equivalent sixth pruned, got `") +
			      weak_extension_state.label + "`");
	InstrumentState weak_post_prune_state = {};
	std::snprintf(weak_post_prune_state.label, sizeof(weak_post_prune_state.label), "A#m");
	weak_post_prune_state.confidence = 0.60f;
	append_probe_supported_guitar_source_extension_aliases_after_prune(
		weak_post_prune_state, weak_minor_source, weak_minor_display, weak_minor_analysis,
		weak_extension_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(weak_post_prune_state.label, "A#m7"),
		      std::string("supported guitar alias merge: expected weak post-prune seventh protected, got `") +
			      weak_post_prune_state.label + "`");
	runner.expect(!chord_label_has_exact_component(weak_post_prune_state.label, "C#6"),
		      std::string("supported guitar alias merge: expected weak post-prune sixth protected, got `") +
			      weak_post_prune_state.label + "`");

	InstrumentState protected_state = {};
	std::snprintf(protected_state.label, sizeof(protected_state.label), "D");
	protected_state.confidence = 0.55f;
	ChordResult unsupported = make_crowded_chord("D=Dmaj7");
	unsupported.root = 2;
	unsupported.confidence = 0.62f;
	NoteGrid triad_grid = {};
	set_pitch(triad_grid, 2, 0.90f);
	set_pitch(triad_grid, 6, 0.76f);
	set_pitch(triad_grid, 9, 0.70f);

	append_supported_guitar_candidate_aliases_to_display(protected_state, unsupported,
							     triad_grid, triad_grid);
	runner.expect(!chord_label_has_exact_component(protected_state.label, "Dmaj7"),
		      std::string("supported guitar alias merge: expected missing maj7 tone pruned, got `") +
			      protected_state.label + "`");

	InstrumentState probe_major_seventh_state = {};
	std::snprintf(probe_major_seventh_state.label, sizeof(probe_major_seventh_state.label), "D");
	probe_major_seventh_state.confidence = 0.58f;
	ChordResult probe_major_seventh_source = make_crowded_chord("D=Dmaj7");
	probe_major_seventh_source.root = 2;
	probe_major_seventh_source.confidence = 0.64f;
	std::array<float, kNoteProbeCount> probe_major_seventh_powers = {};
	set_probe_level(probe_major_seventh_powers, 50, 0.82f);
	set_probe_level(probe_major_seventh_powers, 54, 0.60f);
	set_probe_level(probe_major_seventh_powers, 57, 0.55f);
	set_probe_level(probe_major_seventh_powers, 61, 0.24f);

	append_supported_guitar_candidate_aliases_to_display(
		probe_major_seventh_state, probe_major_seventh_source, triad_grid, triad_grid,
		&probe_major_seventh_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(probe_major_seventh_state.label, "Dmaj7"),
		      std::string("supported guitar alias merge: expected probe-backed Dmaj7 appended, got `") +
			      probe_major_seventh_state.label + "`");

	InstrumentState dominant_conflict_state = {};
	std::snprintf(dominant_conflict_state.label, sizeof(dominant_conflict_state.label), "D");
	dominant_conflict_state.confidence = 0.58f;
	std::array<float, kNoteProbeCount> dominant_conflict_powers = probe_major_seventh_powers;
	set_probe_level(dominant_conflict_powers, 60, 0.34f);
	append_supported_guitar_candidate_aliases_to_display(
		dominant_conflict_state, probe_major_seventh_source, triad_grid, triad_grid,
		&dominant_conflict_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(dominant_conflict_state.label, "Dmaj7"),
		      std::string("supported guitar alias merge: expected flat-seventh conflict protected, got `") +
			      dominant_conflict_state.label + "`");

	InstrumentState clean_primary_state = {};
	std::snprintf(clean_primary_state.label, sizeof(clean_primary_state.label), "C");
	clean_primary_state.confidence = 0.64f;
	ChordResult relative_minor = make_crowded_chord("C=Em");
	relative_minor.root = 0;
	relative_minor.confidence = 0.64f;
	NoteGrid clean_display = {};
	set_pitch(clean_display, 0, 0.90f);
	set_pitch(clean_display, 4, 0.82f);
	set_pitch(clean_display, 7, 0.74f);
	NoteGrid analysis_with_relative_minor = clean_display;
	set_pitch(analysis_with_relative_minor, 11, 0.35f);

	append_supported_guitar_candidate_aliases_to_display(clean_primary_state, relative_minor,
							     clean_display,
							     analysis_with_relative_minor);
	runner.expect(std::strcmp(clean_primary_state.label, "C") == 0,
		      std::string("supported guitar alias merge: expected clean C primary protected, got `") +
			      clean_primary_state.label + "`");
}

void check_visible_root_fifth_power_alias_survives_probe_third_leak(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "C=Cadd9=Am=Cmaj7");
	state.confidence = 0.52f;

	NoteGrid display_grid = {};
	set_midi(display_grid, 48, 0.82f);
	set_midi(display_grid, 52, 0.46f);
	set_midi(display_grid, 55, 0.74f);

	NoteGrid analysis_grid = {};
	set_midi(analysis_grid, 48, 0.78f);
	set_midi(analysis_grid, 52, 0.16f);
	set_midi(analysis_grid, 55, 0.66f);

	append_visible_root_fifth_guitar_power_aliases_after_prune(state, display_grid,
								   analysis_grid);
	runner.expect(chord_label_has_exact_component(state.label, "Cpow"),
		      std::string("visible root/fifth power alias: expected Cpow recovery, got `") +
			      state.label + "`");
	runner.expect(std::strncmp(state.label, "C=", 2) == 0,
		      std::string("visible root/fifth power alias: expected primary label unchanged, got `") +
			      state.label + "`");

	InstrumentState smoothed_recovery = {};
	std::snprintf(smoothed_recovery.label, sizeof(smoothed_recovery.label), "Am=Am7=C6=Fmaj7=C=C7");
	smoothed_recovery.confidence = 0.52f;

	NoteGrid raw_display_grid = {};
	set_midi(raw_display_grid, 45, 1.00f);
	set_midi(raw_display_grid, 48, 0.87f);
	set_midi(raw_display_grid, 52, 0.56f);
	set_midi(raw_display_grid, 57, 0.87f);

	NoteGrid smoothed_display_grid = raw_display_grid;
	set_midi(smoothed_display_grid, 43, 0.22f);
	set_midi(smoothed_display_grid, 46, 0.23f);

	NoteGrid noisy_analysis_grid = smoothed_display_grid;
	set_midi(noisy_analysis_grid, 51, 0.04f);
	set_midi(noisy_analysis_grid, 53, 0.01f);

	append_visible_root_fifth_guitar_power_aliases_after_prune(
		smoothed_recovery, raw_display_grid, noisy_analysis_grid);
	runner.expect(!chord_label_has_exact_component(smoothed_recovery.label, "Cpow"),
		      std::string("visible root/fifth power alias: expected missing display fifth protected, got `") +
			      smoothed_recovery.label + "`");
	append_visible_root_fifth_guitar_power_aliases_after_prune(
		smoothed_recovery, smoothed_display_grid, noisy_analysis_grid);
	runner.expect(chord_label_has_exact_component(smoothed_recovery.label, "Cpow"),
		      std::string("visible root/fifth power alias: expected smoothed-grid Cpow recovery, got `") +
			      smoothed_recovery.label + "`");

	InstrumentState dense_minor_diminished = {};
	std::snprintf(dense_minor_diminished.label, sizeof(dense_minor_diminished.label),
		      "Am=Am7=Am6=Adim=Adim7=C6=Dpow=F#m7b5");
	NoteGrid dense_display_grid = {};
	set_midi(dense_display_grid, 45, 1.00f);
	set_midi(dense_display_grid, 52, 1.00f);
	set_midi(dense_display_grid, 60, 0.95f);
	NoteGrid dense_analysis_grid = dense_display_grid;
	append_visible_root_fifth_guitar_power_aliases_after_prune(
		dense_minor_diminished, dense_display_grid, dense_analysis_grid);
	runner.expect(chord_label_has_exact_component(dense_minor_diminished.label, "Apow"),
		      std::string("visible root/fifth power alias: expected dense minor/diminished Apow recovery, got `") +
			      dense_minor_diminished.label + "`");
}

void check_supported_guitar_display_extension_aliases(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "Gmaj7=G=Bm=Gmaj9");
	state.confidence = 0.58f;
	NoteGrid display_grid = {};
	for (int pitch_class : {2, 6, 7, 8, 9, 11})
		set_pitch(display_grid, pitch_class, 0.70f);
	NoteGrid analysis_grid = display_grid;

	append_supported_guitar_display_extension_aliases(state, display_grid, analysis_grid);
	runner.expect(chord_label_has_exact_component(state.label, "Gadd9"),
		      std::string("supported guitar display extensions: expected Gadd9 appended, got `") +
			      state.label + "`");
	runner.expect(chord_label_has_exact_component(state.label, "Bm7"),
		      std::string("supported guitar display extensions: expected Bm7 appended, got `") +
			      state.label + "`");
	runner.expect(!chord_label_has_exact_component(state.label, "Bm6"),
		      std::string("supported guitar display extensions: expected alias cap before Bm6, got `") +
			      state.label + "`");

	InstrumentState triad_state = {};
	std::snprintf(triad_state.label, sizeof(triad_state.label), "D");
	triad_state.confidence = 0.62f;
	NoteGrid triad_grid = {};
	set_pitch(triad_grid, 2, 0.86f);
	set_pitch(triad_grid, 6, 0.74f);
	set_pitch(triad_grid, 9, 0.69f);

	append_supported_guitar_display_extension_aliases(triad_state, triad_grid, triad_grid);
	runner.expect(std::strcmp(triad_state.label, "D") == 0,
		      std::string("supported guitar display extensions: expected missing extension tones ignored, got `") +
			      triad_state.label + "`");

	char small[7] = "C";
	append_chord_label_component(small, sizeof(small), "Dmaj7", 5);
	runner.expect(std::strcmp(small, "C") == 0,
		      std::string("chord label append: expected partial component skipped, got `") +
			      small + "`");
}

void check_measured_final_guitar_dominant_seventh_promotion(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "C=C7");
	NoteGrid display_grid = {};
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 10, 0.52f); // C7 flat seventh
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 52, 1.00f);
	set_probe_level(powers, 58, 0.263f); // A#3 flat seventh, just inside bound
	promote_measured_final_same_root_extension_label(
		state, display_grid, analysis_grid, powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(std::strcmp(state.label, "C7=C") == 0,
		      std::string("measured final guitar seventh: expected C7 promoted at raw boundary, got `") +
			      state.label + "`");

	InstrumentState protected_state = {};
	std::snprintf(protected_state.label, sizeof(protected_state.label), "C=C7");
	set_probe_level(powers, 58, 0.261f); // just below the measured floor
	promote_measured_final_same_root_extension_label(
		protected_state, display_grid, analysis_grid, powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(std::strcmp(protected_state.label, "C=C7") == 0,
		      std::string("measured final guitar seventh: expected sub-boundary C7 protected, got `") +
			      protected_state.label + "`");
}

void check_analysis_complete_guitar_display_major_seventh_aliases(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "A#");
	state.confidence = 0.58f;
	NoteGrid display_grid = {};
	set_pitch(display_grid, 10, 0.86f);
	set_pitch(display_grid, 2, 0.74f);
	set_pitch(display_grid, 5, 0.69f);
	NoteGrid analysis_grid = display_grid;
	set_pitch(analysis_grid, 9, 0.36f);

	append_analysis_complete_guitar_display_major_seventh_aliases(state, display_grid,
								      analysis_grid);
	runner.expect(chord_label_has_exact_component(state.label, "A#maj7"),
		      std::string("analysis-complete guitar display maj7: expected A#maj7 appended, got `") +
			      state.label + "`");

	InstrumentState dominant_conflict = {};
	std::snprintf(dominant_conflict.label, sizeof(dominant_conflict.label), "A#");
	dominant_conflict.confidence = 0.58f;
	NoteGrid dominant_analysis_grid = analysis_grid;
	set_pitch(dominant_analysis_grid, 8, 0.34f);

	append_analysis_complete_guitar_display_major_seventh_aliases(
		dominant_conflict, display_grid, dominant_analysis_grid);
	runner.expect(!chord_label_has_exact_component(dominant_conflict.label, "A#maj7"),
		      std::string("analysis-complete guitar display maj7: expected flat seventh conflict protected, got `") +
			      dominant_conflict.label + "`");

	InstrumentState missing_seventh = {};
	std::snprintf(missing_seventh.label, sizeof(missing_seventh.label), "A#");
	missing_seventh.confidence = 0.58f;

	append_analysis_complete_guitar_display_major_seventh_aliases(missing_seventh, display_grid,
								      display_grid);
	runner.expect(!chord_label_has_exact_component(missing_seventh.label, "A#maj7"),
		      std::string("analysis-complete guitar display maj7: expected missing seventh ignored, got `") +
			      missing_seventh.label + "`");

	InstrumentState crowded = {};
	std::snprintf(crowded.label, sizeof(crowded.label), "B=G#m7=Emaj9=G#m9=Bdim=Epow");
	crowded.confidence = 0.58f;
	NoteGrid crowded_grid = {};
	set_pitch(crowded_grid, 11, 0.72f);
	set_pitch(crowded_grid, 3, 0.54f);
	set_pitch(crowded_grid, 6, 0.50f);
	set_pitch(crowded_grid, 10, 0.34f);

	append_analysis_complete_guitar_display_major_seventh_aliases(crowded, crowded_grid,
								      crowded_grid);
	runner.expect(!chord_label_has_exact_component(crowded.label, "Bmaj7"),
		      std::string("analysis-complete guitar display maj7: expected crowded label protected, got `") +
			      crowded.label + "`");
}

void check_analysis_complete_guitar_source_dominant_seventh_aliases_after_prune(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "Cm=Cm7=D#6");
	state.confidence = 0.58f;
	ChordResult source = make_crowded_chord("Cm=Cm7=D#6=D#7");
	source.root = 0;
	source.confidence = 0.66f;
	NoteGrid display_grid = {};
	set_pitch(display_grid, 3, 0.58f);
	set_pitch(display_grid, 1, 0.96f);
	set_pitch(display_grid, 0, 0.38f);
	NoteGrid analysis_grid = display_grid;
	set_pitch(analysis_grid, 7, 0.40f);
	set_pitch(analysis_grid, 10, 0.07f);

	append_analysis_complete_guitar_source_dominant_seventh_aliases_after_prune(
		state, source, display_grid, analysis_grid);
	runner.expect(chord_label_has_exact_component(state.label, "D#7"),
		      std::string("analysis-complete guitar source 7: expected D#7 appended, got `") +
			      state.label + "`");

	InstrumentState major_seventh_conflict = {};
	std::snprintf(major_seventh_conflict.label, sizeof(major_seventh_conflict.label), "D#");
	major_seventh_conflict.confidence = 0.58f;
	NoteGrid conflict_grid = analysis_grid;
	set_pitch(conflict_grid, 2, 0.80f);

	append_analysis_complete_guitar_source_dominant_seventh_aliases_after_prune(
		major_seventh_conflict, source, display_grid, conflict_grid);
	runner.expect(!chord_label_has_exact_component(major_seventh_conflict.label, "D#7"),
		      std::string("analysis-complete guitar source 7: expected major-seventh conflict protected, got `") +
			      major_seventh_conflict.label + "`");

	InstrumentState hidden_seventh = {};
	std::snprintf(hidden_seventh.label, sizeof(hidden_seventh.label), "D#");
	hidden_seventh.confidence = 0.58f;
	NoteGrid hidden_display = {};
	set_pitch(hidden_display, 3, 0.58f);
	set_pitch(hidden_display, 7, 0.40f);
	set_pitch(hidden_display, 10, 0.35f);
	NoteGrid hidden_analysis = hidden_display;
	set_pitch(hidden_analysis, 1, 0.80f);

	append_analysis_complete_guitar_source_dominant_seventh_aliases_after_prune(
		hidden_seventh, source, hidden_display, hidden_analysis);
	runner.expect(!chord_label_has_exact_component(hidden_seventh.label, "D#7"),
		      std::string("analysis-complete guitar source 7: expected hidden flat seventh ignored, got `") +
			      hidden_seventh.label + "`");

	InstrumentState crowded = {};
	std::snprintf(crowded.label, sizeof(crowded.label), "D#=Cm7=D#6=Gdim=A#pow=F#");
	crowded.confidence = 0.58f;

	append_analysis_complete_guitar_source_dominant_seventh_aliases_after_prune(
		crowded, source, display_grid, analysis_grid);
	runner.expect(!chord_label_has_exact_component(crowded.label, "D#7"),
		      std::string("analysis-complete guitar source 7: expected crowded label protected, got `") +
			      crowded.label + "`");
}

void check_probe_supported_guitar_source_dominant_seventh_aliases_after_prune(Runner &runner)
{
	InstrumentState gaps_source_backed = {};
	std::snprintf(gaps_source_backed.label, sizeof(gaps_source_backed.label),
		      "E=Esus2=Bsus4=Eadd9=Esus4=B=A#pow=A#=E7=Emaj7=E6=C#m7=Epow=Bpow");
	gaps_source_backed.confidence = 0.68f;
	ChordResult gaps_source = make_crowded_chord(
		"E=Esus2=Bsus4=Eadd9=Esus4=E7=Emaj7=E6=B=C#m7=A#pow=A#=A#7");
	gaps_source.root = 4;
	gaps_source.confidence = 0.68f;
	NoteGrid gaps_display_grid = {};
	set_pitch(gaps_display_grid, 4, 0.80f);
	set_pitch(gaps_display_grid, 5, 1.00f);
	set_pitch(gaps_display_grid, 6, 0.83f);
	set_pitch(gaps_display_grid, 8, 0.15f);
	set_pitch(gaps_display_grid, 9, 0.45f);
	set_pitch(gaps_display_grid, 10, 0.55f);
	set_pitch(gaps_display_grid, 11, 0.40f);
	NoteGrid gaps_analysis_grid = {};
	set_pitch(gaps_analysis_grid, 4, 0.79f);
	set_pitch(gaps_analysis_grid, 5, 1.00f);
	set_pitch(gaps_analysis_grid, 6, 0.80f);
	set_pitch(gaps_analysis_grid, 8, 0.23f);
	set_pitch(gaps_analysis_grid, 9, 0.43f);
	set_pitch(gaps_analysis_grid, 10, 0.55f);
	set_pitch(gaps_analysis_grid, 11, 0.38f);
	std::array<float, kNoteProbeCount> gaps_powers = {};
	set_probe_level(gaps_powers, 46, 0.55f);
	set_probe_level(gaps_powers, 50, 0.24f);
	set_probe_level(gaps_powers, 53, 1.00f);
	set_probe_level(gaps_powers, 56, 0.22f);

	append_probe_supported_guitar_source_dominant_seventh_aliases_after_prune(
		gaps_source_backed, gaps_source, gaps_display_grid, gaps_analysis_grid,
		gaps_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(gaps_source_backed.label, "A#7"),
		      std::string("probe-supported guitar source 7: expected A#7 recovered, got `") +
			      gaps_source_backed.label + "`");

	InstrumentState missing_display_root = {};
	std::snprintf(missing_display_root.label, sizeof(missing_display_root.label),
		      "E=Esus2=Bsus4=Eadd9");
	missing_display_root.confidence = 0.68f;
	append_probe_supported_guitar_source_dominant_seventh_aliases_after_prune(
		missing_display_root, gaps_source, gaps_display_grid, gaps_analysis_grid,
		gaps_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(missing_display_root.label, "A#7"),
		      std::string("probe-supported guitar source 7: expected same-root display label required, got `") +
			      missing_display_root.label + "`");

	InstrumentState clean_major = {};
	std::snprintf(clean_major.label, sizeof(clean_major.label), "F#=F#maj7");
	clean_major.confidence = 1.00f;
	ChordResult clean_source = make_crowded_chord("F#7");
	clean_source.root = 6;
	clean_source.confidence = 1.00f;
	NoteGrid clean_display_grid = {};
	set_pitch(clean_display_grid, 1, 0.12f);
	set_pitch(clean_display_grid, 6, 0.34f);
	set_pitch(clean_display_grid, 10, 0.18f);
	NoteGrid clean_analysis_grid = {};
	set_pitch(clean_analysis_grid, 1, 0.43f);
	set_pitch(clean_analysis_grid, 6, 1.00f);
	set_pitch(clean_analysis_grid, 10, 0.60f);
	std::array<float, kNoteProbeCount> clean_powers = {};
	set_probe_level(clean_powers, 42, 1.00f);
	set_probe_level(clean_powers, 46, 0.53f);
	set_probe_level(clean_powers, 49, 0.35f);

	append_probe_supported_guitar_source_dominant_seventh_aliases_after_prune(
		clean_major, clean_source, clean_display_grid, clean_analysis_grid,
		clean_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(clean_major.label, "F#7"),
		      std::string("probe-supported guitar source 7: expected missing flat seventh protected, got `") +
			      clean_major.label + "`");
}

void check_ambiguous_guitar_power_quality_keeps_both_plain_aliases(Runner &runner)
{
	ChordResult ambiguous = make_crowded_chord("Am=Apow");
	ambiguous.root = 9;
	NoteGrid power_grid = {};
	set_pitch(power_grid, 9, 1.00f);
	set_pitch(power_grid, 4, 0.52f);
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 45, 0.40f);
	set_probe_level(powers, 52, 0.32f);

	append_guitar_probe_opposite_quality_aliases(ambiguous, power_grid, powers,
						     kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(ambiguous.label, "A"),
		      std::string("ambiguous guitar power quality: expected opposite major alias, got `") +
			      ambiguous.label + "`");
	runner.expect(chord_label_has_exact_component(ambiguous.label, "Am"),
		      std::string("ambiguous guitar power quality: expected existing minor alias kept, got `") +
			      ambiguous.label + "`");

	ChordResult protected_major = make_crowded_chord("C=Cpow");
	protected_major.root = 0;
	NoteGrid major_grid = {};
	set_pitch(major_grid, 0, 1.00f);
	set_pitch(major_grid, 4, 0.62f);
	set_pitch(major_grid, 7, 0.55f);
	std::array<float, kNoteProbeCount> protected_powers = {};
	set_probe_level(protected_powers, 48, 0.40f);
	set_probe_level(protected_powers, 52, 0.30f);
	set_probe_level(protected_powers, 55, 0.28f);

	append_guitar_probe_opposite_quality_aliases(protected_major, major_grid,
						     protected_powers, kGuitarMinMidi,
						     kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(protected_major.label, "Cm"),
			      std::string("ambiguous guitar power quality: expected clear major triad protected, got `") +
			      protected_major.label + "`");

	ChordResult power_only = make_crowded_chord("A=Apow");
	power_only.root = 9;
	NoteGrid power_only_grid = {};
	set_pitch(power_only_grid, 9, 1.00f);
	set_pitch(power_only_grid, 4, 0.55f);
	std::array<float, kNoteProbeCount> power_only_powers = {};
	set_probe_level(power_only_powers, 45, 0.48f);
	set_probe_level(power_only_powers, 52, 0.36f);

	append_guitar_power_quality_candidates(power_only, power_only_grid,
					       power_only_powers, kGuitarMinMidi,
					       kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(power_only.label, "A"),
		      std::string("ambiguous guitar power quality: expected major alias kept, got `") +
			      power_only.label + "`");
	runner.expect(chord_label_has_exact_component(power_only.label, "Am"),
		      std::string("ambiguous guitar power quality: expected minor alias appended, got `") +
			      power_only.label + "`");
	runner.expect(chord_label_has_exact_component(power_only.label, "Apow"),
		      std::string("ambiguous guitar power quality: expected power alias kept, got `") +
			      power_only.label + "`");

	ChordResult clear_power_major = make_crowded_chord("C=Cpow");
	clear_power_major.root = 0;
	append_guitar_power_quality_candidates(clear_power_major, major_grid,
					       protected_powers, kGuitarMinMidi,
					       kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(clear_power_major.label, "Cm"),
		      std::string("ambiguous guitar power quality: expected clear major power alias protected, got `") +
			      clear_power_major.label + "`");
}

void check_display_guitar_power_opposite_quality_alias(Runner &runner)
{
	InstrumentState display = {};
	std::snprintf(display.label, sizeof(display.label),
		      "Dm=D#maj7=D#=Dpow=Cm=D#6=Cm6=Adim=Adim7=D#pow");
	display.confidence = 0.50f;

	NoteGrid display_grid = {};
	set_pitch(display_grid, 0, 0.30f);
	set_pitch(display_grid, 2, 0.93f);
	set_pitch(display_grid, 3, 0.60f);
	set_pitch(display_grid, 9, 1.00f);
	set_pitch(display_grid, 10, 0.62f);
	set_pitch(display_grid, 11, 0.70f);
	NoteGrid analysis_grid = {};
	set_pitch(analysis_grid, 0, 0.20f);
	set_pitch(analysis_grid, 2, 1.00f);
	set_pitch(analysis_grid, 3, 0.40f);
	set_pitch(analysis_grid, 7, 0.16f);
	set_pitch(analysis_grid, 9, 0.93f);
	set_pitch(analysis_grid, 10, 0.50f);
	set_pitch(analysis_grid, 11, 0.60f);

	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 50, 0.34f);
	set_probe_level(powers, 53, 0.11f);
	set_probe_level(powers, 54, 0.15f);
	set_probe_level(powers, 57, 1.00f);

	append_display_guitar_power_opposite_quality_aliases(
		display, display_grid, analysis_grid, powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(display.label, "D"),
		      std::string("display guitar power opposite quality: expected D alias, got `") +
			      display.label + "`");
	runner.expect(chord_label_has_exact_component(display.label, "Dm"),
		      std::string("display guitar power opposite quality: expected Dm preserved, got `") +
			      display.label + "`");
	runner.expect(chord_label_has_exact_component(display.label, "Dpow"),
		      std::string("display guitar power opposite quality: expected Dpow preserved, got `") +
			      display.label + "`");

	InstrumentState protected_minor = display;
	std::snprintf(protected_minor.label, sizeof(protected_minor.label), "%s", "Dm");
	append_display_guitar_power_opposite_quality_aliases(
		protected_minor, display_grid, analysis_grid, powers, kGuitarMinMidi,
		kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(protected_minor.label, "D"),
		      std::string("display guitar power opposite quality: expected missing power anchor blocked, got `") +
			      protected_minor.label + "`");
}

void check_compact_guitar_power_raw_profile_third_aliases(Runner &runner)
{
	InstrumentState measured_major = {};
	std::snprintf(measured_major.label, sizeof(measured_major.label),
		      "E=Esus4=Edim=Apow=Emaj7");
	measured_major.confidence = 0.68f;
	NoteGrid major_display_grid = {};
	set_pitch(major_display_grid, 9, 1.00f);
	set_pitch(major_display_grid, 4, 0.91f);
	set_pitch(major_display_grid, 11, 0.34f);
	NoteGrid major_analysis_grid = {};
	for (int pitch_class : {3, 4, 5, 7, 8, 9, 10, 11})
		set_pitch(major_analysis_grid, pitch_class, pitch_class == 9 ? 1.00f : 0.24f);
	std::array<float, kNoteProbeCount> major_powers = {};
	set_probe_level(major_powers, 45, 1.000f);
	set_probe_level(major_powers, 49, 0.015f);
	set_probe_level(major_powers, 52, 0.665f);

	bool major_minor = false;
	float major_score = 0.0f;
	runner.expect(compact_guitar_raw_profile_third_quality(
			      major_display_grid, major_analysis_grid, major_powers,
			      kGuitarMinMidi, kGuitarMaxMidi, 9, false, major_minor,
			      major_score) &&
		      !major_minor,
		      std::string("compact guitar power raw-profile predicate: expected A major, "
				  "root=") +
			      std::to_string(strongest_probe_pitch_class_level(
				      major_powers, 9, kGuitarMinMidi, kGuitarMaxMidi)) +
			      " third=" +
			      std::to_string(strongest_probe_pitch_class_level(
				      major_powers, 1, kGuitarMinMidi, kGuitarMaxMidi)) +
			      " fifth=" +
			      std::to_string(strongest_probe_pitch_class_level(
				      major_powers, 4, kGuitarMinMidi, kGuitarMaxMidi)) +
			      " display=" + std::to_string(note_grid_pitch_active(major_display_grid, 9)) +
			      "/" + std::to_string(note_grid_pitch_active(major_display_grid, 4)) +
			      " analysis=" + std::to_string(note_grid_pitch_active(major_analysis_grid, 9)) +
			      "/" + std::to_string(note_grid_pitch_active(major_analysis_grid, 4)));

	append_compact_guitar_power_raw_profile_aliases_to_display(
		measured_major, major_display_grid, major_analysis_grid, major_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(measured_major.label, "A"),
		      std::string("compact guitar power raw-profile display: expected A alias, got `") +
			      measured_major.label + "`");

	InstrumentState measured_minor = {};
	std::snprintf(measured_minor.label, sizeof(measured_minor.label), "--");
	NoteGrid minor_display_grid = {};
	set_pitch(minor_display_grid, 10, 0.21f);
	set_pitch(minor_display_grid, 5, 1.00f);
	NoteGrid minor_analysis_grid = {};
	set_pitch(minor_analysis_grid, 1, 0.01f);
	set_pitch(minor_analysis_grid, 5, 1.00f);
	set_pitch(minor_analysis_grid, 8, 0.01f);
	set_pitch(minor_analysis_grid, 10, 0.16f);
	std::array<float, kNoteProbeCount> minor_powers = {};
	set_probe_level(minor_powers, 46, 0.195f);
	set_probe_level(minor_powers, 49, 0.007f);
	set_probe_level(minor_powers, 50, 0.005f);
	set_probe_level(minor_powers, 53, 1.000f);

	bool minor_is_minor = false;
	float minor_score = 0.0f;
	runner.expect(compact_guitar_raw_profile_third_quality(
			      minor_display_grid, minor_analysis_grid, minor_powers,
			      kGuitarMinMidi, kGuitarMaxMidi, 10, true, minor_is_minor,
			      minor_score) &&
		      minor_is_minor,
		      std::string("compact guitar root-fifth raw-profile predicate: expected A#m, "
				  "root=") +
			      std::to_string(strongest_probe_pitch_class_level(
				      minor_powers, 10, kGuitarMinMidi, kGuitarMaxMidi)) +
			      " third=" +
			      std::to_string(strongest_probe_pitch_class_level(
				      minor_powers, 1, kGuitarMinMidi, kGuitarMaxMidi)) +
			      " fifth=" +
			      std::to_string(strongest_probe_pitch_class_level(
				      minor_powers, 5, kGuitarMinMidi, kGuitarMaxMidi)) +
			      " display=" + std::to_string(note_grid_pitch_active(minor_display_grid, 10)) +
			      "/" + std::to_string(note_grid_pitch_active(minor_display_grid, 5)) +
			      " analysis=" + std::to_string(note_grid_pitch_active(minor_analysis_grid, 10)) +
			      "/" + std::to_string(note_grid_pitch_active(minor_analysis_grid, 5)) +
			      "/" + std::to_string(note_grid_pitch_active(minor_analysis_grid, 1)));

	recover_compact_guitar_root_fifth_raw_profile_chord(
		measured_minor, minor_display_grid, minor_analysis_grid, minor_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(measured_minor.label, "A#m"),
		      std::string("compact guitar root-fifth raw-profile display: expected A#m alias, got `") +
			      measured_minor.label + "`");

	InstrumentState crowded_power = {};
	std::snprintf(crowded_power.label, sizeof(crowded_power.label),
		      "E=Esus4=Asus2=Edim=Apow=Emaj7");
	crowded_power.confidence = 0.68f;
	NoteGrid crowded_display_grid = {};
	set_pitch(crowded_display_grid, 4, 1.00f);
	set_pitch(crowded_display_grid, 9, 0.93f);
	set_pitch(crowded_display_grid, 11, 0.42f);
	NoteGrid crowded_analysis_grid = {};
	for (int pitch_class : {3, 4, 5, 7, 8, 9, 10, 11})
		set_pitch(crowded_analysis_grid, pitch_class, pitch_class == 4 ? 1.00f : 0.24f);
	std::array<float, kNoteProbeCount> crowded_powers = {};
	set_probe_level(crowded_powers, 45, 0.914f);
	set_probe_level(crowded_powers, 48, 0.046f);
	set_probe_level(crowded_powers, 49, 0.027f);
	set_probe_level(crowded_powers, 52, 1.000f);

	append_compact_guitar_power_raw_profile_aliases_to_display(
		crowded_power, crowded_display_grid, crowded_analysis_grid, crowded_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(crowded_power.label, "Am"),
		      std::string("compact crowded guitar power raw-profile display: expected Am alias, got `") +
			      crowded_power.label + "`");

	InstrumentState short_power = {};
	std::snprintf(short_power.label, sizeof(short_power.label),
		      "E=Esus4=Asus2=Edim=Apow");
	short_power.confidence = 0.68f;
	std::array<float, kNoteProbeCount> short_powers = {};
	set_probe_level(short_powers, 45, 0.928f);
	set_probe_level(short_powers, 48, 0.202f);
	set_probe_level(short_powers, 49, 0.027f);
	set_probe_level(short_powers, 52, 1.000f);
	append_compact_guitar_power_raw_profile_aliases_to_display(
		short_power, crowded_display_grid, crowded_analysis_grid, short_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(short_power.label, "Am"),
		      std::string("compact short guitar power raw-profile display: expected Am alias, got `") +
			      short_power.label + "`");

	InstrumentState flanked_power = {};
	std::snprintf(flanked_power.label, sizeof(flanked_power.label), "G=Cpow");
	flanked_power.confidence = 0.60f;
	NoteGrid flanked_display_grid = {};
	for (int pitch_class : {11, 0, 1, 7})
		set_pitch(flanked_display_grid, pitch_class, pitch_class == 0 ? 1.00f : 0.68f);
	NoteGrid flanked_analysis_grid = flanked_display_grid;
	set_pitch(flanked_analysis_grid, 10, 0.20f);
	std::array<float, kNoteProbeCount> flanked_powers = {};
	set_probe_level(flanked_powers, 48, 0.94f);
	set_probe_level(flanked_powers, 51, 0.054f);
	set_probe_level(flanked_powers, 52, 0.012f);
	set_probe_level(flanked_powers, 55, 1.000f);
	set_probe_level(flanked_powers, 59, 0.73f);
	append_compact_guitar_power_raw_profile_aliases_to_display(
		flanked_power, flanked_display_grid, flanked_analysis_grid, flanked_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(flanked_power.label, "Cm"),
		      std::string("compact flanked guitar power raw-profile display: expected Cm blocked, got `") +
			      flanked_power.label + "`");

	InstrumentState protected_plain = {};
	std::snprintf(protected_plain.label, sizeof(protected_plain.label),
		      "D=Cm=Csus2=C#pow=D7=Dmaj7");
	protected_plain.confidence = 0.62f;
	NoteGrid protected_display_grid = {};
	set_pitch(protected_display_grid, 2, 1.00f);
	set_pitch(protected_display_grid, 6, 0.62f);
	set_pitch(protected_display_grid, 1, 0.35f);
	set_pitch(protected_display_grid, 8, 0.24f);
	NoteGrid protected_analysis_grid = protected_display_grid;
	std::array<float, kNoteProbeCount> protected_crowded_powers = {};
	set_probe_level(protected_crowded_powers, 49, 0.45f);
	set_probe_level(protected_crowded_powers, 52, 0.030f);
	set_probe_level(protected_crowded_powers, 56, 0.42f);

	append_compact_guitar_power_raw_profile_aliases_to_display(
		protected_plain, protected_display_grid, protected_analysis_grid,
		protected_crowded_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(protected_plain.label, "C#m"),
		      std::string("compact crowded guitar power raw-profile display: expected supported D protected, got `") +
			      protected_plain.label + "`");

	ChordResult hidden_root_source = make_guitar_plain_triad(3, true, 0.58f);
	NoteGrid hidden_root_display = {};
	set_pitch(hidden_root_display, 3, 0.32f);
	set_pitch(hidden_root_display, 6, 1.00f);
	set_pitch(hidden_root_display, 5, 0.16f);
	set_pitch(hidden_root_display, 7, 0.14f);
	NoteGrid hidden_root_analysis = hidden_root_display;
	std::array<float, kNoteProbeCount> hidden_root_powers = {};
	set_probe_level(hidden_root_powers, 47, 0.11f);
	set_probe_level(hidden_root_powers, 51, 0.42f);
	set_probe_level(hidden_root_powers, 54, 1.00f);

	append_probe_supported_guitar_rootless_plain_triad_aliases(
		hidden_root_source, hidden_root_display, hidden_root_analysis,
		hidden_root_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(hidden_root_source.label, "B"),
		      std::string("probe hidden-root guitar source alias: expected B beside D#m, got `") +
			      hidden_root_source.label + "`");

	InstrumentState hidden_root_display_state = {};
	std::snprintf(hidden_root_display_state.label, sizeof(hidden_root_display_state.label), "D#m");
	hidden_root_display_state.confidence = 0.58f;
	append_supported_guitar_candidate_aliases_to_display(
		hidden_root_display_state, hidden_root_source, hidden_root_display,
		hidden_root_analysis, &hidden_root_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(hidden_root_display_state.label, "B"),
		      std::string("probe hidden-root guitar display alias: expected B beside D#m, got `") +
			      hidden_root_display_state.label + "`");

	InstrumentState clean_power_display = {};
	std::snprintf(clean_power_display.label, sizeof(clean_power_display.label), "F");
	clean_power_display.confidence = 0.58f;
	NoteGrid clean_power_grid = {};
	set_pitch(clean_power_grid, 5, 0.62f);
	set_pitch(clean_power_grid, 9, 0.36f);
	set_pitch(clean_power_grid, 0, 0.58f);
	append_visible_root_fifth_guitar_power_aliases_after_prune(
		clean_power_display, clean_power_grid, clean_power_grid);
	runner.expect(!chord_label_has_exact_component(clean_power_display.label, "Fpow"),
		      std::string("visible root-fifth guitar power display: expected plain triad protected, got `") +
			      clean_power_display.label + "`");

	InstrumentState gaps_power_display = {};
	std::snprintf(gaps_power_display.label, sizeof(gaps_power_display.label),
		      "E=Am=Eadd9=Esus2=Esus4=Asus2=Epow=Em=Bsus4=Am6");
	gaps_power_display.confidence = 0.60f;
	NoteGrid gaps_power_display_grid = {};
	set_pitch(gaps_power_display_grid, 9, 0.11f);
	set_pitch(gaps_power_display_grid, 4, 1.00f);
	set_pitch(gaps_power_display_grid, 0, 0.30f);
	NoteGrid gaps_power_analysis_grid = {};
	set_pitch(gaps_power_analysis_grid, 9, 0.19f);
	set_pitch(gaps_power_analysis_grid, 4, 1.00f);
	set_pitch(gaps_power_analysis_grid, 0, 0.26f);
	append_visible_root_fifth_guitar_power_aliases_after_prune(
		gaps_power_display, gaps_power_display_grid, gaps_power_analysis_grid);
	runner.expect(chord_label_has_exact_component(gaps_power_display.label, "Apow"),
		      std::string("visible root-fifth guitar power display: expected Apow recovered, got `") +
			      gaps_power_display.label + "`");

	InstrumentState gaps_epow_display = {};
	std::snprintf(gaps_epow_display.label, sizeof(gaps_epow_display.label),
		      "E=Eadd9=Asus2=Am=Emaj7");
	gaps_epow_display.confidence = 0.58f;
	NoteGrid gaps_epow_display_grid = {};
	set_pitch(gaps_epow_display_grid, 4, 0.33f);
	set_pitch(gaps_epow_display_grid, 8, 1.00f);
	set_pitch(gaps_epow_display_grid, 11, 0.25f);
	NoteGrid gaps_epow_analysis_grid = {};
	set_pitch(gaps_epow_analysis_grid, 4, 0.67f);
	set_pitch(gaps_epow_analysis_grid, 6, 0.12f);
	set_pitch(gaps_epow_analysis_grid, 8, 1.00f);
	set_pitch(gaps_epow_analysis_grid, 9, 0.12f);
	set_pitch(gaps_epow_analysis_grid, 11, 0.34f);
	std::array<float, kNoteProbeCount> gaps_epow_powers = {};
	set_probe_level(gaps_epow_powers, 64, 0.67f);
	set_probe_level(gaps_epow_powers, 68, 1.00f);
	set_probe_level(gaps_epow_powers, 71, 0.34f);
	set_probe_level(gaps_epow_powers, 76, 0.44f);
	append_visible_root_fifth_guitar_power_aliases_after_prune(
		gaps_epow_display, gaps_epow_display_grid, gaps_epow_analysis_grid,
		&gaps_epow_powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(gaps_epow_display.label, "Epow"),
		      std::string("visible root-fifth guitar power display: expected GAPS Epow recovered, got `") +
			      gaps_epow_display.label + "`");

	InstrumentState crowded_plain_power_display = {};
	std::snprintf(crowded_plain_power_display.label, sizeof(crowded_plain_power_display.label),
		      "D=Dmaj7=Gmaj9=Gsus2=Gm");
	crowded_plain_power_display.confidence = 0.85f;
	NoteGrid crowded_plain_power_display_grid = {};
	set_pitch(crowded_plain_power_display_grid, 2, 0.76f);
	set_pitch(crowded_plain_power_display_grid, 9, 1.00f);
	NoteGrid crowded_plain_power_analysis_grid = {};
	set_pitch(crowded_plain_power_analysis_grid, 2, 0.51f);
	set_pitch(crowded_plain_power_analysis_grid, 9, 1.00f);
	std::array<float, kNoteProbeCount> crowded_plain_power_powers = {};
	set_probe_level(crowded_plain_power_powers, 50, 0.51f);
	set_probe_level(crowded_plain_power_powers, 54, 0.05f);
	set_probe_level(crowded_plain_power_powers, 57, 1.00f);
	append_visible_root_fifth_guitar_power_aliases_after_prune(
		crowded_plain_power_display, crowded_plain_power_display_grid,
		crowded_plain_power_analysis_grid, &crowded_plain_power_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(crowded_plain_power_display.label, "Dpow"),
		      std::string("visible root-fifth guitar power display: expected crowded plain Dpow recovered, got `") +
			      crowded_plain_power_display.label + "`");

	InstrumentState small_plain_power_display = {};
	std::snprintf(small_plain_power_display.label, sizeof(small_plain_power_display.label), "D=Dmaj7");
	small_plain_power_display.confidence = 0.85f;
	append_visible_root_fifth_guitar_power_aliases_after_prune(
		small_plain_power_display, crowded_plain_power_display_grid,
		crowded_plain_power_analysis_grid, &crowded_plain_power_powers,
		kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(small_plain_power_display.label, "Dpow"),
		      std::string("visible root-fifth guitar power display: expected compact plain label protected, got `") +
			      small_plain_power_display.label + "`");

	InstrumentState adjacent_noise_display = {};
	std::snprintf(adjacent_noise_display.label, sizeof(adjacent_noise_display.label), "C");
	adjacent_noise_display.confidence = 0.58f;
	NoteGrid adjacent_noise_grid = {};
	for (int pitch_class : {11, 0, 1, 7})
		set_pitch(adjacent_noise_grid, pitch_class, pitch_class == 0 ? 1.00f : 0.64f);
	append_visible_root_fifth_guitar_power_aliases_after_prune(
		adjacent_noise_display, adjacent_noise_grid, adjacent_noise_grid);
	runner.expect(!chord_label_has_exact_component(adjacent_noise_display.label, "Cpow"),
		      std::string("visible root-fifth guitar power display: expected adjacent root noise protected, got `") +
			      adjacent_noise_display.label + "`");

	InstrumentState altered_noise_power = {};
	std::snprintf(altered_noise_power.label, sizeof(altered_noise_power.label),
		      "B=G#m7=Emaj9=G#m9=Bdim=Epow");
	altered_noise_power.confidence = 0.58f;
	NoteGrid altered_noise_grid = {};
	set_pitch(altered_noise_grid, 11, 0.72f);
	set_pitch(altered_noise_grid, 3, 0.54f);
	set_pitch(altered_noise_grid, 6, 0.50f);
	set_pitch(altered_noise_grid, 10, 0.34f);
	append_visible_root_fifth_guitar_power_aliases_after_prune(
		altered_noise_power, altered_noise_grid, altered_noise_grid);
	runner.expect(!chord_label_has_exact_component(altered_noise_power.label, "Bpow"),
		      std::string("visible root-fifth guitar power display: expected same-root altered noise protected, got `") +
			      altered_noise_power.label + "`");
}

void check_same_pitch_guitar_bass_shadow_uses_any_matching_debug(Runner &runner)
{
	static constexpr int kMidi = 52;

	NoteGrid bass_grid = {};
	set_midi(bass_grid, kMidi, 0.64f);
	InstrumentState bass_state = {};
	NoteGrid guitar_grid = {};
	set_midi(guitar_grid, kMidi, 1.00f);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 2;
	ownership.debug_candidates[0].midi = kMidi;
	ownership.debug_candidates[0].owner = InstrumentKind::Keyboard;
	ownership.debug_candidates[0].ownership_confidence = 0.80f;
	ownership.debug_candidates[0].guitar_score = 0.70f;
	ownership.debug_candidates[0].bass_score = 0.00f;
	ownership.debug_candidates[0].local_noise_level = 0.05f;
	ownership.debug_candidates[1].midi = kMidi;
	ownership.debug_candidates[1].owner = InstrumentKind::Guitar;
	ownership.debug_candidates[1].guitar_score = 0.30f;
	ownership.debug_candidates[1].bass_score = 0.00f;
	ownership.debug_candidates[1].local_noise_level = 0.05f;

	suppress_guitar_dominant_same_pitch_bass_shadows(bass_grid, bass_state, guitar_grid, ownership,
							 -1, false);
	runner.expect(note_grid_midi_visual_level(bass_grid, kMidi) <= 0.0f,
		      "same-pitch guitar bass shadow: expected non-best guitar-owned debug candidate "
		      "to clear bass E3");

	NoteGrid protected_bass_grid = {};
	set_midi(protected_bass_grid, kMidi, 0.76f);
	InstrumentState protected_bass_state = {};
	suppress_guitar_dominant_same_pitch_bass_shadows(protected_bass_grid,
							 protected_bass_state, guitar_grid, ownership,
							 -1, false);
	runner.expect(note_grid_midi_visual_level(protected_bass_grid, kMidi) > 0.0f,
		      "same-pitch guitar bass shadow: expected strong bass E3 to stay visible");
}

FullMixDebugCandidate make_adjacent_other_vocal_shadow_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.82f;
	debug.vocal_score = 0.00f;
	debug.other_score = 0.82f;
	debug.spectral_level = 0.75f;
	debug.pitch_confidence = 0.70f;
	debug.periodicity = 0.72f;
	debug.harmonic_fit_error = 0.10f;
	debug.local_noise_level = 0.10f;
	debug.adjacent_lower_ratio = 0.04f;
	debug.harmonic_ratios[1] = 0.40f;
	debug.harmonic_ratios[2] = 0.20f;
	return debug;
}

FullMixDebugCandidate make_keyboard_vocal_shadow_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Keyboard;
	debug.ownership_confidence = 0.80f;
	debug.vocal_score = 0.00f;
	debug.keyboard_score = 0.20f;
	debug.spectral_level = 0.90f;
	debug.pitch_confidence = 0.85f;
	debug.periodicity = 0.76f;
	debug.harmonic_fit_error = 0.05f;
	debug.local_noise_level = 0.05f;
	return debug;
}

void check_keyboard_owned_same_pitch_vocal_shadow_uses_weak_target_guard(Runner &runner)
{
	static constexpr int kShadowMidi = 64;
	static constexpr int kProtectedMidi = 65;

	NoteGrid vocal_grid = {};
	set_midi(vocal_grid, kShadowMidi, 0.20f);
	InstrumentState vocal_state = {};
	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kShadowMidi, 0.10f);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_keyboard_vocal_shadow_debug(kShadowMidi);

	suppress_named_owned_same_pitch_vocal_shadows(vocal_grid, vocal_state, keyboard_grid,
						      ownership, InstrumentKind::Keyboard, -1);
	runner.expect(note_grid_midi_visual_level(vocal_grid, kShadowMidi) <= 0.0f,
		      "same-pitch keyboard vocal shadow: expected weak keyboard-owned vocal mirror to clear");

	NoteGrid protected_vocal_grid = {};
	set_midi(protected_vocal_grid, kProtectedMidi, 0.20f);
	InstrumentState protected_vocal_state = {};
	NoteGrid protected_keyboard_grid = {};
	set_midi(protected_keyboard_grid, kProtectedMidi, 0.10f);
	FullMixOwnership protected_ownership = {};
	protected_ownership.debug_candidate_count = 1;
	protected_ownership.debug_candidates[0] = make_keyboard_vocal_shadow_debug(kProtectedMidi);
	protected_ownership.debug_candidates[0].owner = InstrumentKind::Vocal;
	protected_ownership.debug_candidates[0].vocal_score = 0.24f;
	protected_ownership.debug_candidates[0].keyboard_score = 0.20f;
	suppress_named_owned_same_pitch_vocal_shadows(protected_vocal_grid,
						      protected_vocal_state,
						      protected_keyboard_grid,
						      protected_ownership,
						      InstrumentKind::Keyboard, -1);
	runner.expect(note_grid_midi_visual_level(protected_vocal_grid, kProtectedMidi) > 0.0f,
		      "same-pitch keyboard vocal shadow: expected vocal-owned note to stay visible");
}

void check_other_owned_same_pitch_vocal_shadow_uses_measured_threshold(Runner &runner)
{
	static constexpr int kShadowMidi = 60;
	static constexpr int kProtectedMidi = 62;

	NoteGrid vocal_grid = {};
	set_midi(vocal_grid, kShadowMidi, 0.20f);
	InstrumentState vocal_state = {};
	NoteGrid other_grid = {};
	set_midi(other_grid, kShadowMidi, 0.67f);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_adjacent_other_vocal_shadow_debug(kShadowMidi);
	runner.expect(measured_adjacent_vocal_display_supported(ownership.debug_candidates[0]),
		      "same-pitch other vocal shadow: expected fixture to exercise adjacent-vocal guard");

	suppress_named_owned_same_pitch_vocal_shadows(vocal_grid, vocal_state, other_grid, ownership,
						      InstrumentKind::Other, -1);
	runner.expect(note_grid_midi_visual_level(vocal_grid, kShadowMidi) <= 0.0f,
		      "same-pitch other vocal shadow: expected measured low-level vocal mirror to clear");

	NoteGrid tracked_vocal_grid = {};
	set_midi(tracked_vocal_grid, kShadowMidi, 0.20f);
	InstrumentState tracked_vocal_state = {};
	suppress_named_owned_same_pitch_vocal_shadows(
		tracked_vocal_grid, tracked_vocal_state, other_grid, ownership,
		InstrumentKind::Other, -1, kShadowMidi);
	runner.expect(note_grid_midi_visual_level(tracked_vocal_grid, kShadowMidi) > 0.0f,
		      "same-pitch other vocal shadow: expected tracked continuation to stay visible");

	NoteGrid protected_vocal_grid = {};
	set_midi(protected_vocal_grid, kProtectedMidi, 0.34f);
	InstrumentState protected_vocal_state = {};
	NoteGrid protected_other_grid = {};
	set_midi(protected_other_grid, kProtectedMidi, 0.67f);
	FullMixOwnership protected_ownership = {};
	protected_ownership.debug_candidate_count = 1;
	protected_ownership.debug_candidates[0] =
		make_adjacent_other_vocal_shadow_debug(kProtectedMidi);
	suppress_named_owned_same_pitch_vocal_shadows(protected_vocal_grid,
						      protected_vocal_state,
						      protected_other_grid,
						      protected_ownership,
						      InstrumentKind::Other, -1);
	runner.expect(note_grid_midi_visual_level(protected_vocal_grid, kProtectedMidi) > 0.0f,
		      "same-pitch other vocal shadow: expected stronger protected vocal to stay visible");

	auto make_formant_shadow = [](int midi) {
		FullMixDebugCandidate debug = make_adjacent_other_vocal_shadow_debug(midi);
		debug.other_score = 0.88f;
		debug.spectral_level = 0.81f;
		debug.pitch_confidence = 0.65f;
		debug.periodicity = 0.82f;
		debug.harmonic_fit_error = 0.35f;
		debug.local_noise_level = 0.09f;
		debug.spectral_centroid = 0.504f;
		debug.spectral_slope = 1.19f;
		debug.adjacent_lower_ratio = 0.108f;
		debug.adjacent_upper_ratio = 0.303f;
		debug.harmonic_ratios[1] = 0.77f;
		debug.harmonic_ratios[2] = 1.23f;
		debug.harmonic_ratios[3] = 0.59f;
		debug.harmonic_ratios[4] = 0.28f;
		return debug;
	};

	static constexpr int kMeasuredFormantShadowMidi = 65;
	NoteGrid measured_formant_vocal_grid = {};
	set_midi(measured_formant_vocal_grid, kMeasuredFormantShadowMidi, 0.42f);
	InstrumentState measured_formant_vocal_state = {};
	NoteGrid measured_formant_other_grid = {};
	set_midi(measured_formant_other_grid, kMeasuredFormantShadowMidi, 0.88f);
	FullMixOwnership measured_formant_ownership = {};
	measured_formant_ownership.debug_candidate_count = 1;
	measured_formant_ownership.debug_candidates[0] = make_formant_shadow(kMeasuredFormantShadowMidi);
	suppress_named_owned_same_pitch_vocal_shadows(measured_formant_vocal_grid,
						      measured_formant_vocal_state,
						      measured_formant_other_grid,
						      measured_formant_ownership,
						      InstrumentKind::Other, -1);
	runner.expect(note_grid_midi_visual_level(measured_formant_vocal_grid,
						  kMeasuredFormantShadowMidi) <= 0.0f,
		      "same-pitch other vocal shadow: expected measured formant shadow to clear");

	static constexpr int kSparseOtherShadowMidi = 64;
	NoteGrid sparse_other_vocal_grid = {};
	set_midi(sparse_other_vocal_grid, kSparseOtherShadowMidi, 0.33f);
	InstrumentState sparse_other_vocal_state = {};
	NoteGrid sparse_other_grid = {};
	set_midi(sparse_other_grid, kSparseOtherShadowMidi, 0.84f);
	FullMixOwnership sparse_other_ownership = {};
	sparse_other_ownership.debug_candidate_count = 1;
	sparse_other_ownership.debug_candidates[0] =
		make_adjacent_other_vocal_shadow_debug(kSparseOtherShadowMidi);
	sparse_other_ownership.debug_candidates[0].other_score = 0.84f;
	sparse_other_ownership.debug_candidates[0].vocal_score = 0.0f;
	sparse_other_ownership.debug_candidates[0].spectral_centroid = 0.50f;
	sparse_other_ownership.debug_candidates[0].spectral_slope = 0.93f;
	sparse_other_ownership.debug_candidates[0].local_noise_level = 0.164f;
	sparse_other_ownership.debug_candidates[0].adjacent_lower_ratio = 0.10f;
	sparse_other_ownership.debug_candidates[0].harmonic_ratios[2] = 2.20f;
	sparse_other_ownership.debug_candidates[0].harmonic_ratios[3] = 0.65f;
	sparse_other_ownership.debug_candidates[0].harmonic_ratios[4] = 0.02f;
	runner.expect(measured_owned_formant_vocal_partial_supported(
			      sparse_other_ownership.debug_candidates[0]),
		      "same-pitch other vocal shadow: expected sparse fixture to exercise formant guard");
	suppress_named_owned_same_pitch_vocal_shadows(sparse_other_vocal_grid,
						      sparse_other_vocal_state,
						      sparse_other_grid,
						      sparse_other_ownership,
						      InstrumentKind::Other, -1);
	runner.expect(note_grid_midi_visual_level(sparse_other_vocal_grid,
						  kSparseOtherShadowMidi) <= 0.0f,
		      "same-pitch other vocal shadow: expected strong sparse other-owned mirror to clear");

	static constexpr int kSparseProtectedVocalMidi = 67;
	NoteGrid sparse_protected_vocal_grid = {};
	set_midi(sparse_protected_vocal_grid, kSparseProtectedVocalMidi, 0.10f);
	InstrumentState sparse_protected_vocal_state = {};
	NoteGrid sparse_protected_other_grid = {};
	set_midi(sparse_protected_other_grid, kSparseProtectedVocalMidi, 0.21f);
	FullMixOwnership sparse_protected_ownership = {};
	sparse_protected_ownership.debug_candidate_count = 1;
	sparse_protected_ownership.debug_candidates[0] =
		make_adjacent_other_vocal_shadow_debug(kSparseProtectedVocalMidi);
	sparse_protected_ownership.debug_candidates[0].other_score = 0.86f;
	sparse_protected_ownership.debug_candidates[0].vocal_score = 0.0f;
	sparse_protected_ownership.debug_candidates[0].spectral_centroid = 0.485f;
	sparse_protected_ownership.debug_candidates[0].spectral_slope = 0.93f;
	sparse_protected_ownership.debug_candidates[0].local_noise_level = 0.168f;
	sparse_protected_ownership.debug_candidates[0].adjacent_lower_ratio = 0.05f;
	sparse_protected_ownership.debug_candidates[0].harmonic_ratios[2] = 1.35f;
	sparse_protected_ownership.debug_candidates[0].harmonic_ratios[3] = 0.43f;
	sparse_protected_ownership.debug_candidates[0].harmonic_ratios[4] = 0.25f;
	suppress_named_owned_same_pitch_vocal_shadows(sparse_protected_vocal_grid,
						      sparse_protected_vocal_state,
						      sparse_protected_other_grid,
						      sparse_protected_ownership,
						      InstrumentKind::Other, -1);
	runner.expect(note_grid_midi_visual_level(sparse_protected_vocal_grid,
						  kSparseProtectedVocalMidi) > 0.0f,
		      "same-pitch other vocal shadow: expected low-level protected vocal ratio to stay visible");

	static constexpr int kFormantProtectedMidi = 66;
	NoteGrid formant_vocal_grid = {};
	set_midi(formant_vocal_grid, kFormantProtectedMidi, 0.42f);
	InstrumentState formant_vocal_state = {};
	NoteGrid formant_other_grid = {};
	set_midi(formant_other_grid, kFormantProtectedMidi, 0.88f);
	FullMixOwnership formant_ownership = {};
	formant_ownership.debug_candidate_count = 1;
	formant_ownership.debug_candidates[0] = make_formant_shadow(kFormantProtectedMidi);
	formant_ownership.debug_candidates[0].local_noise_level = 0.09f;
	formant_ownership.debug_candidates[0].spectral_centroid = 0.52f;
	formant_ownership.debug_candidates[0].harmonic_ratios[2] = 1.35f;
	suppress_named_owned_same_pitch_vocal_shadows(formant_vocal_grid,
						      formant_vocal_state,
						      formant_other_grid,
						      formant_ownership,
						      InstrumentKind::Other, -1);
	runner.expect(note_grid_midi_visual_level(formant_vocal_grid, kFormantProtectedMidi) > 0.0f,
		      "same-pitch other vocal shadow: expected protected formant-like vocal body to stay visible");

	static constexpr int kDenseVocalBodyMidi = 63;
	NoteGrid dense_vocal_grid = {};
	set_midi(dense_vocal_grid, kDenseVocalBodyMidi, 0.42f);
	InstrumentState dense_vocal_state = {};
	NoteGrid dense_other_grid = {};
	set_midi(dense_other_grid, kDenseVocalBodyMidi, 1.00f);
	FullMixOwnership dense_ownership = {};
	dense_ownership.debug_candidate_count = 1;
	dense_ownership.debug_candidates[0] = make_adjacent_other_vocal_shadow_debug(kDenseVocalBodyMidi);
	dense_ownership.debug_candidates[0].other_score = 0.88f;
	dense_ownership.debug_candidates[0].pitch_confidence = 0.57f;
	dense_ownership.debug_candidates[0].periodicity = 0.73f;
	dense_ownership.debug_candidates[0].harmonic_fit_error = 0.46f;
	dense_ownership.debug_candidates[0].spectral_centroid = 0.56f;
	dense_ownership.debug_candidates[0].spectral_slope = 1.64f;
	dense_ownership.debug_candidates[0].local_noise_level = 0.22f;
	dense_ownership.debug_candidates[0].harmonic_ratios[1] = 0.51f;
	dense_ownership.debug_candidates[0].harmonic_ratios[2] = 0.83f;
	dense_ownership.debug_candidates[0].harmonic_ratios[3] = 1.24f;
	dense_ownership.debug_candidates[0].harmonic_ratios[4] = 0.40f;
	suppress_named_owned_same_pitch_vocal_shadows(dense_vocal_grid,
						      dense_vocal_state,
						      dense_other_grid,
						      dense_ownership,
						      InstrumentKind::Other, -1);
	runner.expect(note_grid_midi_visual_level(dense_vocal_grid, kDenseVocalBodyMidi) > 0.0f,
		      "same-pitch other vocal shadow: expected dense vocal body to stay visible");

	FullMixDebugCandidate low_harmonic_vocal_body =
		make_adjacent_other_vocal_shadow_debug(55);
	low_harmonic_vocal_body.other_score = 0.79f;
	low_harmonic_vocal_body.guitar_score = 0.11f;
	low_harmonic_vocal_body.spectral_level = 1.00f;
	low_harmonic_vocal_body.pitch_confidence = 0.89f;
	low_harmonic_vocal_body.periodicity = 0.91f;
	low_harmonic_vocal_body.harmonicity = 1.38f;
	low_harmonic_vocal_body.harmonic_fit_error = 0.05f;
	low_harmonic_vocal_body.spectral_centroid = 0.35f;
	low_harmonic_vocal_body.spectral_slope = 0.42f;
	low_harmonic_vocal_body.local_noise_level = 0.16f;
	low_harmonic_vocal_body.harmonic_ratios[1] = 0.68f;
	low_harmonic_vocal_body.harmonic_ratios[2] = 0.40f;
	low_harmonic_vocal_body.harmonic_ratios[3] = 0.19f;
	low_harmonic_vocal_body.harmonic_ratios[4] = 0.11f;
	runner.expect(measured_other_owned_low_harmonic_vocal_body_supported(low_harmonic_vocal_body),
		      "same-pitch other vocal shadow: expected measured low-harmonic vocal body to stay visible");

	FullMixDebugCandidate high_harmonic_control = low_harmonic_vocal_body;
	high_harmonic_control.harmonicity = 3.20f;
	high_harmonic_control.spectral_slope = 1.10f;
	runner.expect(!measured_other_owned_low_harmonic_vocal_body_supported(high_harmonic_control),
		      "same-pitch other vocal shadow: expected high-harmonic other control to remain excluded");
}

FullMixDebugCandidate make_vocal_bass_shadow_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Vocal;
	debug.ownership_confidence = 0.82f;
	debug.bass_score = 0.08f;
	debug.vocal_score = 0.70f;
	debug.spectral_level = 1.00f;
	debug.pitch_confidence = 0.87f;
	debug.periodicity = 0.76f;
	debug.harmonic_fit_error = 0.04f;
	debug.local_noise_level = 0.17f;
	return debug;
}

void check_vocal_owned_same_pitch_bass_shadow_uses_measured_ratio(Runner &runner)
{
	static constexpr int kShadowMidi = 59;
	static constexpr int kProtectedMidi = 58;

	NoteGrid bass_grid = {};
	set_midi(bass_grid, kShadowMidi, 0.70f);
	InstrumentState bass_state = {};
	NoteGrid vocal_grid = {};
	set_midi(vocal_grid, kShadowMidi, 0.80f);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_vocal_bass_shadow_debug(kShadowMidi);

	suppress_vocal_owned_same_pitch_bass_shadows(bass_grid, bass_state, vocal_grid,
						     ownership, -1);
	runner.expect(note_grid_midi_visual_level(bass_grid, kShadowMidi) <= 0.0f,
		      "same-pitch vocal bass shadow: expected vocal-owned bass mirror to clear");

	NoteGrid protected_bass_grid = {};
	set_midi(protected_bass_grid, kProtectedMidi, 0.77f);
	InstrumentState protected_bass_state = {};
	NoteGrid protected_vocal_grid = {};
	set_midi(protected_vocal_grid, kProtectedMidi, 0.80f);
	FullMixOwnership protected_ownership = {};
	protected_ownership.debug_candidate_count = 1;
	protected_ownership.debug_candidates[0] = make_vocal_bass_shadow_debug(kProtectedMidi);

	suppress_vocal_owned_same_pitch_bass_shadows(protected_bass_grid,
						     protected_bass_state,
						     protected_vocal_grid,
						     protected_ownership, -1);
	runner.expect(note_grid_midi_visual_level(protected_bass_grid, kProtectedMidi) > 0.0f,
		      "same-pitch vocal bass shadow: expected stronger bass to stay visible");
}

void check_measured_vocal_survives_bass_duplicate_cleanup(Runner &runner)
{
	static constexpr int kVocalMidi = 50; // D3
	FullMixOwnership ownership = {};
	ownership.vocal[kVocalMidi - kFirstMidi] = true;
	NoteCandidate vocal_candidate = {};
	vocal_candidate.midi = kVocalMidi;
	vocal_candidate.score = 1.0f;
	vocal_candidate.ownership_confidence = 0.598f;
	ownership.vocal_candidates.push_back(vocal_candidate);
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kVocalMidi;
	debug.owner = InstrumentKind::Vocal;
	debug.ownership_confidence = 0.598f;
	debug.vocal_score = 0.598f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.8205f;
	debug.periodicity = 0.8406f;
	debug.harmonic_fit_error = 0.0704f;
	debug.spectral_centroid = 0.2809f;
	debug.spectral_slope = 0.2877f;
	debug.local_noise_level = 0.3001f;
	debug.harmonic_product_score = 15.80f;
	debug.third_octave_ratio = 0.00624f;
	debug.harmonic_ratios = {1.0f, 0.556f, 0.358f, 0.055f, 0.034f};

	suppress_full_mix_bass_duplicate_ownership(ownership, kVocalMidi);
	runner.expect(ownership.vocal[kVocalMidi - kFirstMidi],
		      "measured Vocal bass duplicate: expected direct D3 Vocal ownership to survive cleanup");
	runner.expect(candidate_list_has_midi(ownership.vocal_candidates, kVocalMidi),
		      "measured Vocal bass duplicate: expected direct D3 Vocal candidate to survive cleanup");

	NoteGrid measured_bass_grid = {};
	set_midi(measured_bass_grid, kVocalMidi, 1.0f);
	NoteGrid measured_vocal_grid = {};
	set_midi(measured_vocal_grid, kVocalMidi, 0.64f);
	InstrumentState measured_bass_state = {};
	suppress_vocal_owned_same_pitch_bass_shadows(measured_bass_grid, measured_bass_state,
								measured_vocal_grid, ownership, -1);
	runner.expect(note_grid_midi_visual_level(measured_bass_grid, kVocalMidi) <= 0.0f,
			      "measured Vocal bass shadow: expected saturated spectral bass mirror to clear");

	FullMixOwnership weak = ownership;
	weak.debug_candidates[0].harmonic_ratios[4] = 0.001f;
	suppress_full_mix_bass_duplicate_ownership(weak, kVocalMidi);
	runner.expect(!weak.vocal[kVocalMidi - kFirstMidi],
		      "measured Vocal bass duplicate: expected weak fifth-partial control to clear");
}

FullMixDebugCandidate make_other_bass_shadow_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.86f;
	debug.bass_score = 0.00f;
	debug.other_score = 0.82f;
	debug.spectral_level = 0.90f;
	debug.pitch_confidence = 0.84f;
	debug.periodicity = 0.74f;
	debug.harmonic_fit_error = 0.05f;
	debug.local_noise_level = 0.12f;
	return debug;
}

void check_other_owned_same_pitch_bass_shadow_uses_measured_ratio(Runner &runner)
{
	static constexpr int kShadowMidi = 52;
	static constexpr int kProtectedMidi = 53;
	static constexpr int kStrongBassMidi = 54;

	NoteGrid bass_grid = {};
	set_midi(bass_grid, kShadowMidi, 0.933f);
	InstrumentState bass_state = {};
	NoteGrid other_grid = {};
	set_midi(other_grid, kShadowMidi, 1.00f);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_other_bass_shadow_debug(kShadowMidi);

	suppress_other_dominant_same_pitch_bass_shadows(bass_grid, bass_state, other_grid,
							ownership, -1);
	runner.expect(note_grid_midi_visual_level(bass_grid, kShadowMidi) <= 0.0f,
		      "same-pitch other bass shadow: expected other-owned 93.5% bass mirror to clear");

	static constexpr int kMeasuredEdgeMidi = 48;
	NoteGrid measured_edge_bass_grid = {};
	set_midi(measured_edge_bass_grid, kMeasuredEdgeMidi, 0.659514f);
	InstrumentState measured_edge_bass_state = {};
	NoteGrid measured_edge_other_grid = {};
	set_midi(measured_edge_other_grid, kMeasuredEdgeMidi, 0.7052f);
	FullMixOwnership measured_edge_ownership = {};
	measured_edge_ownership.debug_candidate_count = 1;
	measured_edge_ownership.debug_candidates[0] = make_other_bass_shadow_debug(kMeasuredEdgeMidi);
	measured_edge_ownership.debug_candidates[0].other_score = 0.88389f;
	suppress_other_dominant_same_pitch_bass_shadows(measured_edge_bass_grid,
							measured_edge_bass_state,
							measured_edge_other_grid,
							measured_edge_ownership, -1);
	runner.expect(note_grid_midi_visual_level(measured_edge_bass_grid, kMeasuredEdgeMidi) <= 0.0f,
		      "same-pitch other bass shadow: expected measured guitar C3 bass mirror to clear");

	NoteGrid protected_bass_grid = {};
	set_midi(protected_bass_grid, kProtectedMidi, 0.933f);
	InstrumentState protected_bass_state = {};
	NoteGrid protected_other_grid = {};
	set_midi(protected_other_grid, kProtectedMidi, 1.00f);
	FullMixOwnership protected_ownership = {};
	protected_ownership.debug_candidate_count = 1;
	protected_ownership.debug_candidates[0] = make_other_bass_shadow_debug(kProtectedMidi);
	protected_ownership.debug_candidates[0].owner = InstrumentKind::Keyboard;
	suppress_other_dominant_same_pitch_bass_shadows(protected_bass_grid,
							protected_bass_state,
							protected_other_grid,
							protected_ownership, -1);
	runner.expect(note_grid_midi_visual_level(protected_bass_grid, kProtectedMidi) > 0.0f,
		      "same-pitch other bass shadow: expected non-other-owned 93.5% bass note to stay visible");

	NoteGrid strong_bass_grid = {};
	set_midi(strong_bass_grid, kStrongBassMidi, 0.95f);
	InstrumentState strong_bass_state = {};
	NoteGrid strong_other_grid = {};
	set_midi(strong_other_grid, kStrongBassMidi, 1.00f);
	FullMixOwnership strong_ownership = {};
	strong_ownership.debug_candidate_count = 1;
	strong_ownership.debug_candidates[0] = make_other_bass_shadow_debug(kStrongBassMidi);
	suppress_other_dominant_same_pitch_bass_shadows(strong_bass_grid,
							strong_bass_state,
							strong_other_grid,
							strong_ownership, -1);
	runner.expect(note_grid_midi_visual_level(strong_bass_grid, kStrongBassMidi) > 0.0f,
		      "same-pitch other bass shadow: expected strong owned bass note above 93.5% to stay visible");

	static constexpr int kBlendMidi = 41;
	NoteGrid blend_bass_grid = {};
	set_midi(blend_bass_grid, kBlendMidi, 0.82f);
	InstrumentState blend_bass_state = {};
	NoteGrid blend_other_grid = {};
	set_midi(blend_other_grid, kBlendMidi, 1.00f);
	FullMixOwnership blend_ownership = {};
	blend_ownership.debug_candidate_count = 1;
	FullMixDebugCandidate blend_debug = make_other_bass_shadow_debug(kBlendMidi);
	blend_debug.guitar_score = 0.13f;
	blend_debug.other_score = 0.87f;
	blend_debug.spectral_level = 1.0f;
	blend_debug.pitch_confidence = 0.58f;
	blend_debug.periodicity = 0.61f;
	blend_debug.harmonic_fit_error = 0.41f;
	blend_debug.spectral_centroid = 0.57f;
	blend_debug.spectral_slope = 1.32f;
	blend_debug.local_noise_level = 0.59f;
	blend_debug.adjacent_lower_ratio = 0.88f;
	blend_debug.adjacent_upper_ratio = 0.88f;
	blend_debug.third_octave_ratio = 0.51f;
	blend_debug.harmonic_ratios[1] = 0.85f;
	blend_debug.harmonic_ratios[2] = 0.69f;
	blend_debug.harmonic_ratios[3] = 0.88f;
	blend_debug.harmonic_ratios[4] = 0.88f;
	blend_ownership.debug_candidates[0] = blend_debug;
	suppress_other_dominant_same_pitch_bass_shadows(blend_bass_grid,
							blend_bass_state,
							blend_other_grid,
							blend_ownership, -1);
	runner.expect(note_grid_midi_visual_level(blend_bass_grid, kBlendMidi) > 0.0f,
		      "same-pitch other bass shadow: expected dense low bass blend to preserve bass");
}

FullMixDebugCandidate make_keyboard_bass_shadow_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Keyboard;
	debug.ownership_confidence = 0.84f;
	debug.bass_score = 0.08f;
	debug.keyboard_score = 0.25f;
	debug.spectral_level = 0.65f;
	debug.pitch_confidence = 0.83f;
	debug.periodicity = 0.73f;
	debug.harmonic_fit_error = 0.05f;
	debug.local_noise_level = 0.16f;
	return debug;
}

void check_keyboard_owned_same_pitch_bass_shadow_uses_weak_ceiling(Runner &runner)
{
	static constexpr int kShadowMidi = 52;
	static constexpr int kProtectedMidi = 53;

	NoteGrid bass_grid = {};
	set_midi(bass_grid, kShadowMidi, 0.455f);
	InstrumentState bass_state = {};
	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kShadowMidi, 0.25f);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_keyboard_bass_shadow_debug(kShadowMidi);

	suppress_keyboard_owned_same_pitch_bass_shadows(bass_grid, bass_state, keyboard_grid,
						       ownership, -1, false);
	runner.expect(note_grid_midi_visual_level(bass_grid, kShadowMidi) <= 0.0f,
		      "same-pitch keyboard bass shadow: expected weak keyboard-owned 46% bass mirror to clear");

	NoteGrid protected_bass_grid = {};
	set_midi(protected_bass_grid, kProtectedMidi, 0.47f);
	InstrumentState protected_bass_state = {};
	NoteGrid protected_keyboard_grid = {};
	set_midi(protected_keyboard_grid, kProtectedMidi, 0.25f);
	FullMixOwnership protected_ownership = {};
	protected_ownership.debug_candidate_count = 1;
	protected_ownership.debug_candidates[0] = make_keyboard_bass_shadow_debug(kProtectedMidi);

	suppress_keyboard_owned_same_pitch_bass_shadows(protected_bass_grid,
						       protected_bass_state,
						       protected_keyboard_grid,
						       protected_ownership, -1,
						       false);
	runner.expect(note_grid_midi_visual_level(protected_bass_grid, kProtectedMidi) > 0.0f,
		      "same-pitch keyboard bass shadow: expected bass note above 46% to stay visible");
}

void check_keyboard_owned_same_pitch_bass_shadow_uses_dominant_ratio(Runner &runner)
{
	static constexpr int kShadowMidi = 50;
	static constexpr int kDisabledMidi = 51;
	static constexpr int kProtectedMidi = 52;

	NoteGrid bass_grid = {};
	set_midi(bass_grid, kShadowMidi, 0.693f);
	InstrumentState bass_state = {};
	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kShadowMidi, 1.00f);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_keyboard_bass_shadow_debug(kShadowMidi);
	ownership.debug_candidates[0].keyboard_score = 1.00f;
	ownership.debug_candidates[0].bass_score = 0.00f;
	ownership.keyboard[static_cast<std::size_t>(kShadowMidi - kFirstMidi)] = true;

	suppress_keyboard_owned_same_pitch_bass_shadows(bass_grid, bass_state, keyboard_grid,
						       ownership, -1, true);
	runner.expect(note_grid_midi_visual_level(bass_grid, kShadowMidi) <= 0.0f,
		      "same-pitch keyboard bass shadow: expected dominant keyboard-owned 69.5% bass mirror to clear");

	NoteGrid disabled_bass_grid = {};
	set_midi(disabled_bass_grid, kDisabledMidi, 0.685f);
	InstrumentState disabled_bass_state = {};
	NoteGrid disabled_keyboard_grid = {};
	set_midi(disabled_keyboard_grid, kDisabledMidi, 1.00f);
	FullMixOwnership disabled_ownership = {};
	disabled_ownership.debug_candidate_count = 1;
	disabled_ownership.debug_candidates[0] = make_keyboard_bass_shadow_debug(kDisabledMidi);
	disabled_ownership.debug_candidates[0].keyboard_score = 1.00f;
	disabled_ownership.debug_candidates[0].bass_score = 0.00f;
	disabled_ownership.keyboard[static_cast<std::size_t>(kDisabledMidi - kFirstMidi)] = true;

	suppress_keyboard_owned_same_pitch_bass_shadows(disabled_bass_grid,
						       disabled_bass_state,
						       disabled_keyboard_grid,
						       disabled_ownership, -1,
						       false);
	runner.expect(note_grid_midi_visual_level(disabled_bass_grid, kDisabledMidi) > 0.0f,
		      "same-pitch keyboard bass shadow: expected dominant cleanup disabled bass mirror to stay visible");

	NoteGrid high_pure_bass_grid = {};
	set_midi(high_pure_bass_grid, 55, 1.00f);
	InstrumentState high_pure_bass_state = {};
	NoteGrid high_pure_keyboard_grid = {};
	set_midi(high_pure_keyboard_grid, 55, 0.20f);
	FullMixOwnership high_pure_ownership = {};
	high_pure_ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &high_pure_debug = high_pure_ownership.debug_candidates[0];
	high_pure_debug = make_keyboard_bass_shadow_debug(55);
	high_pure_debug.bass_score = 0.0f;
	high_pure_debug.keyboard_score = 1.0f;
	high_pure_debug.pitch_confidence = 0.88f;
	high_pure_debug.harmonic_fit_error = 0.052f;
	high_pure_debug.spectral_centroid = 0.057f;
	high_pure_debug.harmonic_ratios[2] = 0.078f;
	high_pure_debug.harmonic_ratios[3] = 0.006f;
	high_pure_ownership.keyboard[static_cast<std::size_t>(55 - kFirstMidi)] = true;

	suppress_keyboard_owned_same_pitch_bass_shadows(high_pure_bass_grid,
						       high_pure_bass_state,
						       high_pure_keyboard_grid,
						       high_pure_ownership, -1,
						       true);
	runner.expect(note_grid_midi_visual_level(high_pure_bass_grid, 55) <= 0.0f,
		      "same-pitch keyboard bass shadow: expected high pure keyboard bass mirror to clear");

	NoteGrid protected_bass_grid = {};
	set_midi(protected_bass_grid, kProtectedMidi, 0.70f);
	InstrumentState protected_bass_state = {};
	NoteGrid protected_keyboard_grid = {};
	set_midi(protected_keyboard_grid, kProtectedMidi, 1.00f);
	FullMixOwnership protected_ownership = {};
	protected_ownership.debug_candidate_count = 1;
	protected_ownership.debug_candidates[0] = make_keyboard_bass_shadow_debug(kProtectedMidi);
	protected_ownership.debug_candidates[0].keyboard_score = 1.00f;
	protected_ownership.debug_candidates[0].bass_score = 0.00f;
	protected_ownership.debug_candidates[0].local_noise_level = 0.50f;
	protected_ownership.keyboard[static_cast<std::size_t>(kProtectedMidi - kFirstMidi)] = true;

	suppress_keyboard_owned_same_pitch_bass_shadows(protected_bass_grid,
						       protected_bass_state,
						       protected_keyboard_grid,
						       protected_ownership, -1,
						       true);
	runner.expect(note_grid_midi_visual_level(protected_bass_grid, kProtectedMidi) > 0.0f,
		      "same-pitch keyboard bass shadow: expected bass note above 69.5% to stay visible");
}

FullMixDebugCandidate make_other_keyboard_pitch_class_shadow_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.84f;
	debug.pitch_confidence = 0.62f;
	debug.keyboard_score = 0.04f;
	debug.other_score = 0.84f;
	debug.spectral_slope = 0.92f;
	return debug;
}

void check_other_owned_pitch_class_keyboard_shadow_is_attenuated(Runner &runner)
{
	static constexpr int kOtherMidi = 49;
	static constexpr int kKeyboardAliasMidi = kOtherMidi + 36;
	static constexpr int kProtectedNearbyAliasMidi = kOtherMidi + 12;

	NoteGrid other_grid = {};
	set_midi(other_grid, kOtherMidi, 1.00f);
	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kKeyboardAliasMidi, 1.00f);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_other_keyboard_pitch_class_shadow_debug(kOtherMidi);

	attenuate_other_dominant_pitch_class_keyboard_shadows(keyboard_grid, other_grid, ownership);
	const float keyboard_level = note_grid_midi_visual_level(keyboard_grid, kKeyboardAliasMidi);
	const float other_level = note_grid_midi_visual_level(other_grid, kOtherMidi);
	runner.expect(keyboard_level < other_level,
		      "other pitch-class keyboard shadow: expected keyboard octave alias below other note");
	runner.expect(keyboard_level > 0.0f,
		      "other pitch-class keyboard shadow: expected keyboard octave alias attenuated, not removed");

	NoteGrid protected_keyboard_grid = {};
	set_midi(protected_keyboard_grid, kProtectedNearbyAliasMidi, 1.00f);
	FullMixOwnership protected_ownership = {};
	protected_ownership.debug_candidate_count = 1;
	protected_ownership.debug_candidates[0] =
		make_other_keyboard_pitch_class_shadow_debug(kOtherMidi);
	attenuate_other_dominant_pitch_class_keyboard_shadows(protected_keyboard_grid,
							      other_grid,
							      protected_ownership);
	runner.expect(note_grid_midi_visual_level(protected_keyboard_grid, kProtectedNearbyAliasMidi) > 0.99f,
		      "other pitch-class keyboard shadow: expected nearby keyboard alias to stay bright");

	NoteGrid fundamental_other_grid = {};
	set_midi(fundamental_other_grid, kOtherMidi, 1.00f);
	NoteGrid fundamental_keyboard_grid = {};
	set_midi(fundamental_keyboard_grid, kProtectedNearbyAliasMidi, 1.00f);
	FullMixOwnership fundamental_ownership = {};
	fundamental_ownership.debug_candidate_count = 1;
	fundamental_ownership.debug_candidates[0] =
		make_other_keyboard_pitch_class_shadow_debug(kOtherMidi);
	fundamental_ownership.debug_candidates[0].harmonicity = 1.20f;
	attenuate_other_dominant_pitch_class_keyboard_shadows(fundamental_keyboard_grid,
							      fundamental_other_grid,
							      fundamental_ownership);
	const float fundamental_keyboard_level =
		note_grid_midi_visual_level(fundamental_keyboard_grid, kProtectedNearbyAliasMidi);
	runner.expect(fundamental_keyboard_level < 1.00f && fundamental_keyboard_level > 0.0f,
		      "other pitch-class keyboard shadow: expected measured one-octave alias attenuation");

	static constexpr int kLowerKeyboardAliasMidi = kOtherMidi - 12;
	NoteGrid lower_alias_keyboard_grid = {};
	set_midi(lower_alias_keyboard_grid, kLowerKeyboardAliasMidi, 1.00f);
	attenuate_other_dominant_pitch_class_keyboard_shadows(lower_alias_keyboard_grid,
							      fundamental_other_grid,
							      fundamental_ownership);
	const float lower_alias_level =
		note_grid_midi_visual_level(lower_alias_keyboard_grid, kLowerKeyboardAliasMidi);
	runner.expect(lower_alias_level < 1.00f && lower_alias_level > 0.0f,
		      "other pitch-class keyboard shadow: expected measured lower-octave alias attenuation");

	NoteGrid debug_only_keyboard_grid = {};
	set_midi(debug_only_keyboard_grid, kOtherMidi, 1.00f);
	set_midi(debug_only_keyboard_grid, kProtectedNearbyAliasMidi, 0.95f);
	InstrumentState debug_only_keyboard_state = {};
	FullMixOwnership debug_only_ownership = {};
	debug_only_ownership.debug_candidate_count = 1;
	debug_only_ownership.debug_candidates[0] =
		make_other_keyboard_pitch_class_shadow_debug(kOtherMidi);
	debug_only_ownership.debug_candidates[0].harmonicity = 1.20f;
	debug_only_ownership.debug_candidates[0].spectral_level = 0.45f;
	attenuate_measured_other_debug_pitch_class_keyboard_shadows(debug_only_keyboard_grid,
								    debug_only_keyboard_state,
								    debug_only_ownership, -1);
	runner.expect(note_grid_midi_visual_level(debug_only_keyboard_grid, kOtherMidi) < 1.00f,
		      "other pitch-class keyboard shadow: expected debug-only exact keyboard note attenuation");
	runner.expect(note_grid_midi_visual_level(debug_only_keyboard_grid, kProtectedNearbyAliasMidi) <
			      0.95f,
		      "other pitch-class keyboard shadow: expected debug-only keyboard alias attenuation");

	NoteGrid weak_debug_keyboard_grid = {};
	set_midi(weak_debug_keyboard_grid, kOtherMidi, 1.00f);
	InstrumentState weak_debug_keyboard_state = {};
	FullMixOwnership weak_debug_ownership = debug_only_ownership;
	weak_debug_ownership.debug_candidates[0].harmonicity = 0.0f;
	weak_debug_ownership.debug_candidates[0].harmonic_fit_error = 0.0f;
	weak_debug_ownership.debug_candidates[0].harmonic_ratios[1] = 0.0f;
	weak_debug_ownership.debug_candidates[0].local_noise_level = 0.0f;
	attenuate_measured_other_debug_pitch_class_keyboard_shadows(weak_debug_keyboard_grid,
								    weak_debug_keyboard_state,
								    weak_debug_ownership, -1);
	runner.expect(note_grid_midi_visual_level(weak_debug_keyboard_grid, kOtherMidi) > 0.99f,
		      "other pitch-class keyboard shadow: expected weak debug-only fundamental to keep keyboard note");
}

void check_measured_other_fundamental_display_level_boost(Runner &runner)
{
	static constexpr int kMidi = 62;
	NoteGrid grid = {};
	set_midi(grid, kMidi, 0.21f);
	InstrumentState state = {};
	write_note_grid_label(state, grid, -1);

	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.global_note_levels[static_cast<std::size_t>(kMidi - kFirstMidi)] = 0.64f;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kMidi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.84f;
	debug.other_score = 0.84f;
	debug.spectral_level = 0.70f;
	debug.pitch_confidence = 0.74f;
	debug.periodicity = 0.70f;
	debug.harmonicity = 1.20f;

	boost_measured_other_fundamental_display_level(grid, state, ownership, -1);
	runner.expect(note_grid_midi_level(grid, kMidi) >= 0.78f,
		      "measured other fundamental boost: expected existing note to brighten");

	NoteGrid missing_grid = {};
	InstrumentState missing_state = {};
	boost_measured_other_fundamental_display_level(missing_grid, missing_state, ownership, -1);
	runner.expect(note_grid_midi_level(missing_grid, kMidi) <= 0.0f,
		      "measured other fundamental boost: expected missing note not to be created");
}

FullMixDebugCandidate make_electronic_keyboard_other_shadow_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.90f;
	debug.pitch_confidence = 0.76f;
	debug.periodicity = 0.88f;
	debug.keyboard_score = 0.0f;
	debug.other_score = 0.90f;
	debug.harmonicity = 2.0f;
	debug.spectral_slope = 0.40f;
	debug.local_noise_level = 0.001f;
	debug.harmonic_ratios[2] = 0.20f;
	return debug;
}

void check_electronic_keyboard_other_shadow_is_attenuated(Runner &runner)
{
	static constexpr int kKeyboardMidi = 53;
	static constexpr int kOtherAliasMidi = kKeyboardMidi + 24;

	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kKeyboardMidi, 0.66f);
	NoteGrid other_grid = {};
	set_midi(other_grid, kOtherAliasMidi, 1.00f);
	InstrumentState other_state = {};
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] =
		make_electronic_keyboard_other_shadow_debug(kOtherAliasMidi);

	attenuate_measured_electronic_keyboard_other_shadows(other_grid, other_state, keyboard_grid,
							     ownership, -1);
	runner.expect(note_grid_midi_visual_level(other_grid, kOtherAliasMidi) < 0.66f,
		      "electronic keyboard other shadow: expected synthetic other octave alias below keyboard support");
	runner.expect(note_grid_midi_level(other_grid, kOtherAliasMidi) < 0.66f,
		      "electronic keyboard other shadow: expected row level below keyboard support");
	runner.expect(note_grid_midi_visual_level(other_grid, kOtherAliasMidi) > 0.0f,
		      "electronic keyboard other shadow: expected alias attenuated, not removed");

	NoteGrid high_keyboard_grid = {};
	set_midi(high_keyboard_grid, 89, 0.72f);
	NoteGrid high_other_grid = {};
	set_midi(high_other_grid, 77, 1.00f);
	InstrumentState high_other_state = {};
	FullMixOwnership high_ownership = {};
	high_ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &high_debug = high_ownership.debug_candidates[0];
	high_debug.midi = 77;
	high_debug.owner = InstrumentKind::Other;
	high_debug.other_score = 0.86f;
	high_debug.pitch_confidence = 0.08f;
	high_debug.periodicity = 0.44f;
	high_debug.harmonic_fit_error = 2.50f;
	high_debug.spectral_level = 0.20f;
	high_debug.spectral_centroid = 0.59f;
	high_debug.spectral_slope = 0.90f;
	high_debug.harmonic_ratios[1] = 4.0f;
	high_debug.harmonic_ratios[3] = 4.5f;
	attenuate_measured_electronic_keyboard_other_shadows(high_other_grid, high_other_state,
							     high_keyboard_grid,
							     high_ownership, -1);
	runner.expect(note_grid_midi_visual_level(high_other_grid, 77) < 0.72f,
		      "electronic keyboard other shadow: expected weak high organ alias below keyboard support");

	NoteGrid protected_other_grid = {};
	set_midi(protected_other_grid, kOtherAliasMidi, 1.00f);
	InstrumentState protected_other_state = {};
	FullMixOwnership protected_ownership = {};
	protected_ownership.debug_candidate_count = 1;
	protected_ownership.debug_candidates[0] =
		make_electronic_keyboard_other_shadow_debug(kOtherAliasMidi);
	protected_ownership.debug_candidates[0].spectral_slope = 1.30f;
	protected_ownership.debug_candidates[0].harmonic_ratios[2] = 0.90f;
	attenuate_measured_electronic_keyboard_other_shadows(protected_other_grid,
							     protected_other_state,
							     keyboard_grid,
							     protected_ownership, -1);
	runner.expect(note_grid_midi_visual_level(protected_other_grid, kOtherAliasMidi) > 0.99f,
		      "electronic keyboard other shadow: expected noisy protected other note to stay bright");
}

FullMixDebugCandidate make_high_electronic_keyboard_alias_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Keyboard;
	debug.ownership_confidence = 1.0f;
	debug.keyboard_score = 1.0f;
	debug.spectral_level = 0.80f;
	debug.pitch_confidence = 0.70f;
	debug.periodicity = 0.72f;
	debug.harmonic_fit_error = 0.12f;
	debug.local_noise_level = 0.01f;
	debug.spectral_centroid = 0.28f;
	debug.spectral_slope = 0.05f;
	debug.harmonic_ratios[1] = 1.50f;
	debug.harmonic_ratios[2] = 0.20f;
	debug.harmonic_ratios[3] = 0.02f;
	debug.harmonic_ratios[4] = 0.01f;
	return debug;
}

FullMixDebugCandidate make_low_electronic_keyboard_octave_alias_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.84f;
	debug.keyboard_score = 0.0f;
	debug.guitar_score = 0.16f;
	debug.vocal_score = 0.0f;
	debug.other_score = 0.84f;
	debug.spectral_level = 0.55f;
	debug.pitch_confidence = 0.36f;
	debug.periodicity = 0.68f;
	debug.harmonic_fit_error = 0.52f;
	debug.local_noise_level = 0.33f;
	debug.spectral_centroid = 0.10f;
	debug.spectral_slope = 0.10f;
	debug.harmonic_ratios[1] = 1.81f;
	debug.harmonic_ratios[2] = 0.15f;
	debug.harmonic_ratios[3] = 0.07f;
	debug.harmonic_ratios[4] = 0.06f;
	return debug;
}

FullMixDebugCandidate make_other_owned_electronic_keyboard_octave_up_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.86f;
	debug.keyboard_score = 0.0f;
	debug.guitar_score = 0.14f;
	debug.vocal_score = 0.0f;
	debug.other_score = 0.86f;
	debug.spectral_level = 0.10f;
	debug.pitch_confidence = 0.04f;
	debug.periodicity = 0.39f;
	debug.harmonic_fit_error = 4.50f;
	debug.local_noise_level = 0.29f;
	debug.spectral_centroid = 0.65f;
	debug.spectral_slope = 1.46f;
	debug.third_octave_ratio = 1.0f;
	debug.harmonic_ratios[1] = 5.60f;
	debug.harmonic_ratios[2] = 0.34f;
	debug.harmonic_ratios[3] = 9.60f;
	debug.harmonic_ratios[4] = 0.16f;
	return debug;
}

FullMixDebugCandidate make_clean_organ_keyboard_octave_up_debug(int midi)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.84f;
	debug.keyboard_score = 0.0f;
	debug.guitar_score = 0.14f;
	debug.vocal_score = 0.0f;
	debug.other_score = 0.86f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.90f;
	debug.periodicity = 0.91f;
	debug.harmonic_fit_error = 0.24f;
	debug.local_noise_level = 0.009f;
	debug.spectral_centroid = 0.45f;
	debug.spectral_slope = 0.86f;
	debug.third_octave_ratio = 0.020f;
	debug.harmonic_ratios[1] = 0.76f;
	debug.harmonic_ratios[2] = 0.87f;
	debug.harmonic_ratios[3] = 0.63f;
	debug.harmonic_ratios[4] = 0.001f;
	return debug;
}

void check_lower_other_pitch_class_keyboard_octave_shadow_is_attenuated(Runner &runner)
{
	static constexpr int kOtherMidi = 60;
	static constexpr int kKeyboardAliasMidi = kOtherMidi + 24;

	NoteGrid other_grid = {};
	set_midi(other_grid, kOtherMidi, 0.70f);
	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kKeyboardAliasMidi, 1.00f);
	InstrumentState keyboard_state = {};
	FullMixOwnership ownership = {};

	attenuate_lower_other_pitch_class_keyboard_octave_shadows(
		keyboard_grid, keyboard_state, other_grid, ownership, -1);
	runner.expect(note_grid_midi_visual_level(keyboard_grid, kKeyboardAliasMidi) <
			      note_grid_midi_visual_level(other_grid, kOtherMidi),
		      "lower other keyboard octave shadow: expected keyboard alias below lower other support");

	NoteGrid protected_keyboard_grid = {};
	set_midi(protected_keyboard_grid, kKeyboardAliasMidi, 1.00f);
	FullMixOwnership protected_ownership = {};
	protected_ownership.debug_candidate_count = 1;
	protected_ownership.debug_candidates[0] =
		make_high_electronic_keyboard_alias_debug(kKeyboardAliasMidi);
	attenuate_lower_other_pitch_class_keyboard_octave_shadows(
		protected_keyboard_grid, keyboard_state, other_grid, protected_ownership, -1);
	runner.expect(note_grid_midi_visual_level(protected_keyboard_grid, kKeyboardAliasMidi) > 0.99f,
		      "lower other keyboard octave shadow: expected electronic keyboard alias to stay bright");
}

void check_low_electronic_keyboard_octave_alias_mirrors_lower_note(Runner &runner)
{
	static constexpr int kLowerMidi = 35;
	static constexpr int kAliasMidi = kLowerMidi + 12;

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.012f;
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.44f;
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_low_electronic_keyboard_octave_alias_debug(kAliasMidi);

	const NoteCandidateList candidates =
		full_mix_display_candidates(ownership, FullMixDisplayRow::Keyboard);
	runner.expect(candidate_list_has_midi(candidates, kLowerMidi),
		      "low electronic keyboard octave alias: expected lower keyboard note candidate");
	runner.expect(!candidate_list_has_midi(candidates, kAliasMidi),
		      "low electronic keyboard octave alias: expected high alias not to be mirrored");

	FullMixOwnership no_lower = ownership;
	no_lower.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.0f;
	const NoteCandidateList no_lower_candidates =
		full_mix_display_candidates(no_lower, FullMixDisplayRow::Keyboard);
	runner.expect(!candidate_list_has_midi(no_lower_candidates, kLowerMidi),
		      "low electronic keyboard octave alias: expected lower support guard");

	FullMixOwnership weak_shape = ownership;
	weak_shape.debug_candidates[0].harmonic_ratios[1] = 1.20f;
	const NoteCandidateList weak_shape_candidates =
		full_mix_display_candidates(weak_shape, FullMixDisplayRow::Keyboard);
	runner.expect(!candidate_list_has_midi(weak_shape_candidates, kLowerMidi),
		      "low electronic keyboard octave alias: expected measured harmonic guard");
}

void check_missing_low_g1_keyboard_octave_alias_mirrors_without_lower_note(Runner &runner)
{
	static constexpr int kLowerMidi = 31;
	static constexpr int kAliasMidi = kLowerMidi + 12;

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.92f;
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kAliasMidi;
	debug.owner = InstrumentKind::Guitar;
	debug.ownership_confidence = 1.0f;
	debug.guitar_score = 1.0f;
	debug.spectral_level = 0.95f;
	debug.pitch_confidence = 0.75f;
	debug.periodicity = 0.72f;
	debug.harmonic_fit_error = 0.06f;
	debug.local_noise_level = 0.45f;
	debug.spectral_centroid = 0.20f;
	debug.spectral_slope = 0.12f;
	debug.harmonic_ratios = {1.0f, 0.45f, 0.10f, 0.05f, 0.02f};

	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Keyboard, debug, ownership) ==
			      kLowerMidi,
		      "missing low G1 keyboard alias: expected lower fundamental display pitch");
	runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Keyboard, debug, kLowerMidi),
		      "missing low G1 keyboard alias: expected measured mirror admission");
	const NoteCandidateList candidates =
		full_mix_display_candidates(ownership, FullMixDisplayRow::Keyboard);
	runner.expect(candidate_list_has_midi(candidates, kLowerMidi),
		      "missing low G1 keyboard alias: expected lower candidate without lower support");
	runner.expect(!candidate_list_has_midi(candidates, kAliasMidi),
		      "missing low G1 keyboard alias: expected octave harmonic to stay hidden");

	FullMixDebugCandidate bass_like = debug;
	bass_like.midi = 40;
	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Keyboard, bass_like, ownership) !=
			      28,
		      "missing low G1 keyboard alias: expected bass-like E2 not to mirror as E1");
}

void check_missing_low_ambiguous_g1_keyboard_octave_alias_mirrors(Runner &runner)
{
	static constexpr int kLowerMidi = 31;
	static constexpr int kAliasMidi = kLowerMidi + 12;

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.92f;
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kAliasMidi;
	debug.owner = InstrumentKind::Ambiguous;
	debug.spectral_level = 0.95f;
	debug.pitch_confidence = 0.74f;
	debug.periodicity = 0.67f;
	debug.harmonic_fit_error = 0.07f;
	debug.local_noise_level = 0.45f;
	debug.spectral_centroid = 0.18f;
	debug.spectral_slope = 0.08f;
	debug.harmonic_ratios = {1.0f, 0.40f, 0.03f, 0.03f, 0.02f};

	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Keyboard, debug, ownership) ==
			      kLowerMidi,
		      "missing ambiguous low G1 keyboard alias: expected lower fundamental display pitch");
	runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Keyboard, debug, kLowerMidi),
		      "missing ambiguous low G1 keyboard alias: expected measured mirror admission");
	const NoteCandidateList candidates =
		full_mix_display_candidates(ownership, FullMixDisplayRow::Keyboard);
	runner.expect(candidate_list_has_midi(candidates, kLowerMidi),
		      "missing ambiguous low G1 keyboard alias: expected lower candidate");
	runner.expect(!candidate_list_has_midi(candidates, kAliasMidi),
		      "missing ambiguous low G1 keyboard alias: expected upper harmonic hidden");

	FullMixDebugCandidate bass_like = debug;
	bass_like.midi = 40;
	bass_like.periodicity = 0.56f;
	bass_like.harmonic_fit_error = 0.03f;
	bass_like.spectral_centroid = 0.04f;
	bass_like.spectral_slope = 0.02f;
	bass_like.harmonic_ratios = {1.0f, 0.06f, 0.01f, 0.01f, 0.01f};
	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Keyboard, bass_like, ownership) !=
			      28,
                  "missing ambiguous low G1 keyboard alias: expected bass-like E2 not to mirror as E1");
}

void check_missing_low_ambiguous_e1_f1_keyboard_octave_aliases(Runner &runner)
{
    for (const int alias_midi : {40, 41}) {
        const int lower_midi = alias_midi - 12;
        FullMixOwnership ownership = {};
        ownership.global_note_levels[static_cast<std::size_t>(alias_midi - kFirstMidi)] = 0.92f;
        ownership.debug_candidate_count = 1;
        FullMixDebugCandidate &debug = ownership.debug_candidates[0];
        debug.midi = alias_midi;
        debug.owner = InstrumentKind::Ambiguous;
        debug.spectral_level = 0.99f;
        debug.pitch_confidence = 0.72f;
        debug.periodicity = 0.56f;
        debug.harmonic_fit_error = 0.04f;
        debug.local_noise_level = 0.53f;
        debug.spectral_centroid = 0.03f;
        debug.spectral_slope = 0.02f;
        debug.harmonic_product_score = 7.5f;
        debug.harmonic_ratios = {1.0f, 0.06f, 0.01f, 0.01f, 0.01f};

        runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Keyboard, debug, ownership) ==
                          lower_midi,
                      "missing ambiguous low keyboard alias: expected lower fundamental display pitch");
        runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Keyboard, debug, lower_midi),
                      "missing ambiguous low keyboard alias: expected measured mirror admission");
        const NoteCandidateList candidates =
            full_mix_display_candidates(ownership, FullMixDisplayRow::Keyboard);
        runner.expect(candidate_list_has_midi(candidates, lower_midi),
                      "missing ambiguous low keyboard alias: expected lower candidate");
        runner.expect(!candidate_list_has_midi(candidates, alias_midi),
                      "missing ambiguous low keyboard alias: expected upper harmonic hidden");

        debug.harmonic_product_score = 6.9f;
        runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Keyboard, debug, ownership) ==
                          alias_midi,
                      "missing ambiguous low keyboard alias: expected weak harmonic-product control not to mirror");
    }
}

void check_other_owned_electronic_keyboard_alias_mirrors_upper_note(Runner &runner)
{
	static constexpr int kAliasMidi = 52;
	static constexpr int kUpperMidi = kAliasMidi + 12;

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.44f;
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] =
		make_other_owned_electronic_keyboard_octave_up_debug(kAliasMidi);

	const NoteCandidateList candidates =
		full_mix_display_candidates(ownership, FullMixDisplayRow::Keyboard);
	runner.expect(candidate_list_has_midi(candidates, kUpperMidi),
		      "other-owned electronic keyboard octave alias: expected upper keyboard note");
	runner.expect(!candidate_list_has_midi(candidates, kAliasMidi),
		      "other-owned electronic keyboard octave alias: expected lower alias not to be mirrored");

	FullMixOwnership weak_shape = ownership;
	weak_shape.debug_candidates[0].harmonic_ratios[3] = 7.80f;
	const NoteCandidateList weak_shape_candidates =
		full_mix_display_candidates(weak_shape, FullMixDisplayRow::Keyboard);
	runner.expect(!candidate_list_has_midi(weak_shape_candidates, kUpperMidi),
		      "other-owned electronic keyboard octave alias: expected measured fourth-partial guard");

	NoteGrid keyboard_grid = {};
	write_note_grid_cell(keyboard_grid, NoteCandidate{kUpperMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState keyboard_state = {};
	write_note_grid_label(keyboard_state, keyboard_grid, -1);
	NoteGrid other_grid = {};
	write_note_grid_cell(other_grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	attenuate_lower_other_pitch_class_keyboard_octave_shadows(keyboard_grid, keyboard_state,
								  other_grid, ownership, -1);
	runner.expect(note_grid_midi_visual_level(keyboard_grid, kUpperMidi) >= 0.95f,
		      "other-owned electronic keyboard octave alias: expected upper mirror to survive lower shadow attenuation");

	NoteGrid weak_keyboard_grid = {};
	write_note_grid_cell(weak_keyboard_grid, NoteCandidate{kUpperMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState weak_keyboard_state = {};
	write_note_grid_label(weak_keyboard_state, weak_keyboard_grid, -1);
	attenuate_lower_other_pitch_class_keyboard_octave_shadows(weak_keyboard_grid,
								  weak_keyboard_state, other_grid,
								  weak_shape, -1);
	runner.expect(note_grid_midi_visual_level(weak_keyboard_grid, kUpperMidi) < 0.90f,
		      "other-owned electronic keyboard octave alias: expected unsupported upper mirror to be attenuated");
}

void check_clean_organ_keyboard_alias_mirrors_supported_upper_note(Runner &runner)
{
	static constexpr int kAliasMidi = 66;
	static constexpr int kUpperMidi = kAliasMidi + 12;

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.70f;
	ownership.global_note_levels[static_cast<std::size_t>(kUpperMidi - kFirstMidi)] = 0.18f;
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_clean_organ_keyboard_octave_up_debug(kAliasMidi);

	const NoteCandidateList candidates =
		full_mix_display_candidates(ownership, FullMixDisplayRow::Keyboard);
	runner.expect(candidate_list_has_midi(candidates, kUpperMidi),
		      "clean organ keyboard octave alias: expected supported upper keyboard note");
	runner.expect(!candidate_list_has_midi(candidates, kAliasMidi),
		      "clean organ keyboard octave alias: expected lower alias not to be mirrored");

	FullMixOwnership weak_upper = ownership;
	weak_upper.global_note_levels[static_cast<std::size_t>(kUpperMidi - kFirstMidi)] = 0.05f;
	const NoteCandidateList weak_upper_candidates =
		full_mix_display_candidates(weak_upper, FullMixDisplayRow::Keyboard);
	runner.expect(!candidate_list_has_midi(weak_upper_candidates, kUpperMidi),
		      "clean organ keyboard octave alias: expected upper support guard");

	FullMixOwnership weak_shape = ownership;
	weak_shape.debug_candidates[0].local_noise_level = 0.040f;
	const NoteCandidateList weak_shape_candidates =
		full_mix_display_candidates(weak_shape, FullMixDisplayRow::Keyboard);
	runner.expect(!candidate_list_has_midi(weak_shape_candidates, kUpperMidi),
		      "clean organ keyboard octave alias: expected measured clean-shape guard");
}

void check_low_confidence_bass_octave_keyboard_alias_visual_cap(Runner &runner)
{
	static constexpr int kBassMidi = 43;
	static constexpr int kKeyboardMidi = kBassMidi - 12;

	NoteGrid bass_grid = {};
	set_midi(bass_grid, kBassMidi, 0.80f);
	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kKeyboardMidi, 0.60f);
	InstrumentState bass_state = {};
	const float before = note_grid_midi_visual_level(bass_grid, kBassMidi);
	suppress_low_confidence_bass_octave_keyboard_alias(
		bass_grid, bass_state, keyboard_grid, kBassMidi, 0.35f);
	const float after = note_grid_midi_visual_level(bass_grid, kBassMidi);
	runner.expect(before >= 0.79f && after <= 0.47f,
		      "low-confidence bass octave alias: expected visual level to be capped by lower keyboard note");
	runner.expect(note_grid_midi_level(bass_grid, kBassMidi) >= 0.79f,
		      "low-confidence bass octave alias: expected detection level to remain unchanged");

	NoteGrid high_confidence_grid = {};
	set_midi(high_confidence_grid, kBassMidi, 0.80f);
	InstrumentState high_confidence_state = {};
	suppress_low_confidence_bass_octave_keyboard_alias(
		high_confidence_grid, high_confidence_state, keyboard_grid, kBassMidi, 0.50f);
	runner.expect(note_grid_midi_visual_level(high_confidence_grid, kBassMidi) >= 0.79f,
		      "low-confidence bass octave alias: expected confident bass to remain bright");

	NoteGrid unsupported_grid = {};
	set_midi(unsupported_grid, kBassMidi, 0.80f);
	NoteGrid empty_keyboard_grid = {};
	InstrumentState unsupported_state = {};
	suppress_low_confidence_bass_octave_keyboard_alias(
		unsupported_grid, unsupported_state, empty_keyboard_grid, kBassMidi, 0.35f);
	runner.expect(note_grid_midi_visual_level(unsupported_grid, kBassMidi) >= 0.79f,
		      "low-confidence bass octave alias: expected unsupported alias to remain unchanged");
}

void check_mixed_other_harmonic_stack_recovers_low_fundamental(Runner &runner)
{
	static constexpr int kFundamentalMidi = 36;
	static constexpr int kFifthMidi = kFundamentalMidi + 19;
	static constexpr int kUpperThirdMidi = kFundamentalMidi + 28;

	NoteGrid other_grid = {};
	set_midi(other_grid, kFifthMidi, 0.92f);
	set_midi(other_grid, kUpperThirdMidi, 0.72f);
	std::array<float, kNoteProbeCount> powers = {};
	powers[static_cast<std::size_t>(kFundamentalMidi - kFirstMidi)] = 0.16f;
	powers[static_cast<std::size_t>(kFifthMidi - kFirstMidi)] = 0.92f;
	powers[static_cast<std::size_t>(kUpperThirdMidi - kFirstMidi)] = 0.72f;
	InstrumentState state = {};
	recover_mixed_other_harmonic_stack_fundamental(other_grid, state, powers);
	runner.expect(note_grid_midi_visual_level(other_grid, kFundamentalMidi) >= 0.44f,
		      "mixed other harmonic stack: expected low fundamental recovery");

	NoteGrid saturated_grid = {};
	const int fundamental_pitch_class = midi_pitch_class(kFundamentalMidi);
	NoteCell &saturated_primary = saturated_grid.cells[fundamental_pitch_class];
	saturated_primary.midi = kFundamentalMidi + 48;
	saturated_primary.level = 1.0f;
	saturated_primary.visual_level = 1.0f;
	saturated_primary.active = true;
	std::size_t saturated_row = 0;
	for (auto &row : saturated_grid.rows) {
		NoteCell &cell = row[fundamental_pitch_class];
		cell.midi = kFundamentalMidi + 60 + static_cast<int>(saturated_row++) * 12;
		cell.level = 0.80f;
		cell.visual_level = 0.80f;
		cell.active = true;
	}
	set_midi(saturated_grid, kFifthMidi, 0.92f);
	set_midi(saturated_grid, kUpperThirdMidi, 0.72f);
	InstrumentState saturated_state = {};
	recover_mixed_other_harmonic_stack_fundamental(saturated_grid, saturated_state, powers);
	runner.expect(note_grid_midi_visual_level(saturated_grid, kFundamentalMidi) >= 0.44f,
		      "mixed other harmonic stack: expected low fundamental to replace a saturated octave column");

	NoteGrid weak_grid = {};
	set_midi(weak_grid, kFifthMidi, 0.92f);
	std::array<float, kNoteProbeCount> weak_powers = {};
	weak_powers[static_cast<std::size_t>(kFundamentalMidi - kFirstMidi)] = 0.16f;
	weak_powers[static_cast<std::size_t>(kFifthMidi - kFirstMidi)] = 0.92f;
	InstrumentState weak_state = {};
	recover_mixed_other_harmonic_stack_fundamental(weak_grid, weak_state, weak_powers);
	runner.expect(note_grid_midi_visual_level(weak_grid, kFundamentalMidi) <= 0.001f,
		      "mixed other harmonic stack: expected one-partial profile to remain unpromoted");

	NoteGrid bass_grid = {};
	set_midi(bass_grid, kFundamentalMidi, 0.50f);
	NoteGrid bass_anchored_grid = {};
	set_midi(bass_anchored_grid, kFifthMidi, 0.92f);
	set_midi(bass_anchored_grid, kUpperThirdMidi, 0.72f);
	std::array<float, kNoteProbeCount> bass_anchored_powers = {};
	bass_anchored_powers[static_cast<std::size_t>(kFifthMidi - kFirstMidi)] = 0.92f;
	bass_anchored_powers[static_cast<std::size_t>(kUpperThirdMidi - kFirstMidi)] = 0.72f;
	InstrumentState bass_anchored_state = {};
	recover_mixed_other_harmonic_stack_fundamental(
		bass_anchored_grid, bass_anchored_state, bass_anchored_powers, &bass_grid);
	runner.expect(note_grid_midi_visual_level(bass_anchored_grid, kFundamentalMidi) >= 0.44f,
		      "mixed other harmonic stack: expected bass-anchored recovery without low probe");

	NoteGrid dim_grid = {};
	set_midi(dim_grid, kFundamentalMidi, 0.22f);
	set_midi(dim_grid, kFifthMidi, 0.92f);
	set_midi(dim_grid, kUpperThirdMidi, 0.72f);
	InstrumentState dim_state = {};
	recover_mixed_other_harmonic_stack_fundamental(dim_grid, dim_state, powers);
	runner.expect(note_grid_midi_visual_level(dim_grid, kFundamentalMidi) >= 0.44f,
		      "mixed other harmonic stack: expected dim fundamental to be restored");
}

void check_ambiguous_electronic_keyboard_promotes_exact_lower_octave(Runner &runner)
{
	static constexpr int kLowerMidi = 48;
	static constexpr int kAliasMidi = kLowerMidi + 12;

	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{kLowerMidi, 0.25f}, 1.0f, 1.0f);
	InstrumentState state = {};
	write_note_grid_label(state, grid, -1);

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 1.0f;
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kLowerMidi;
	debug.owner = InstrumentKind::Ambiguous;
	debug.ownership_confidence = 0.55f;
	debug.keyboard_score = 0.55f;
	debug.guitar_score = 0.45f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.74f;
	debug.periodicity = 0.77f;
	debug.harmonic_fit_error = 0.29f;
	debug.local_noise_level = 0.29f;
	debug.harmonic_ratios[1] = 0.28f;
	debug.harmonic_ratios[2] = 0.83f;
	debug.harmonic_ratios[3] = 0.49f;
	debug.harmonic_ratios[4] = 0.44f;

	prefer_exact_debug_keyboard_lower_octave_primary(grid, state, ownership, -1);
	const NoteCell primary = note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kLowerMidi));
	runner.expect(primary.active && primary.midi == kLowerMidi,
		      "ambiguous electronic keyboard octave: expected measured lower octave primary");

	NoteGrid guitar_dominant_grid = {};
	write_note_grid_cell(guitar_dominant_grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(guitar_dominant_grid, NoteCandidate{kLowerMidi, 0.25f}, 1.0f, 1.0f);
	InstrumentState guitar_dominant_state = {};
	write_note_grid_label(guitar_dominant_state, guitar_dominant_grid, -1);
	FullMixOwnership guitar_dominant = ownership;
	guitar_dominant.debug_candidates[0].keyboard_score = 0.34f;
	guitar_dominant.debug_candidates[0].guitar_score = 0.80f;
	prefer_exact_debug_keyboard_lower_octave_primary(guitar_dominant_grid, guitar_dominant_state,
							 guitar_dominant, -1);
	const NoteCell guarded_primary =
		note_grid_primary_cell_for_pitch_class(guitar_dominant_grid, midi_pitch_class(kLowerMidi));
	runner.expect(guarded_primary.active && guarded_primary.midi == kAliasMidi,
		      "ambiguous electronic keyboard octave: expected guitar-dominant alias to stay primary");
}

void check_raw_supported_mid_keyboard_lower_octave_promotes_alias(Runner &runner)
{
	static constexpr int kLowerMidi = 59;
	static constexpr int kAliasMidi = kLowerMidi + 24;

	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState state = {};
	write_note_grid_label(state, grid, -1);

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.64f;
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.80f;
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kAliasMidi;
	debug.owner = InstrumentKind::Keyboard;
	debug.ownership_confidence = 0.90f;
	debug.keyboard_score = 0.90f;
	debug.spectral_level = 0.95f;
	debug.pitch_confidence = 0.88f;
	debug.periodicity = 0.74f;

	std::array<float, kNoteProbeCount> powers = {};
	std::array<float, kNoteProbeCount> raw_powers = {};
	set_probe_level(powers, kLowerMidi, 0.64f);
	set_probe_level(powers, kAliasMidi, 0.82f);
	set_probe_level(raw_powers, kLowerMidi, 0.64f);
	set_probe_level(raw_powers, kLowerMidi + 12, 0.78f);
	set_probe_level(raw_powers, kAliasMidi, 0.82f);

	prefer_raw_supported_mid_keyboard_lower_octave_primary(grid, state, ownership, powers,
							       raw_powers, -1);
	const NoteCell primary =
		note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kLowerMidi));
	runner.expect(primary.active && primary.midi == kLowerMidi,
		      "mid keyboard lower octave: expected raw-supported B3 to replace B5 alias");

	{
		static constexpr int kAdjacentLowerMidi = 41;
		static constexpr int kAdjacentAliasMidi = kAdjacentLowerMidi + 12;
		NoteGrid adjacent_grid = {};
		write_note_grid_cell(adjacent_grid, NoteCandidate{kAdjacentAliasMidi, 0.90f}, 1.0f, 1.0f);
		InstrumentState adjacent_state = {};
		write_note_grid_label(adjacent_state, adjacent_grid, -1);

		FullMixOwnership adjacent_ownership = {};
		adjacent_ownership.global_note_levels[static_cast<std::size_t>(kAdjacentLowerMidi -
											kFirstMidi)] = 0.58f;
		adjacent_ownership.global_note_levels[static_cast<std::size_t>(kAdjacentAliasMidi -
											kFirstMidi)] = 0.72f;
		adjacent_ownership.debug_candidate_count = 1;
		FullMixDebugCandidate &adjacent_debug = adjacent_ownership.debug_candidates[0];
		adjacent_debug.midi = kAdjacentAliasMidi;
		adjacent_debug.owner = InstrumentKind::Keyboard;
		adjacent_debug.ownership_confidence = 0.88f;
		adjacent_debug.keyboard_score = 0.90f;
		adjacent_debug.spectral_level = 0.84f;
		adjacent_debug.pitch_confidence = 0.80f;
		adjacent_debug.periodicity = 0.70f;
		adjacent_debug.harmonic_fit_error = 0.09f;
		adjacent_debug.local_noise_level = 0.24f;
		adjacent_debug.harmonic_ratios[1] = 0.20f;

		std::array<float, kNoteProbeCount> adjacent_powers = {};
		std::array<float, kNoteProbeCount> adjacent_raw_powers = {};
		set_probe_level(adjacent_powers, kAdjacentLowerMidi, 0.58f);
		set_probe_level(adjacent_powers, kAdjacentAliasMidi, 0.72f);
		set_probe_level(adjacent_raw_powers, kAdjacentLowerMidi, 0.60f);
		set_probe_level(adjacent_raw_powers, kAdjacentAliasMidi, 0.72f);

		prefer_raw_supported_mid_keyboard_lower_octave_primary(
			adjacent_grid, adjacent_state, adjacent_ownership, adjacent_powers,
			adjacent_raw_powers, -1);
		const NoteCell adjacent_primary = note_grid_primary_cell_for_pitch_class(
			adjacent_grid, midi_pitch_class(kAdjacentLowerMidi));
		runner.expect(adjacent_primary.active && adjacent_primary.midi == kAdjacentLowerMidi,
			      "mid keyboard lower octave: expected raw-supported F2 to replace F3 alias");

		NoteGrid weak_adjacent_grid = {};
		write_note_grid_cell(weak_adjacent_grid, NoteCandidate{kAdjacentAliasMidi, 0.90f}, 1.0f,
				     1.0f);
		InstrumentState weak_adjacent_state = {};
		write_note_grid_label(weak_adjacent_state, weak_adjacent_grid, -1);
		FullMixOwnership weak_adjacent_ownership = adjacent_ownership;
		weak_adjacent_ownership.global_note_levels[static_cast<std::size_t>(
			kAdjacentLowerMidi - kFirstMidi)] = 0.20f;
		std::array<float, kNoteProbeCount> weak_adjacent_powers = {};
		std::array<float, kNoteProbeCount> weak_adjacent_raw_powers = {};
		set_probe_level(weak_adjacent_powers, kAdjacentLowerMidi, 0.20f);
		set_probe_level(weak_adjacent_powers, kAdjacentAliasMidi, 0.72f);
		set_probe_level(weak_adjacent_raw_powers, kAdjacentLowerMidi, 0.20f);
		set_probe_level(weak_adjacent_raw_powers, kAdjacentAliasMidi, 0.72f);
		prefer_raw_supported_mid_keyboard_lower_octave_primary(
			weak_adjacent_grid, weak_adjacent_state, weak_adjacent_ownership,
			weak_adjacent_powers, weak_adjacent_raw_powers, -1);
		const NoteCell weak_adjacent_primary = note_grid_primary_cell_for_pitch_class(
			weak_adjacent_grid, midi_pitch_class(kAdjacentLowerMidi));
		runner.expect(weak_adjacent_primary.active &&
				      weak_adjacent_primary.midi == kAdjacentAliasMidi,
			      "mid keyboard lower octave: expected weak adjacent lower support to keep alias");

		NoteGrid guitar_adjacent_grid = {};
		write_note_grid_cell(guitar_adjacent_grid, NoteCandidate{kAdjacentAliasMidi, 0.90f},
				     1.0f, 1.0f);
		InstrumentState guitar_adjacent_state = {};
		write_note_grid_label(guitar_adjacent_state, guitar_adjacent_grid, -1);
		FullMixOwnership guitar_adjacent_ownership = adjacent_ownership;
		FullMixDebugCandidate &guitar_adjacent_debug =
			guitar_adjacent_ownership.debug_candidates[0];
		guitar_adjacent_debug.owner = InstrumentKind::Guitar;
		guitar_adjacent_debug.keyboard_score = 0.0f;
		guitar_adjacent_debug.guitar_score = 0.95f;
		guitar_adjacent_debug.harmonic_ratios[1] = 0.0f;
		guitar_adjacent_debug.harmonic_ratios[3] = 0.0f;
		guitar_adjacent_debug.spectral_centroid = 0.0f;
		prefer_raw_supported_mid_keyboard_lower_octave_primary(
			guitar_adjacent_grid, guitar_adjacent_state, guitar_adjacent_ownership,
			adjacent_powers, adjacent_raw_powers, -1);
		const NoteCell guitar_adjacent_primary = note_grid_primary_cell_for_pitch_class(
			guitar_adjacent_grid, midi_pitch_class(kAdjacentLowerMidi));
		runner.expect(guitar_adjacent_primary.active &&
				      guitar_adjacent_primary.midi == kAdjacentAliasMidi,
			      "mid keyboard lower octave: expected unsupported adjacent guitar alias to stay primary");
	}

	NoteGrid weak_grid = {};
	write_note_grid_cell(weak_grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState weak_state = {};
	write_note_grid_label(weak_state, weak_grid, -1);
	FullMixOwnership weak_ownership = ownership;
	weak_ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.18f;
	std::array<float, kNoteProbeCount> weak_powers = {};
	std::array<float, kNoteProbeCount> weak_raw_powers = {};
	set_probe_level(weak_powers, kLowerMidi, 0.18f);
	set_probe_level(weak_powers, kAliasMidi, 0.82f);
	set_probe_level(weak_raw_powers, kLowerMidi, 0.18f);
	set_probe_level(weak_raw_powers, kLowerMidi + 12, 0.78f);
	set_probe_level(weak_raw_powers, kAliasMidi, 0.82f);
	prefer_raw_supported_mid_keyboard_lower_octave_primary(weak_grid, weak_state, weak_ownership,
							       weak_powers, weak_raw_powers, -1);
	const NoteCell weak_primary =
		note_grid_primary_cell_for_pitch_class(weak_grid, midi_pitch_class(kLowerMidi));
	runner.expect(weak_primary.active && weak_primary.midi == kAliasMidi,
		      "mid keyboard lower octave: expected weak lower support to keep high alias");

	NoteGrid non_keyboard_alias_grid = {};
	write_note_grid_cell(non_keyboard_alias_grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState non_keyboard_alias_state = {};
	write_note_grid_label(non_keyboard_alias_state, non_keyboard_alias_grid, -1);
	FullMixOwnership non_keyboard_alias = ownership;
	FullMixDebugCandidate &non_keyboard_debug = non_keyboard_alias.debug_candidates[0];
	non_keyboard_debug.owner = InstrumentKind::Guitar;
	non_keyboard_debug.keyboard_score = 0.0f;
	non_keyboard_debug.guitar_score = 1.0f;
	non_keyboard_debug.spectral_level = 1.0f;
	non_keyboard_debug.pitch_confidence = 0.92f;
	non_keyboard_debug.periodicity = 0.86f;
	non_keyboard_debug.harmonic_fit_error = 0.14f;
	non_keyboard_debug.local_noise_level = 0.005f;
	non_keyboard_debug.spectral_centroid = 0.20f;
	non_keyboard_debug.spectral_slope = 0.06f;
	non_keyboard_debug.harmonic_ratios[1] = 0.66f;
	non_keyboard_debug.harmonic_ratios[2] = 0.035f;
	non_keyboard_debug.harmonic_ratios[3] = 0.009f;
	non_keyboard_debug.harmonic_ratios[4] = 0.001f;
	prefer_raw_supported_mid_keyboard_lower_octave_primary(
		non_keyboard_alias_grid, non_keyboard_alias_state, non_keyboard_alias, powers, raw_powers,
		-1);
	const NoteCell non_keyboard_primary =
		note_grid_primary_cell_for_pitch_class(non_keyboard_alias_grid,
						       midi_pitch_class(kLowerMidi));
	runner.expect(non_keyboard_primary.active && non_keyboard_primary.midi == kLowerMidi,
		      "mid keyboard lower octave: expected display-supported non-keyboard alias to fold to raw lower note");

	NoteGrid unsupported_grid = {};
	write_note_grid_cell(unsupported_grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState unsupported_state = {};
	write_note_grid_label(unsupported_state, unsupported_grid, -1);
	FullMixOwnership unsupported_ownership = ownership;
	unsupported_ownership.debug_candidates[0].owner = InstrumentKind::Guitar;
	unsupported_ownership.debug_candidates[0].keyboard_score = 0.0f;
	unsupported_ownership.debug_candidates[0].guitar_score = 0.95f;
	prefer_raw_supported_mid_keyboard_lower_octave_primary(
		unsupported_grid, unsupported_state, unsupported_ownership, powers, raw_powers, -1);
	const NoteCell unsupported_primary =
		note_grid_primary_cell_for_pitch_class(unsupported_grid, midi_pitch_class(kLowerMidi));
	runner.expect(unsupported_primary.active && unsupported_primary.midi == kAliasMidi,
		      "mid keyboard lower octave: expected unsupported guitar alias to stay primary");
}

void check_measured_low_keyboard_octave_alias_becomes_primary(Runner &runner)
{
	static constexpr int kLowerMidi = 35;
	static constexpr int kAliasMidi = kLowerMidi + 12;

	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{kLowerMidi, 0.18f}, 1.0f, 1.0f);
	InstrumentState state = {};
	write_note_grid_label(state, grid, -1);

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.012f;
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.44f;
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = make_low_electronic_keyboard_octave_alias_debug(kAliasMidi);

	std::array<float, kNoteProbeCount> powers = {};
	std::array<float, kNoteProbeCount> raw_powers = {};
	set_probe_level(powers, kLowerMidi, 0.012f);
	set_probe_level(powers, kAliasMidi, 0.44f);
	set_probe_level(raw_powers, kLowerMidi, 0.012f);
	set_probe_level(raw_powers, kAliasMidi, 0.44f);

	prefer_measured_low_keyboard_octave_alias_primary(grid, state, ownership, powers, raw_powers,
							  -1);
	const NoteCell primary =
		note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kLowerMidi));
	runner.expect(primary.active && primary.midi == kLowerMidi,
		      "low keyboard octave alias primary: expected supported lower note to replace alias");

	NoteGrid unsupported_grid = {};
	write_note_grid_cell(unsupported_grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState unsupported_state = {};
	write_note_grid_label(unsupported_state, unsupported_grid, -1);
	FullMixOwnership unsupported_ownership = ownership;
	unsupported_ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi -
										kFirstMidi)] = 0.0f;
	std::array<float, kNoteProbeCount> unsupported_powers = {};
	std::array<float, kNoteProbeCount> unsupported_raw_powers = {};
	set_probe_level(unsupported_powers, kAliasMidi, 0.44f);
	set_probe_level(unsupported_raw_powers, kAliasMidi, 0.44f);

	prefer_measured_low_keyboard_octave_alias_primary(unsupported_grid, unsupported_state,
							  unsupported_ownership,
							  unsupported_powers,
							  unsupported_raw_powers, -1);
	const NoteCell unsupported_primary = note_grid_primary_cell_for_pitch_class(
		unsupported_grid, midi_pitch_class(kLowerMidi));
	runner.expect(unsupported_primary.active && unsupported_primary.midi == kAliasMidi,
		      "low keyboard octave alias primary: expected alias without lower support to stay primary");
}

void check_measured_low_keyboard_double_octave_alias_becomes_primary(Runner &runner)
{
	static constexpr int kLowerMidi = 25;
	static constexpr int kAliasMidi = kLowerMidi + 24;

	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState state = {};
	write_note_grid_label(state, grid, -1);

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.078f;
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.60f;
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kAliasMidi;
	debug.owner = InstrumentKind::Keyboard;
	debug.ownership_confidence = 1.0f;
	debug.keyboard_score = 1.0f;
	// Keep this a shared-pitch recovery case, not the clean instrumental profile
	// that is intentionally blocked from the Vocal display row.
	debug.vocal_score = 0.20f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.76f;
	debug.periodicity = 0.61f;
	debug.harmonic_fit_error = 0.049f;
	debug.local_noise_level = 0.38f;
	debug.harmonic_ratios[1] = 0.015f;
	debug.harmonic_ratios[2] = 0.072f;
	debug.harmonic_ratios[3] = 0.014f;
	debug.harmonic_ratios[4] = 0.002f;

	std::array<float, kNoteProbeCount> powers = {};
	std::array<float, kNoteProbeCount> raw_powers = {};
	set_probe_level(powers, kLowerMidi, 0.078f);
	set_probe_level(powers, kAliasMidi, 0.60f);
	set_probe_level(raw_powers, kLowerMidi, 0.078f);
	set_probe_level(raw_powers, kAliasMidi, 0.60f);

	prefer_measured_low_keyboard_octave_alias_primary(grid, state, ownership, powers, raw_powers,
							  -1);
	const NoteCell primary =
		note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kLowerMidi));
	runner.expect(primary.active && primary.midi == kLowerMidi,
		      "low keyboard double-octave alias primary: expected lower note to replace C3/C#3 alias");

	NoteGrid unsupported_grid = {};
	write_note_grid_cell(unsupported_grid, NoteCandidate{kAliasMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState unsupported_state = {};
	write_note_grid_label(unsupported_state, unsupported_grid, -1);
	FullMixOwnership unsupported_ownership = ownership;
	unsupported_ownership.debug_candidates[0].harmonic_ratios[2] = 0.20f;
	prefer_measured_low_keyboard_octave_alias_primary(unsupported_grid, unsupported_state,
							  unsupported_ownership, powers, raw_powers,
							  -1);
	const NoteCell unsupported_primary = note_grid_primary_cell_for_pitch_class(
		unsupported_grid, midi_pitch_class(kLowerMidi));
	runner.expect(unsupported_primary.active && unsupported_primary.midi == kAliasMidi,
		      "low keyboard double-octave alias primary: expected stronger third partial to keep alias");
}

void check_lower_non_guitar_pitch_class_guitar_octave_shadow_uses_measured_levels(Runner &runner)
{
	static constexpr int kKeyboardMidi = 45;
	static constexpr int kGuitarAliasMidi = kKeyboardMidi + 12;

	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kKeyboardMidi, 0.50f);
	NoteGrid other_grid = {};
	NoteGrid guitar_grid = {};
	set_midi(guitar_grid, kGuitarAliasMidi, 0.70f);
	InstrumentState guitar_state = {};
	FullMixOwnership ownership = {};

	attenuate_lower_non_guitar_pitch_class_guitar_octave_shadows(
		guitar_grid, guitar_state, keyboard_grid, other_grid, ownership, -1);
	runner.expect(note_grid_midi_visual_level(guitar_grid, kGuitarAliasMidi) < 0.50f,
		      "lower non-guitar guitar octave shadow: expected measured alias level to attenuate");
	runner.expect(note_grid_midi_level(guitar_grid, kGuitarAliasMidi) < 0.50f,
		      "lower non-guitar guitar octave shadow: expected row level to attenuate");

	NoteGrid measured_threshold_keyboard_grid = {};
	set_midi(measured_threshold_keyboard_grid, kKeyboardMidi, 0.50f);
	NoteGrid measured_threshold_guitar_grid = {};
	set_midi(measured_threshold_guitar_grid, kGuitarAliasMidi, 0.66f);
	attenuate_lower_non_guitar_pitch_class_guitar_octave_shadows(
		measured_threshold_guitar_grid, guitar_state, measured_threshold_keyboard_grid, other_grid,
		ownership, -1);
	runner.expect(note_grid_midi_visual_level(measured_threshold_guitar_grid, kGuitarAliasMidi) < 0.50f,
		      "lower non-guitar guitar octave shadow: expected measured 66% alias to attenuate");

	NoteGrid below_threshold_guitar_grid = {};
	set_midi(below_threshold_guitar_grid, kGuitarAliasMidi, 0.65f);
	attenuate_lower_non_guitar_pitch_class_guitar_octave_shadows(
		below_threshold_guitar_grid, guitar_state, measured_threshold_keyboard_grid, other_grid,
		ownership, -1);
	runner.expect(note_grid_midi_visual_level(below_threshold_guitar_grid, kGuitarAliasMidi) > 0.64f,
		      "lower non-guitar guitar octave shadow: expected sub-threshold alias to stay bright");

	NoteGrid protected_keyboard_grid = {};
	set_midi(protected_keyboard_grid, kKeyboardMidi, 0.44f);
	NoteGrid protected_guitar_grid = {};
	set_midi(protected_guitar_grid, kGuitarAliasMidi, 0.70f);
	attenuate_lower_non_guitar_pitch_class_guitar_octave_shadows(
		protected_guitar_grid, guitar_state, protected_keyboard_grid, other_grid, ownership, -1);
	runner.expect(note_grid_midi_visual_level(protected_guitar_grid, kGuitarAliasMidi) > 0.69f,
		      "lower non-guitar guitar octave shadow: expected weak support to leave alias bright");
}

void check_final_low_bass_harmonic_alias_cap(Runner &runner)
{
	static constexpr int kBassMidi = 29;
	static constexpr int kGuitarAliasMidi = kBassMidi + 12;
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, kBassMidi, 0.50f);
	set_probe_level(powers, kGuitarAliasMidi, 0.80f);

	NoteGrid grid = {};
	set_midi(grid, kGuitarAliasMidi, 1.0f);
	FullMixOwnership ownership = {};
	cap_final_low_bass_harmonic_aliases(grid, ownership, powers, kBassMidi, 0.50f,
						   InstrumentKind::Guitar);
	runner.expect(note_grid_midi_level(grid, kGuitarAliasMidi) <= 0.41f,
			      "final bass harmonic cap: expected weak guitar alias to be capped");

	NoteGrid protected_grid = {};
	set_midi(protected_grid, kGuitarAliasMidi, 1.0f);
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kGuitarAliasMidi;
	debug.owner = InstrumentKind::Guitar;
	debug.ownership_confidence = 0.80f;
	cap_final_low_bass_harmonic_aliases(protected_grid, ownership, powers, kBassMidi, 0.50f,
						   InstrumentKind::Guitar);
	runner.expect(note_grid_midi_level(protected_grid, kGuitarAliasMidi) > 0.99f,
			      "final bass harmonic cap: expected confident guitar owner to remain bright");

	NoteGrid weak_bass_grid = {};
	set_midi(weak_bass_grid, kGuitarAliasMidi, 1.0f);
	cap_final_low_bass_harmonic_aliases(weak_bass_grid, ownership, powers, kBassMidi, 0.29f,
						   InstrumentKind::Guitar);
	runner.expect(note_grid_midi_level(weak_bass_grid, kGuitarAliasMidi) > 0.99f,
			      "final bass harmonic cap: expected weak bass confidence to leave alias bright");
}

void check_final_low_keyboard_display_recovery(Runner &runner)
{
	InstrumentState keyboard_state = {};
	NoteGrid low_keyboard_grid = {};
	NoteGrid low_keyboard_other_grid = {};
	set_midi(low_keyboard_other_grid, 41, 0.90f); // F2 -> recover F1.
	recover_final_low_keyboard_display_note(low_keyboard_grid, keyboard_state,
										 low_keyboard_other_grid);
	runner.expect(note_grid_midi_visual_level(low_keyboard_grid, 29) >= 0.38f,
				      "low keyboard recovery: expected strong low Other octave to recover keyboard F1");

	NoteGrid weak_keyboard_grid = {};
	NoteGrid weak_keyboard_other_grid = {};
	set_midi(weak_keyboard_other_grid, 41, 0.84f);
	recover_final_low_keyboard_display_note(weak_keyboard_grid, keyboard_state,
										 weak_keyboard_other_grid);
	runner.expect(note_grid_midi_level(weak_keyboard_grid, 29) == 0.0f,
				      "low keyboard recovery: expected sub-threshold Other octave to stay out");

	NoteGrid shared_keyboard_grid = {};
	NoteGrid shared_other_grid = {};
	set_midi(shared_other_grid, 60, 0.95f); // C4, exact Other pitch.
	recover_final_low_keyboard_display_note(shared_keyboard_grid, keyboard_state,
										 shared_other_grid);
	runner.expect(note_grid_midi_visual_level(shared_keyboard_grid, 60) >= 0.34f,
				      "low keyboard recovery: expected strong exact Other pitch on keyboard row");

	NoteGrid weak_shared_keyboard_grid = {};
	NoteGrid weak_shared_other_grid = {};
	set_midi(weak_shared_other_grid, 60, 0.87f);
	recover_final_low_keyboard_display_note(weak_shared_keyboard_grid, keyboard_state,
										 weak_shared_other_grid);
	runner.expect(note_grid_midi_level(weak_shared_keyboard_grid, 60) == 0.0f,
				      "low keyboard recovery: expected weak exact Other pitch to stay out");

	NoteGrid low_bass_grid = {};
	set_midi(low_bass_grid, 56, 1.00f); // G#3, low guitar/bass overlap.
	NoteGrid low_bass_guitar_grid = {};
	InstrumentState low_bass_guitar_state = {};
	recover_final_low_guitar_display_note(low_bass_guitar_grid, low_bass_guitar_state,
									 low_bass_grid, 0.60f);
	runner.expect(note_grid_midi_visual_level(low_bass_guitar_grid, 56) >= 0.34f,
				      "low guitar recovery: expected low-confidence bass pitch on guitar row");

	NoteGrid confident_bass_guitar_grid = {};
	recover_final_low_guitar_display_note(confident_bass_guitar_grid, low_bass_guitar_state,
									 low_bass_grid, 0.70f);
	runner.expect(note_grid_midi_level(confident_bass_guitar_grid, 56) == 0.0f,
				      "low guitar recovery: expected confident bass pitch to stay bass-only");

}

FullMixDebugCandidate make_non_guitar_owned_guitar_alias_debug(int midi, InstrumentKind owner)
{
	FullMixDebugCandidate debug = {};
	debug.midi = midi;
	debug.owner = owner;
	debug.ownership_confidence = 0.88f;
	debug.guitar_score = owner == InstrumentKind::Guitar ? 0.88f : 0.12f;
	debug.other_score = owner == InstrumentKind::Guitar ? 0.00f : 0.88f;
	debug.spectral_level = 0.70f;
	debug.pitch_confidence = 0.83f;
	debug.periodicity = 0.85f;
	debug.harmonicity = 1.80f;
	debug.harmonic_fit_error = 0.12f;
	debug.local_noise_level = 0.25f;
	debug.spectral_centroid = 0.32f;
	debug.spectral_slope = 0.10f;
	return debug;
}

void check_non_guitar_owned_guitar_octave_alias_display_is_suppressed(Runner &runner)
{
	static constexpr int kLowerMidi = 45;
	static constexpr int kAliasMidi = kLowerMidi + 12;

	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 2;
	ownership.debug_candidates[0] =
		make_non_guitar_owned_guitar_alias_debug(kAliasMidi, InstrumentKind::Other);
	ownership.debug_candidates[1] =
		make_non_guitar_owned_guitar_alias_debug(kLowerMidi, InstrumentKind::Other);
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.70f;
	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.56f;
	NoteCandidate alias = {};
	alias.midi = kAliasMidi;
	alias.score = 0.70f;
	alias.ownership_confidence = 0.82f;

	runner.expect(guitar_display_candidate_shadowed_by_non_guitar_pitch(ownership, alias),
		      "non-guitar-owned guitar octave alias: expected upper other-owned alias to suppress");

	FullMixOwnership guitar_owned = ownership;
	guitar_owned.debug_candidates[0] =
		make_non_guitar_owned_guitar_alias_debug(kAliasMidi, InstrumentKind::Guitar);
	runner.expect(!guitar_display_candidate_shadowed_by_non_guitar_pitch(guitar_owned, alias),
		      "non-guitar-owned guitar octave alias: expected guitar-owned upper note to stay visible");

	FullMixOwnership weak_lower = ownership;
	weak_lower.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.44f;
	runner.expect(!guitar_display_candidate_shadowed_by_non_guitar_pitch(weak_lower, alias),
		      "non-guitar-owned guitar octave alias: expected weak lower support to leave alias visible");
}

void check_other_dominant_same_pitch_guitar_display_is_pruned(Runner &runner)
{
	static constexpr int kMidi = 51;

	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0].midi = kMidi;
	ownership.debug_candidates[0].owner = InstrumentKind::Other;
	ownership.debug_candidates[0].ownership_confidence = 0.86f;
	ownership.debug_candidates[0].other_score = 0.873f;
	ownership.debug_candidates[0].guitar_score = 0.127f;
	ownership.debug_candidates[0].keyboard_score = 0.0f;
	ownership.debug_candidates[0].spectral_level = 0.52f;
	ownership.debug_candidates[0].pitch_confidence = 0.36f;
	ownership.debug_candidates[0].periodicity = 0.70f;
	ownership.debug_candidates[0].harmonic_fit_error = 0.52f;
	ownership.debug_candidates[0].local_noise_level = 0.23f;
	ownership.global_note_levels[static_cast<std::size_t>(kMidi - kFirstMidi)] = 0.70f;

	NoteCandidateList candidates;
	candidates.push_back(NoteCandidate{kMidi, 1.0f, 0.86f});
	const NoteCandidateList pruned =
		prune_shadowed_full_mix_guitar_display_candidates(ownership, candidates);
	runner.expect(!candidate_list_has_midi(pruned, kMidi),
		      "other-dominant same-pitch guitar display: expected measured other-owned row to prune guitar");

	FullMixOwnership protected_by_keyboard = ownership;
	protected_by_keyboard.debug_candidates[0].keyboard_score = 0.02f;
	const NoteCandidateList keyboard_protected =
		prune_shadowed_full_mix_guitar_display_candidates(protected_by_keyboard, candidates);
	runner.expect(candidate_list_has_midi(keyboard_protected, kMidi),
		      "other-dominant same-pitch guitar display: expected keyboard-supported candidate to stay");

	FullMixOwnership protected_by_guitar_score = ownership;
	protected_by_guitar_score.debug_candidates[0].guitar_score = 0.18f;
	const NoteCandidateList guitar_score_protected =
		prune_shadowed_full_mix_guitar_display_candidates(protected_by_guitar_score, candidates);
	runner.expect(candidate_list_has_midi(guitar_score_protected, kMidi),
		      "other-dominant same-pitch guitar display: expected stronger guitar score to stay");
}

void check_other_dominant_octave_alias_guitar_display_is_pruned(Runner &runner)
{
	static constexpr int kLowerMidi = 51;
	static constexpr int kAlias12 = kLowerMidi + 12;
	static constexpr int kAlias24 = kLowerMidi + 24;

	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 3;
	ownership.debug_candidates[0].midi = kAlias12;
	ownership.debug_candidates[0].owner = InstrumentKind::Guitar;
	ownership.debug_candidates[0].ownership_confidence = 0.88f;
	ownership.debug_candidates[0].guitar_score = 0.42f;
	ownership.debug_candidates[0].spectral_level = 0.52f;
	ownership.debug_candidates[0].pitch_confidence = 0.32f;
	ownership.debug_candidates[0].periodicity = 0.70f;
	ownership.debug_candidates[0].harmonicity = 0.70f;
	ownership.debug_candidates[0].harmonic_fit_error = 0.52f;
	ownership.debug_candidates[0].local_noise_level = 0.22f;
	ownership.debug_candidates[0].spectral_centroid = 0.50f;
	ownership.debug_candidates[0].spectral_slope = 0.64f;
	ownership.debug_candidates[1] = ownership.debug_candidates[0];
	ownership.debug_candidates[1].midi = kAlias24;
	ownership.debug_candidates[2].midi = kLowerMidi;
	ownership.debug_candidates[2].owner = InstrumentKind::Other;
	ownership.debug_candidates[2].ownership_confidence = 0.86f;
	ownership.debug_candidates[2].other_score = 0.90f;
	ownership.debug_candidates[2].guitar_score = 0.10f;
	ownership.debug_candidates[2].keyboard_score = 0.0f;
	ownership.debug_candidates[2].spectral_level = 0.78f;
	ownership.debug_candidates[2].pitch_confidence = 0.51f;
	ownership.debug_candidates[2].periodicity = 0.72f;
	ownership.debug_candidates[2].harmonic_fit_error = 0.30f;
	ownership.debug_candidates[2].local_noise_level = 0.24f;

	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 1.0f;
	ownership.global_note_levels[static_cast<std::size_t>(kAlias12 - kFirstMidi)] = 0.70f;
	ownership.global_note_levels[static_cast<std::size_t>(kAlias24 - kFirstMidi)] = 0.62f;

	NoteCandidateList candidates;
	candidates.push_back(NoteCandidate{kAlias12, 0.70f, 0.88f});
	candidates.push_back(NoteCandidate{kAlias24, 0.62f, 0.88f});
	const NoteCandidateList pruned =
		prune_shadowed_full_mix_guitar_display_candidates(ownership, candidates);
	runner.expect(candidate_list_has_midi(pruned, kAlias12),
		      "other-dominant octave alias guitar display: expected +12 alias to stay");
	runner.expect(!candidate_list_has_midi(pruned, kAlias24),
		      "other-dominant octave alias guitar display: expected +24 alias to prune");

	FullMixOwnership keyboard_supported_lower = ownership;
	keyboard_supported_lower.debug_candidates[2].keyboard_score = 0.02f;
	const NoteCandidateList keyboard_protected =
		prune_shadowed_full_mix_guitar_display_candidates(keyboard_supported_lower, candidates);
	runner.expect(candidate_list_has_midi(keyboard_protected, kAlias12),
		      "other-dominant octave alias guitar display: expected keyboard-supported lower pitch to keep +12");
	runner.expect(candidate_list_has_midi(keyboard_protected, kAlias24),
		      "other-dominant octave alias guitar display: expected keyboard-supported lower pitch to protect +24");

	FullMixOwnership guitar_supported_lower = ownership;
	guitar_supported_lower.debug_candidates[2].guitar_score = 0.18f;
	const NoteCandidateList guitar_protected =
		prune_shadowed_full_mix_guitar_display_candidates(guitar_supported_lower, candidates);
	runner.expect(candidate_list_has_midi(guitar_protected, kAlias12),
		      "other-dominant octave alias guitar display: expected guitar-supported lower pitch to keep +12");
	runner.expect(candidate_list_has_midi(guitar_protected, kAlias24),
		      "other-dominant octave alias guitar display: expected guitar-supported lower pitch to protect +24");

	FullMixOwnership confident_upper = ownership;
	confident_upper.debug_candidates[0].guitar_score = 0.92f;
	confident_upper.debug_candidates[0].pitch_confidence = 0.90f;
	confident_upper.debug_candidates[0].periodicity = 0.84f;
	confident_upper.debug_candidates[1] = confident_upper.debug_candidates[0];
	confident_upper.debug_candidates[1].midi = kAlias24;
	const NoteCandidateList confident_protected =
		prune_shadowed_full_mix_guitar_display_candidates(confident_upper, candidates);
	runner.expect(candidate_list_has_midi(confident_protected, kAlias12),
		      "other-dominant octave alias guitar display: expected confident guitar upper to protect +12");
	runner.expect(candidate_list_has_midi(confident_protected, kAlias24),
		      "other-dominant octave alias guitar display: expected confident guitar upper to protect +24");
}

void check_display_ownership_scale_keeps_confirmed_mid_confidence_visible(Runner &runner)
{
	NoteCandidate weak = {};
	weak.ownership_confidence = 0.20f;
	weak.display_mirror = true;
	runner.expect(note_candidate_display_ownership_scale(weak) == 1.0f,
		      "display ownership scale: expected weak mirror scale to stay raw-level controlled");

	NoteCandidate mid = {};
	mid.ownership_confidence = 0.36f;
	mid.display_mirror = true;
	const float mid_scale = note_candidate_display_ownership_scale(mid);
	runner.expect(mid_scale >= 0.25f && mid_scale < 0.37f,
		      "display ownership scale: expected mid-confidence candidate to remain visibly lit");

	NoteCandidate high = {};
	high.ownership_confidence = 0.70f;
	high.display_mirror = true;
	runner.expect(std::fabs(note_candidate_display_ownership_scale(high) - 0.70f) < 0.001f,
		      "display ownership scale: expected high-confidence candidate to use linear display scale");

	NoteCandidate strong = {};
	strong.ownership_confidence = 0.90f;
	strong.display_mirror = true;
	runner.expect(note_candidate_display_ownership_scale(strong) == 1.0f,
		      "display ownership scale: expected strong ownership to render at full scale");

	NoteCandidate direct = {};
	direct.ownership_confidence = 0.36f;
	runner.expect(std::fabs(note_candidate_display_ownership_scale(direct) - 0.36f) < 0.001f,
		      "display ownership scale: expected direct row analytic level to retain confidence");
	runner.expect(note_candidate_display_visual_scale(direct) == 1.0f,
		      "display ownership scale: expected direct row visual candidate to stay full scale");
}

void check_direct_display_promotion_is_post_cleanup_only(Runner &runner)
{
	static constexpr int kMidi = 60;
	NoteGrid grid = {};
	NoteCandidate direct{kMidi, 1.0f, 0.36f, false};
	write_note_grid_cell(grid, direct, 1.0f, 1.0f);
	NoteCell &cell = grid.cells[midi_pitch_class(kMidi)];
	cell.visual_level = 0.10f;
	for (auto &row : grid.rows)
		if (row[midi_pitch_class(kMidi)].active)
			row[midi_pitch_class(kMidi)].visual_level = 0.10f;
	NoteCandidateList candidates;
	candidates.push_back(direct);
	promote_direct_note_grid_visual_levels(grid, candidates);
	runner.expect(std::fabs(cell.level - 1.0f) < 0.001f,
		      "direct display promotion: expected analytic level to remain unchanged");
	runner.expect(std::fabs(note_grid_midi_visual_level(grid, kMidi) - 1.0f) < 0.001f,
		      "direct display promotion: expected direct row to recover renderer contrast");

	NoteGrid moderate_grid = {};
	NoteCell &moderate_cell = moderate_grid.cells[midi_pitch_class(kMidi)];
	moderate_cell.active = true;
	moderate_cell.midi = kMidi;
	moderate_cell.level = 0.50f;
	moderate_cell.visual_level = 0.10f;
	promote_direct_note_grid_visual_levels(moderate_grid, candidates);
	runner.expect(std::fabs(note_grid_midi_visual_level(moderate_grid, kMidi) - 0.80f) < 0.001f,
		      "direct display promotion: expected bounded visual-only boost");

	NoteGrid mirror_grid = {};
	NoteCandidate mirror{kMidi, 1.0f, 0.36f, true};
	write_note_grid_cell(mirror_grid, mirror, 1.0f, 1.0f);
	NoteCell &mirror_cell = mirror_grid.cells[midi_pitch_class(kMidi)];
	mirror_cell.visual_level = 0.10f;
	for (auto &row : mirror_grid.rows)
		if (row[midi_pitch_class(kMidi)].active)
			row[midi_pitch_class(kMidi)].visual_level = 0.10f;
	NoteCandidateList mirror_candidates;
	mirror_candidates.push_back(mirror);
	promote_direct_note_grid_visual_levels(mirror_grid, mirror_candidates);
	runner.expect(std::fabs(note_grid_midi_visual_level(mirror_grid, kMidi) - 0.10f) < 0.001f,
		      "direct display promotion: expected mirrored row attenuation to remain intact");
}

void check_stable_vocal_display_floor_keeps_score_and_confidence_in_sync(Runner &runner)
{
	static constexpr int kMidi = 66;
	static constexpr float kOriginalScore = 1.0f;

	NoteCandidate candidate{kMidi, kOriginalScore, 0.0f};
	NoteEvidence evidence = {};
	evidence.ownership_confidence = 0.40f;
	evidence.ownership_scores[static_cast<std::size_t>(InstrumentKind::Vocal)] = 0.82f;
	evidence.pitch_confidence = 0.90f;
	evidence.periodicity = 0.76f;
	evidence.harmonic_fit_error = 0.040f;
	evidence.local_noise_level = 0.080f;
	evidence.spectral_centroid = 0.12f;
	evidence.third_octave_ratio = 0.020f;

	const NoteCandidate weighted = vocal_display_weighted_candidate(candidate, evidence);
	runner.expect(weighted.ownership_confidence >= 0.879f,
		      "stable vocal display floor: expected confidence to reach bright display floor");
	runner.expect(weighted.score >= kOriginalScore * 0.879f,
		      "stable vocal display floor: expected score to match bright display floor");

	NoteGrid grid = {};
	write_note_grid_cell(grid, weighted, kOriginalScore, 1.0f);
	runner.expect(note_grid_midi_visual_level(grid, kMidi) >= 0.879f,
		      "stable vocal display floor: expected bright visual level against original score reference");
}

void check_low_confidence_mirror_cell_uses_visual_floor_without_changing_level(Runner &runner)
{
	static constexpr int kMidi = 60;

	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{kMidi, 1.0f, 0.20f, true}, 1.0f, 1.0f);
	const NoteCell primary = note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kMidi));
	runner.expect(std::fabs(primary.level - 0.20f) < 0.001f,
		      "low confidence mirror visual floor: expected analytic level to stay ownership-scaled");
	runner.expect(std::fabs(note_grid_midi_visual_level(grid, kMidi) - 0.50f) < 0.001f,
		      "low confidence mirror visual floor: expected full-strength mirror to render at floor");

	NoteGrid weak_score_grid = {};
	write_note_grid_cell(weak_score_grid, NoteCandidate{kMidi, 0.50f, 0.20f, true}, 1.0f, 1.0f);
	const NoteCell weak_score_primary =
		note_grid_primary_cell_for_pitch_class(weak_score_grid, midi_pitch_class(kMidi));
	runner.expect(std::fabs(weak_score_primary.level - 0.10f) < 0.001f,
		      "low confidence mirror visual floor: expected weak analytic level to stay relative");
	runner.expect(std::fabs(note_grid_midi_visual_level(weak_score_grid, kMidi) - 0.25f) < 0.001f,
		      "low confidence mirror visual floor: expected half-strength mirror to reach lit threshold");
}

void check_note_smoothing_preserves_visual_floor_and_display_attenuation(Runner &runner)
{
	static constexpr int kMidi = 60;

	NoteGrid low_confidence_grid = {};
	NoteCandidate low_confidence{kMidi, 1.0f, 0.20f};
	low_confidence.display_mirror = true;
	write_note_grid_cell(low_confidence_grid, low_confidence, 1.0f, 1.0f);
	InstrumentState low_confidence_state = {};
	std::array<NoteTrackingState, kNoteProbeCount> low_confidence_tracking = {};
	NoteCandidateList low_confidence_candidates;
	low_confidence_candidates.push_back(low_confidence);
	smooth_note_grid_envelope(low_confidence_grid, low_confidence_state, low_confidence_tracking, -1,
				  0.05f, 1, nullptr, 1, 0.0f, kNoteEnvelopeReleaseSeconds,
				  kNoteEnvelopeVisibleFloor, &low_confidence_candidates);
	const NoteCell low_confidence_primary =
		note_grid_primary_cell_for_pitch_class(low_confidence_grid, midi_pitch_class(kMidi));
	runner.expect(std::fabs(low_confidence_primary.level - 0.20f) < 0.001f,
		      "note smoothing visual floor: expected low-confidence analytic level to stay dim");
	runner.expect(std::fabs(note_grid_midi_visual_level(low_confidence_grid, kMidi) - 0.50f) < 0.001f,
		      "note smoothing visual floor: expected low-confidence visual floor to survive smoothing");

	NoteGrid mid_confidence_grid = {};
	NoteCandidate mid_confidence{kMidi, 1.0f, 0.36f};
	mid_confidence.display_mirror = true;
	write_note_grid_cell(mid_confidence_grid, mid_confidence, 1.0f, 1.0f);
	InstrumentState mid_confidence_state = {};
	std::array<NoteTrackingState, kNoteProbeCount> mid_confidence_tracking = {};
	NoteCandidateList mid_confidence_candidates;
	mid_confidence_candidates.push_back(mid_confidence);
	smooth_note_grid_envelope(mid_confidence_grid, mid_confidence_state, mid_confidence_tracking, -1,
				  0.05f, 1, nullptr, 1, 0.0f, kNoteEnvelopeReleaseSeconds,
				  kNoteEnvelopeVisibleFloor, &mid_confidence_candidates);
	const NoteCell mid_confidence_primary =
		note_grid_primary_cell_for_pitch_class(mid_confidence_grid, midi_pitch_class(kMidi));
	runner.expect(std::fabs(mid_confidence_primary.level - 1.0f) < 0.001f,
		      "note smoothing visual floor: expected mid-confidence analytic level to stay full");
	runner.expect(std::fabs(note_grid_midi_visual_level(mid_confidence_grid, kMidi) - 0.36f) < 0.001f,
		      "note smoothing visual floor: expected mid-confidence visual attenuation to survive smoothing");
}

void check_low_acoustic_guitar_display_mirror_gets_bright_score_floor(Runner &runner)
{
	static constexpr int kMidi = 45;
	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kMidi - kFirstMidi)] = 1.0f;

	FullMixDebugCandidate debug = {};
	debug.midi = kMidi;
	debug.owner = InstrumentKind::Guitar;
	debug.ownership_confidence = 0.96f;
	debug.guitar_score = 0.96f;
	debug.spectral_level = 0.90f;
	debug.pitch_confidence = 0.78f;
	debug.periodicity = 0.74f;
	debug.harmonic_fit_error = 0.060f;
	debug.local_noise_level = 0.38f;
	debug.harmonic_ratios[1] = 0.36f;
	debug.harmonic_ratios[2] = 0.12f;
	debug.harmonic_ratios[3] = 0.080f;
	debug.harmonic_ratios[4] = 0.060f;

	NoteCandidateList candidates;
	candidates.push_back(NoteCandidate{64, 1.0f, 0.90f});
	add_full_mix_display_mirror(candidates, ownership, debug, FullMixDisplayRow::Guitar);
	runner.expect(candidate_score_for_midi(candidates, kMidi) >= 0.739f,
		      "low acoustic guitar display mirror: expected supported low string to get bright score floor");

	FullMixDebugCandidate bass_like = debug;
	bass_like.bass_score = 0.80f;
	NoteCandidateList bass_like_candidates;
	bass_like_candidates.push_back(NoteCandidate{64, 1.0f, 0.90f});
	add_full_mix_display_mirror(bass_like_candidates, ownership, bass_like, FullMixDisplayRow::Guitar);
	runner.expect(candidate_score_for_midi(bass_like_candidates, kMidi) < 0.60f,
		      "low acoustic guitar display mirror: expected bass-like candidate to keep conservative score");
}

void check_high_clean_acoustic_guitar_display_mirror_gets_bright_score_floor(Runner &runner)
{
	static constexpr int kMidi = 69;
	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kMidi - kFirstMidi)] = 0.06f;

	FullMixDebugCandidate debug = {};
	debug.midi = kMidi;
	debug.owner = InstrumentKind::Keyboard;
	debug.ownership_confidence = 1.0f;
	debug.keyboard_score = 1.0f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.95f;
	debug.periodicity = 0.75f;
	debug.harmonic_fit_error = 0.018f;
	debug.spectral_slope = 0.032f;
	debug.local_noise_level = 0.009f;
	debug.adjacent_lower_ratio = 0.001f;
	debug.adjacent_upper_ratio = 0.001f;
	debug.harmonic_ratios[1] = 0.10f;
	debug.harmonic_ratios[2] = 0.020f;
	debug.harmonic_ratios[3] = 0.020f;
	debug.harmonic_ratios[4] = 0.001f;

	NoteCandidateList candidates;
	candidates.push_back(NoteCandidate{64, 1.0f, 0.90f});
	add_full_mix_display_mirror(candidates, ownership, debug, FullMixDisplayRow::Guitar);
	runner.expect(candidate_score_for_midi(candidates, kMidi) >= 0.739f,
		      "high clean acoustic guitar display mirror: expected weak exact high string to get bright score floor");

	FullMixDebugCandidate noisy = debug;
	noisy.local_noise_level = 0.030f;
	NoteCandidateList noisy_candidates;
	noisy_candidates.push_back(NoteCandidate{64, 1.0f, 0.90f});
	add_full_mix_display_mirror(noisy_candidates, ownership, noisy, FullMixDisplayRow::Guitar);
	runner.expect(!candidate_list_has_midi(noisy_candidates, kMidi),
		      "high clean acoustic guitar display mirror: expected noisy high candidate to stay suppressed");
}

void check_moderate_guitar_owner_display_survives_shadow_cleanup(Runner &runner)
{
    FullMixDebugCandidate debug = {};
    debug.midi = 60;
    debug.owner = InstrumentKind::Guitar;
	debug.guitar_score = 0.45f;
	debug.ownership_confidence = 0.50f;
    runner.expect(confident_guitar_owner_display_supported(debug),
        "moderate guitar owner display: expected direct owner to survive shadow cleanup");
}

void check_low_other_owned_guitar_mirror_survives_shadow_cleanup(Runner &runner)
{
    FullMixDebugCandidate debug = {};
    debug.midi = 41;
    debug.owner = InstrumentKind::Other;
    debug.ownership_confidence = 0.839974f;
    debug.guitar_score = 0.160026f;
    debug.other_score = 0.839974f;
    debug.spectral_level = 0.101042f;
    debug.pitch_confidence = 0.0316281f;
    debug.periodicity = 0.347008f;
    debug.harmonic_fit_error = 2.50863f;
    debug.spectral_centroid = 0.682449f;
    debug.spectral_slope = 5.89448f;
    debug.local_noise_level = 0.508604f;
    debug.harmonic_ratios[0] = 1.0f;
    debug.harmonic_ratios[1] = 0.589285f;
    debug.harmonic_ratios[2] = 6.10083f;
    debug.harmonic_ratios[3] = 1.27249f;
    debug.harmonic_ratios[4] = 1.9947f;

    runner.expect(low_other_owned_guitar_fundamental_mirror_supported(debug),
        "low other-owned guitar mirror: expected the measured guitar profile to be supported");
    runner.expect(guitar_octave_visual_shadow_protected(debug),
        "low other-owned guitar mirror: expected shadow cleanup to preserve the supported mirror");

    FullMixOwnership ownership = {};
    ownership.debug_candidates[0] = debug;
    ownership.debug_candidate_count = 1;
    ownership.global_note_levels.fill(1.0f);
    runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Guitar, debug, ownership,
                                                    debug.midi),
        "low other-owned guitar mirror: expected the Guitar mirror predicate to accept the profile");
    NoteCandidateList candidates;
    add_full_mix_display_mirror(candidates, ownership, debug, FullMixDisplayRow::Guitar);
    runner.expect(candidate_list_has_midi(candidates, debug.midi),
        "low other-owned guitar mirror: expected the Guitar display candidate to be admitted");
    const NoteCandidate *mirror = nullptr;
    for (const NoteCandidate &candidate : candidates) {
        if (candidate.midi == debug.midi) {
            mirror = &candidate;
            break;
        }
    }
    runner.expect(mirror && mirror->score >= 0.85f,
        "low other-owned guitar mirror: expected a visible display score");
    runner.expect(mirror && mirror->ownership_confidence >= 0.70f,
        "low other-owned guitar mirror: expected a stable display confidence");
    runner.expect(full_mix_guitar_duplicate_supported(ownership, debug.midi),
        "low other-owned guitar mirror: expected duplicate cleanup to preserve Guitar evidence");
}

void check_existing_upper_clean_guitar_visual_note_is_brightened(Runner &runner)
{
	static constexpr int kMidi = 86;

	NoteGrid guitar_grid = {};
	set_midi(guitar_grid, kMidi, 1.0f);
	guitar_grid.cells[static_cast<std::size_t>(midi_pitch_class(kMidi))].visual_level = 0.36f;
	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kMidi, 1.0f);

	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kMidi;
	debug.owner = InstrumentKind::Keyboard;
	debug.keyboard_score = 1.0f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.94f;
	debug.periodicity = 0.72f;
	debug.harmonic_fit_error = 0.055f;
	debug.local_noise_level = 0.004f;
	debug.spectral_slope = 0.001f;
	debug.adjacent_lower_ratio = 0.002f;
	debug.adjacent_upper_ratio = 0.002f;
	debug.harmonic_ratios[1] = 0.010f;
	debug.harmonic_ratios[2] = 0.001f;
	debug.harmonic_ratios[3] = 0.0f;
	debug.harmonic_ratios[4] = 0.0f;

	boost_existing_upper_clean_guitar_visual_notes(guitar_grid, keyboard_grid, ownership);
	runner.expect(note_grid_midi_visual_level(guitar_grid, kMidi) >= 0.739f,
		      "existing upper clean guitar visual: expected D6 visual level to be brightened");
	runner.expect(note_grid_midi_level(guitar_grid, kMidi) > 0.99f,
		      "existing upper clean guitar visual: expected analytic guitar level to stay unchanged");
	runner.expect(note_grid_midi_visual_level(keyboard_grid, kMidi) > 0.99f,
		      "existing upper clean guitar visual: expected keyboard visual level to stay unchanged");

	NoteGrid weak_guitar_grid = {};
	set_midi(weak_guitar_grid, kMidi, 0.50f);
	weak_guitar_grid.cells[static_cast<std::size_t>(midi_pitch_class(kMidi))].visual_level = 0.20f;
	boost_existing_upper_clean_guitar_visual_notes(weak_guitar_grid, keyboard_grid, ownership);
	runner.expect(note_grid_midi_visual_level(weak_guitar_grid, kMidi) < 0.21f,
		      "existing upper clean guitar visual: expected weak guitar cell to stay dim");
}

void check_mixed_source_plain_chord_fallback(Runner &runner)
{
	auto make_chord = [](int root, const char *label, float confidence) {
		ChordResult chord = {};
		chord.root = root;
		chord.confidence = confidence;
		chord.uncertain = false;
		std::snprintf(chord.label, sizeof(chord.label), "%s", label);
		return chord;
	};

	const ChordResult major = make_chord(0, "C", 0.80f);
	const ChordResult minor = make_chord(6, "F#m", 0.80f);
	const ChordResult sus = make_chord(6, "F#sus2", 0.80f);
	const ChordResult seventh = make_chord(0, "C7", 0.80f);
	runner.expect(mixed_source_plain_major_minor_chord(major),
		      "mixed source chord fallback: expected major chord to be plain");
	runner.expect(mixed_source_plain_major_minor_chord(minor),
		      "mixed source chord fallback: expected minor chord to be plain");
	runner.expect(!mixed_source_plain_major_minor_chord(sus),
		      "mixed source chord fallback: expected sus chord to stay out");
	runner.expect(!mixed_source_plain_major_minor_chord(seventh),
		      "mixed source chord fallback: expected seventh chord to stay out");

	ChordResult current = {};
	prefer_mixed_source_plain_chord(current, {}, {}, minor);
	runner.expect(std::strcmp(current.label, "F#m") == 0,
		      "mixed source chord fallback: expected source minor to recover empty global chord");

	current = sus;
	prefer_mixed_source_plain_chord(current, {}, {}, minor);
	runner.expect(std::strcmp(current.label, "F#m") == 0,
		      "mixed source chord fallback: expected same-root minor to replace sus chord");

	current = major;
	prefer_mixed_source_plain_chord(current, {}, {}, minor);
	runner.expect(std::strcmp(current.label, "C") == 0,
		      "mixed source chord fallback: expected strong global major to remain");

	current = make_chord(2, "Dpow", 1.0f);
	ChordResult measured_diminished = make_chord(2, "Ddim", 0.658686f);
	measured_diminished.tones[2] = measured_diminished.tones[5] = measured_diminished.tones[8] = true;
	prefer_mixed_source_plain_chord(current, measured_diminished, {}, {});
	runner.expect(std::strcmp(current.label, "Ddim") == 0,
		      "mixed source chord fallback: supported same-root diminished source must replace global power");
	current = make_chord(2, "Dpow", 1.0f);
	ChordResult weak_source_dim = measured_diminished;
	weak_source_dim.confidence = 0.50f;
	prefer_mixed_source_plain_chord(current, weak_source_dim, {}, {});
	runner.expect(std::strcmp(current.label, "Dpow") == 0,
		      "mixed source chord fallback: weak diminished source must preserve power");
	current = make_chord(0, "Cpow", 1.0f);
	prefer_mixed_source_plain_chord(current, measured_diminished, {}, {});
	runner.expect(std::strcmp(current.label, "Cpow") == 0,
		      "mixed source chord fallback: different-root diminished source must preserve power");
	current = make_chord(2, "D", 0.80f);
	prefer_mixed_source_plain_chord(current, measured_diminished, {}, {});
	runner.expect(std::strcmp(current.label, "D") == 0,
		      "mixed source chord fallback: diminished source must preserve valid global major");

	std::array<float, 12> diminished_evidence = {};
	diminished_evidence[8] = 1.0f;
	diminished_evidence[11] = 0.80f;
	diminished_evidence[2] = 0.75f;
	current = make_chord(8, "G#dim", 0.80f);
	const ChordResult unsupported_minor = make_chord(8, "G#m", 0.90f);
	prefer_mixed_source_plain_chord(current, unsupported_minor, {}, {}, &diminished_evidence);
	runner.expect(std::strcmp(current.label, "G#dim") == 0,
		      "mixed source chord fallback: complete diminished evidence must reject unsupported minor fifth");
	diminished_evidence[3] = 0.80f;
	prefer_mixed_source_plain_chord(current, unsupported_minor, {}, {}, &diminished_evidence);
	runner.expect(std::strcmp(current.label, "G#m") == 0,
		      "mixed source chord fallback: supported natural fifth still permits source minor");

	current = make_chord(0, "Cpow", 0.80f);
	const ChordResult stronger_minor = make_chord(6, "F#m", 0.90f);
	prefer_mixed_source_plain_chord(current, {}, {}, stronger_minor);
	runner.expect(std::strcmp(current.label, "F#m") == 0,
		      "mixed source chord fallback: expected stronger source chord to replace power chord");
}

void check_existing_ambiguous_upper_guitar_visual_note_is_brightened(Runner &runner)
{
	static constexpr int kMidi = 79;

	NoteGrid guitar_grid = {};
	set_midi(guitar_grid, kMidi, 1.0f);
	guitar_grid.cells[static_cast<std::size_t>(midi_pitch_class(kMidi))].visual_level = 0.36f;
	NoteGrid keyboard_grid = {};
	set_midi(keyboard_grid, kMidi, 1.0f);

	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kMidi;
	debug.owner = InstrumentKind::Ambiguous;
	debug.ownership_confidence = 0.60f;
	debug.keyboard_score = 0.60f;
	debug.vocal_score = 0.40f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.937f;
	debug.periodicity = 0.72f;
	debug.harmonic_fit_error = 0.053f;
	debug.local_noise_level = 0.004f;
	debug.spectral_slope = 0.040f;
	debug.adjacent_lower_ratio = 0.004f;
	debug.adjacent_upper_ratio = 0.004f;
	debug.harmonic_ratios[1] = 0.030f;
	debug.harmonic_ratios[2] = 0.010f;
	debug.harmonic_ratios[3] = 0.001f;
	debug.harmonic_ratios[4] = 0.001f;

	boost_existing_upper_clean_guitar_visual_notes(guitar_grid, keyboard_grid, ownership);
	runner.expect(note_grid_midi_visual_level(guitar_grid, kMidi) >= 0.739f,
		      "existing ambiguous upper guitar visual: expected G5 visual level to be brightened");

	NoteGrid noisy_guitar_grid = {};
	set_midi(noisy_guitar_grid, kMidi, 1.0f);
	noisy_guitar_grid.cells[static_cast<std::size_t>(midi_pitch_class(kMidi))].visual_level = 0.36f;
	FullMixOwnership noisy_ownership = ownership;
	noisy_ownership.debug_candidates[0].local_noise_level = 0.020f;
	boost_existing_upper_clean_guitar_visual_notes(noisy_guitar_grid, keyboard_grid, noisy_ownership);
	runner.expect(note_grid_midi_visual_level(noisy_guitar_grid, kMidi) < 0.37f,
		      "existing ambiguous upper guitar visual: expected noisy G5 to stay dim");
}

void check_verified_ambiguous_upper_guitar_mirror_keeps_contrast(Runner &runner)
{
	static constexpr int kMidi = 79;

	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kMidi;
	debug.owner = InstrumentKind::Ambiguous;
	debug.spectral_level = 0.95f;
	debug.pitch_confidence = 0.95f;
	debug.periodicity = 0.76f;
	debug.harmonic_fit_error = 0.05f;
	debug.local_noise_level = 0.04f;
	debug.vocal_score = 0.08f;
	debug.third_octave_ratio = 0.02f;

	NoteCandidateList candidates;
	candidates.push_back(NoteCandidate{kMidi, 1.0f, 0.20f, true});
	attenuate_ambiguous_high_register_guitar_display_candidates(candidates, ownership);
	runner.expect(candidates[0].display_mirror,
		      "verified ambiguous guitar mirror: expected analytic mirror provenance to remain set");
	runner.expect(candidates[0].ownership_confidence >= 0.88f,
		      "verified ambiguous guitar mirror: expected strong pitch to keep bright display confidence");
	runner.expect(note_candidate_display_visual_scale(candidates[0]) == 1.0f,
		      "verified ambiguous guitar mirror: expected full visual scale for strong pitch evidence");

	debug.pitch_confidence = 0.70f;
	NoteCandidateList weak_candidates;
	weak_candidates.push_back(NoteCandidate{kMidi, 1.0f, 0.20f, true});
	attenuate_ambiguous_high_register_guitar_display_candidates(weak_candidates, ownership);
	runner.expect(weak_candidates[0].ownership_confidence <= 0.40f,
		      "verified ambiguous guitar mirror: expected weak pitch to remain attenuated");
}

void check_ambiguous_upper_guitar_visual_cap_preserves_verified_pitch(Runner &runner)
{
	FullMixDebugCandidate debug = {};
	debug.midi = 79;
	debug.owner = InstrumentKind::Ambiguous;
	debug.ownership_confidence = 0.60f;
	debug.guitar_score = 0.40f;
	debug.vocal_score = 0.40f;
	debug.spectral_level = 0.95f;
	debug.pitch_confidence = 0.95f;
	debug.periodicity = 0.76f;
	debug.harmonic_fit_error = 0.05f;
	debug.local_noise_level = 0.04f;
	debug.third_octave_ratio = 0.02f;

	runner.expect(!ambiguous_high_register_guitar_visual_cap_required(debug),
		      "ambiguous upper guitar visual cap: expected verified pitch to stay bright");

	debug.local_noise_level = 0.20f;
	runner.expect(ambiguous_high_register_guitar_visual_cap_required(debug),
		      "ambiguous upper guitar visual cap: expected noisy pitch to stay capped");
}

void check_existing_reed_brass_other_visual_note_is_brightened(Runner &runner)
{
	static constexpr int kMidi = 67;

	NoteGrid other_grid = {};
	set_midi(other_grid, kMidi, 0.21f);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kMidi;
	debug.owner = InstrumentKind::Guitar;
	debug.guitar_score = 0.90f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.91f;
	debug.periodicity = 0.77f;
	debug.harmonic_fit_error = 0.049f;
	debug.local_noise_level = 0.011f;
	debug.spectral_centroid = 0.24f;
	debug.spectral_slope = 0.19f;
	debug.harmonic_ratios[1] = 0.49f;
	debug.harmonic_ratios[2] = 0.21f;
	debug.harmonic_ratios[3] = 0.033f;
	debug.harmonic_ratios[4] = 0.035f;

	boost_existing_reed_brass_other_visual_notes(other_grid, ownership);
	runner.expect(note_grid_midi_visual_level(other_grid, kMidi) >= 0.579f,
		      "existing reed/brass other visual: expected existing other note to be brightened");
	runner.expect(note_grid_midi_level(other_grid, kMidi) < 0.22f,
		      "existing reed/brass other visual: expected analytic other level to stay unchanged");

	NoteGrid weak_other_grid = {};
	set_midi(weak_other_grid, kMidi, 0.10f);
	boost_existing_reed_brass_other_visual_notes(weak_other_grid, ownership);
	runner.expect(note_grid_midi_visual_level(weak_other_grid, kMidi) < 0.11f,
		      "existing reed/brass other visual: expected weak other cell to stay dim");

	NoteGrid noisy_other_grid = {};
	set_midi(noisy_other_grid, kMidi, 0.21f);
	FullMixOwnership noisy_ownership = ownership;
	noisy_ownership.debug_candidates[0].local_noise_level = 0.25f;
	noisy_ownership.debug_candidates[0].spectral_centroid = 0.42f;
	boost_existing_reed_brass_other_visual_notes(noisy_other_grid, noisy_ownership);
	runner.expect(note_grid_midi_visual_level(noisy_other_grid, kMidi) < 0.22f,
		      "existing reed/brass other visual: expected noisy keyboard-like body to stay dim");
}

void check_other_owned_low_wind_alias_maps_to_lower_octave(Runner &runner)
{
	static constexpr int kLowerMidi = 38;
	static constexpr int kAliasMidi = kLowerMidi + 12;

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.26f;
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.82f;

	FullMixDebugCandidate debug = {};
	debug.midi = kAliasMidi;
	debug.owner = InstrumentKind::Other;
	debug.other_score = 0.86f;
	debug.guitar_score = 0.13f;
	debug.keyboard_score = 0.02f;
	debug.spectral_level = 0.31f;
	debug.pitch_confidence = 0.18f;
	debug.periodicity = 0.64f;
	debug.harmonicity = 3.8f;
	debug.local_noise_level = 0.27f;
	debug.spectral_centroid = 0.53f;
	debug.spectral_slope = 1.44f;
	debug.harmonic_ratios[1] = 0.96f;
	debug.harmonic_ratios[2] = 2.02f;
	debug.harmonic_ratios[3] = 0.26f;
	debug.harmonic_ratios[4] = 0.55f;

	NoteCandidateList candidates;
	add_full_mix_display_mirror(candidates, ownership, debug, FullMixDisplayRow::Other);
	runner.expect(candidate_list_has_midi(candidates, kLowerMidi),
		      "other low wind octave alias: expected supported first-overtone candidate to map down");
	runner.expect(!candidate_list_has_midi(candidates, kAliasMidi),
		      "other low wind octave alias: expected alias octave not to be emitted");

	FullMixOwnership weak_lower = ownership;
	weak_lower.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.05f;
	NoteCandidateList weak_candidates;
	add_full_mix_display_mirror(weak_candidates, weak_lower, debug, FullMixDisplayRow::Other);
	runner.expect(!candidate_list_has_midi(weak_candidates, kLowerMidi),
		      "other low wind octave alias: expected weak lower support not to map down");

	FullMixDebugCandidate bass_shaped = debug;
	bass_shaped.bass_score = 0.24f;
	NoteCandidateList bass_shaped_candidates;
	add_full_mix_display_mirror(bass_shaped_candidates, ownership, bass_shaped, FullMixDisplayRow::Other);
	runner.expect(!candidate_list_has_midi(bass_shaped_candidates, kLowerMidi),
		      "other low wind octave alias: expected bass-shaped alias not to map down");
}

void check_ambiguous_smooth_violin_alias_maps_to_lower_octave(Runner &runner)
{
	static constexpr int kLowerMidi = 63;
	static constexpr int kAliasMidi = kLowerMidi + 12;

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.08f;
	ownership.global_note_levels[static_cast<std::size_t>(kAliasMidi - kFirstMidi)] = 0.88f;
	FullMixDebugCandidate debug = {};
	debug.midi = kAliasMidi;
	debug.owner = InstrumentKind::Ambiguous;
	debug.keyboard_score = 0.63f;
	debug.vocal_score = 0.37f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.90f;
	debug.periodicity = 0.72f;
	debug.harmonic_fit_error = 0.020f;
	debug.local_noise_level = 0.11f;
	debug.spectral_centroid = 0.075f;
	debug.spectral_slope = 0.075f;
	debug.adjacent_lower_ratio = 0.30f;
	debug.harmonic_ratios[1] = 0.08f;
	debug.harmonic_ratios[2] = 0.04f;
	debug.harmonic_ratios[3] = 0.025f;
	debug.harmonic_ratios[4] = 0.010f;

	NoteCandidateList candidates;
	add_full_mix_display_mirror(candidates, ownership, debug, FullMixDisplayRow::Other);
	runner.expect(candidate_list_has_midi(candidates, kLowerMidi),
		      "ambiguous smooth violin alias: expected raw-supported lower octave to be emitted");
	runner.expect(candidates.size() == 1 && candidates[0].score >= 0.81f,
		      "ambiguous smooth violin alias: expected lower octave to receive visible priority");

	FullMixDebugCandidate rejected = debug;
	rejected.harmonic_ratios[3] = 0.045f;
	NoteCandidateList rejected_candidates;
	add_full_mix_display_mirror(rejected_candidates, ownership, rejected, FullMixDisplayRow::Other);
	runner.expect(!candidate_list_has_midi(rejected_candidates, kLowerMidi),
		      "ambiguous smooth violin alias: expected richer upper partial to keep original octave");
}

void check_vocal_owned_upper_alias_promotes_supported_lower_primary(Runner &runner)
{
	static constexpr int kLowerMidi = 50;
	static constexpr int kUpperMidi = kLowerMidi + 12;

	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{kUpperMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState state = {};
	write_note_grid_label(state, grid, -1);

	FullMixOwnership ownership = {};
	ownership.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 1.0f;
	ownership.global_note_levels[static_cast<std::size_t>(kUpperMidi - kFirstMidi)] = 0.72f;
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kUpperMidi;
	debug.owner = InstrumentKind::Vocal;
	debug.ownership_confidence = 0.80f;
	debug.keyboard_score = 0.20f;
	debug.vocal_score = 0.80f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.93f;
	debug.periodicity = 0.74f;
	debug.harmonic_fit_error = 0.02f;
	debug.local_noise_level = 0.05f;

	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, kLowerMidi, 1.0f);
	set_probe_level(powers, kUpperMidi, 0.70f);

	prefer_debug_supported_vocal_lower_octave_primary(grid, state, ownership, powers,
							  kFullMixVocalMinMidi, -1);
	const NoteCell primary =
		note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kLowerMidi));
	runner.expect(primary.active && primary.midi == kLowerMidi,
		      "vocal lower octave primary: expected supported D3 to replace vocal-owned D4 alias");

	NoteGrid keyboard_like_grid = {};
	write_note_grid_cell(keyboard_like_grid, NoteCandidate{kUpperMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState keyboard_like_state = {};
	write_note_grid_label(keyboard_like_state, keyboard_like_grid, -1);
	FullMixOwnership keyboard_like = ownership;
	keyboard_like.debug_candidates[0].keyboard_score = 0.40f;
	prefer_debug_supported_vocal_lower_octave_primary(keyboard_like_grid, keyboard_like_state,
							  keyboard_like, powers,
							  kFullMixVocalMinMidi, -1);
	const NoteCell keyboard_like_primary =
		note_grid_primary_cell_for_pitch_class(keyboard_like_grid, midi_pitch_class(kLowerMidi));
	runner.expect(keyboard_like_primary.active && keyboard_like_primary.midi == kUpperMidi,
		      "vocal lower octave primary: expected keyboard-heavy upper alias to stay primary");

	NoteGrid weak_lower_grid = {};
	write_note_grid_cell(weak_lower_grid, NoteCandidate{kUpperMidi, 1.0f}, 1.0f, 1.0f);
	InstrumentState weak_lower_state = {};
	write_note_grid_label(weak_lower_state, weak_lower_grid, -1);
	FullMixOwnership weak_lower = ownership;
	weak_lower.global_note_levels[static_cast<std::size_t>(kLowerMidi - kFirstMidi)] = 0.08f;
	std::array<float, kNoteProbeCount> weak_powers = {};
	set_probe_level(weak_powers, kLowerMidi, 0.08f);
	set_probe_level(weak_powers, kUpperMidi, 0.70f);
	prefer_debug_supported_vocal_lower_octave_primary(weak_lower_grid, weak_lower_state, weak_lower,
							  weak_powers, kFullMixVocalMinMidi, -1);
	const NoteCell weak_lower_primary =
		note_grid_primary_cell_for_pitch_class(weak_lower_grid, midi_pitch_class(kLowerMidi));
	runner.expect(weak_lower_primary.active && weak_lower_primary.midi == kUpperMidi,
		      "vocal lower octave primary: expected weak lower support to keep upper alias primary");
}

void check_visible_lower_octave_primary_preserves_visual_strength(Runner &runner)
{
	static constexpr int kLowerMidi = 57;
	static constexpr int kUpperMidi = kLowerMidi + 12;

	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{kLowerMidi, 0.20f}, 0.20f, 0.20f);
	write_note_grid_cell(grid, NoteCandidate{kUpperMidi, 1.00f}, 1.00f, 0.82f);
	InstrumentState state = {};
	write_note_grid_label(state, grid, -1);

	prefer_visible_lower_octave_primary(grid, state, kFullMixVocalMinMidi, 0.20f, -1, 0.18f);
	const NoteCell primary = note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kLowerMidi));
	runner.expect(primary.active && primary.midi == kLowerMidi,
		      "visible lower octave primary: expected A3 to replace A4");
	runner.expect(note_grid_midi_visual_level(grid, kLowerMidi) >= 0.82f,
		      "visible lower octave primary: expected promoted A3 to retain A4 visual strength");
}

void check_low_wind_other_octave_alias_promotes_raw_fundamental(Runner &runner)
{
	static constexpr int kLowerMidi = 40;
	static constexpr int kPrimaryMidi = kLowerMidi + 12;
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kPrimaryMidi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.86f;
	debug.other_score = 0.86f;
	debug.guitar_score = 0.14f;
	debug.keyboard_score = 0.0f;
	debug.vocal_score = 0.0f;
	debug.spectral_level = 0.62f;
	debug.pitch_confidence = 0.48f;
	debug.periodicity = 0.75f;
	debug.harmonic_fit_error = 0.24f;
	debug.local_noise_level = 0.20f;

	NoteGrid grid = {};
	InstrumentState state = {};
	set_midi(grid, kPrimaryMidi, 0.82f);
	write_note_grid_label(state, grid, -1);

	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, kLowerMidi, 0.46f);
	set_probe_level(powers, kPrimaryMidi, 1.00f);
	set_probe_level(powers, kLowerMidi + 19, 0.32f);
	set_probe_level(powers, kLowerMidi + 24, 0.76f);
	set_probe_level(powers, kLowerMidi + 31, 0.76f);
	set_probe_level(powers, kLowerMidi + 36, 0.48f);

	prefer_probe_supported_low_wind_other_primary(grid, state, ownership, powers, kOtherMinMidi, -1);
	const NoteCell primary = note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kLowerMidi));
	runner.expect(primary.active && primary.midi == kLowerMidi,
		      "low wind other alias: expected raw lower fundamental promoted over octave alias");
	runner.expect(std::strstr(state.label, "E2") != nullptr,
		      std::string("low wind other alias: expected E2 label, got `") + state.label + "`");
}

void check_low_wind_other_octave_alias_requires_upper_stack(Runner &runner)
{
	static constexpr int kLowerMidi = 40;
	static constexpr int kPrimaryMidi = kLowerMidi + 12;
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kPrimaryMidi;
	debug.owner = InstrumentKind::Other;
	debug.ownership_confidence = 0.86f;
	debug.other_score = 0.86f;
	debug.spectral_level = 0.62f;
	debug.pitch_confidence = 0.48f;
	debug.periodicity = 0.75f;
	debug.harmonic_fit_error = 0.24f;
	debug.local_noise_level = 0.20f;

	NoteGrid grid = {};
	InstrumentState state = {};
	set_midi(grid, kPrimaryMidi, 0.82f);
	write_note_grid_label(state, grid, -1);

	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, kLowerMidi, 0.46f);
	set_probe_level(powers, kPrimaryMidi, 1.00f);
	set_probe_level(powers, kLowerMidi + 19, 0.08f);
	set_probe_level(powers, kLowerMidi + 24, 0.12f);
	set_probe_level(powers, kLowerMidi + 31, 0.08f);
	set_probe_level(powers, kLowerMidi + 36, 0.10f);

	prefer_probe_supported_low_wind_other_primary(grid, state, ownership, powers, kOtherMinMidi, -1);
	const NoteCell primary = note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kLowerMidi));
	runner.expect(primary.active && primary.midi == kPrimaryMidi,
		      "low wind other alias guard: expected weak upper stack to keep original primary");
}

void check_measured_missing_low_sax_fundamental_is_promoted(Runner &runner)
{
	static constexpr int kLowerMidi = 44;
	static constexpr int kOvertoneMidi = kLowerMidi + 12;
	NoteGrid grid = {};
	set_midi(grid, kOvertoneMidi, 0.88f);
	InstrumentState state = {};
	write_note_grid_label(state, grid, -1);
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = kOvertoneMidi;
	debug.owner = InstrumentKind::Other;
	debug.other_score = 0.88f;
	debug.guitar_score = 0.12f;
	debug.harmonic_ratios[3] = 0.05f;
	debug.third_octave_ratio = 0.09f;

	promote_measured_missing_low_sax_fundamentals(grid, state, ownership, -1);
	const NoteCell primary = note_grid_primary_cell_for_pitch_class(grid, midi_pitch_class(kLowerMidi));
	runner.expect(primary.active && primary.midi == kLowerMidi,
		      "missing low sax fundamental: expected overtone remapped to supported lower primary");
	runner.expect(note_grid_midi_level(grid, kLowerMidi) >= 0.87f,
		      "missing low sax fundamental: expected lower primary to retain overtone strength");

	NoteGrid protected_grid = {};
	set_midi(protected_grid, kOvertoneMidi, 0.88f);
	InstrumentState protected_state = {};
	FullMixOwnership protected_ownership = ownership;
	protected_ownership.debug_candidates[0].third_octave_ratio = 0.08f;
	promote_measured_missing_low_sax_fundamentals(
		protected_grid, protected_state, protected_ownership, -1);
	const NoteCell protected_primary =
		note_grid_primary_cell_for_pitch_class(protected_grid, midi_pitch_class(kLowerMidi));
	runner.expect(protected_primary.active && protected_primary.midi == kOvertoneMidi,
		      "missing low sax fundamental: expected unsupported profile to keep overtone");
}

void check_isolated_vocal_lower_harmonic_fundamental(Runner &runner)
{
	static constexpr int kExpectedMidi = 55;
	static constexpr int kUpperHarmonicMidi = 74;
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, kExpectedMidi, 0.42f);
	set_probe_level(powers, kUpperHarmonicMidi, 1.00f);
	std::array<bool, kNoteProbeCount> tuning_matches = {};
	tuning_matches[static_cast<std::size_t>(kExpectedMidi - kFirstMidi)] = true;
	float selected_level = 0.0f;
	const int recovered = select_isolated_vocal_lower_harmonic_fundamental(
		powers, tuning_matches, kUpperHarmonicMidi, kVocalMinMidi, kVocalMaxMidi,
		&selected_level);
	runner.expect(recovered == kExpectedMidi,
		      "isolated vocal harmonic recovery: expected G3 below D5 to be selected");
	runner.expect(std::fabs(selected_level - 0.42f) < 0.001f,
		      "isolated vocal harmonic recovery: expected raw fundamental level to be retained");

	tuning_matches[static_cast<std::size_t>(kExpectedMidi - kFirstMidi)] = false;
	runner.expect(select_isolated_vocal_lower_harmonic_fundamental(
			powers, tuning_matches, kUpperHarmonicMidi, kVocalMinMidi, kVocalMaxMidi,
			nullptr) < 0,
		      "isolated vocal harmonic recovery: expected untuned lower candidate to stay rejected");

	tuning_matches[static_cast<std::size_t>(kExpectedMidi - kFirstMidi)] = true;
	set_probe_level(powers, kExpectedMidi, 0.005f);
	runner.expect(select_isolated_vocal_lower_harmonic_fundamental(
			powers, tuning_matches, kUpperHarmonicMidi, kVocalMinMidi, kVocalMaxMidi,
			nullptr) < 0,
		      "isolated vocal harmonic recovery: expected noise-level lower candidate to stay rejected");
}

void check_harmonic_product_subharmonic_evidence(Runner &runner)
{
	static constexpr int kFundamentalMidi = 48;
	static constexpr int kSelectedOctaveMidi = kFundamentalMidi + 12;
	std::array<float, kNoteProbeCount> powers = {};
	// A weak direct C3 with a coherent C4/G4/C5 ladder is a physical C3;
	// the strong C4 probe alone must not obscure that diagnostic distinction.
	set_probe_level(powers, kFundamentalMidi, 0.72f);
	set_probe_level(powers, kFundamentalMidi + 12, 0.96f);
	set_probe_level(powers, kFundamentalMidi + 19, 0.66f);
	set_probe_level(powers, kFundamentalMidi + 24, 0.58f);
	set_probe_level(powers, kSelectedOctaveMidi + 19, 0.08f);
	set_probe_level(powers, kSelectedOctaveMidi + 24, 0.05f);

	const float fundamental_score = harmonic_product_score(powers, kFundamentalMidi);
	const float selected_score = harmonic_product_score(powers, kSelectedOctaveMidi);
	runner.expect(fundamental_score > selected_score * 2.0f,
		      "harmonic product: coherent lower ladder should outrank an octave-selected peak");

	NoteCandidate selected = {};
	selected.midi = kSelectedOctaveMidi;
	selected.score = 1.0f;
	const NoteEvidence evidence =
		build_note_evidence(powers, selected, 1.0f, timbre_mix_for_midi(powers, selected.midi), {});
	runner.expect(evidence.harmonic_product_score > 0.0f && evidence.lower_subharmonic_product_ratio > 2.0f,
		      "harmonic product: octave candidate should expose stronger lower subharmonic support");
}

void check_existing_upper_keyboard_visual_note_profile(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Keyboard;
	candidate.midi = 90;
	candidate.keyboard_score = 0.80f;
	runner.expect(upper_clean_existing_keyboard_visual_boost_supported(candidate),
		      "upper keyboard visual profile: expected measured owner boundary to pass");
	candidate.keyboard_score = 0.799f;
	runner.expect(!upper_clean_existing_keyboard_visual_boost_supported(candidate),
		      "upper keyboard visual profile: expected weak keyboard score to stay out");
	candidate.keyboard_score = 0.90f;
	candidate.midi = 71;
	runner.expect(!upper_clean_existing_keyboard_visual_boost_supported(candidate),
		      "upper keyboard visual profile: expected lower register to stay out");
	candidate.midi = 90;
	candidate.owner = InstrumentKind::Ambiguous;
	runner.expect(!upper_clean_existing_keyboard_visual_boost_supported(candidate),
		      "upper keyboard visual profile: expected ambiguous owner to stay out");

	NoteGrid grid = {};
	set_midi(grid, 90, 0.30f);
	NoteGrid other_grid = {};
	set_midi(other_grid, 90, 0.30f);
	candidate.owner = InstrumentKind::Keyboard;
	candidate.keyboard_score = 0.90f;
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = candidate;
	const float before = note_grid_midi_visual_level(grid, 90);
	boost_existing_upper_clean_keyboard_visual_notes(grid, other_grid, ownership);
	runner.expect(note_grid_midi_visual_level(grid, 90) >= 0.739f,
		      "upper keyboard visual profile: expected existing note to reach the visual floor");
	runner.expect(note_grid_midi_visual_level(grid, 90) > before,
		      "upper keyboard visual profile: expected existing note to be brightened");

	NoteGrid lower_grid = {};
	set_midi(lower_grid, 71, 0.30f);
	candidate.midi = 71;
	ownership.debug_candidates[0] = candidate;
	boost_existing_upper_clean_keyboard_visual_notes(lower_grid, other_grid, ownership);
	runner.expect(note_grid_midi_visual_level(lower_grid, 71) < 0.739f,
		      "upper keyboard visual profile: expected lower register to remain unchanged");

	NoteGrid without_other_grid = {};
	set_midi(without_other_grid, 90, 0.30f);
	candidate.midi = 90;
	ownership.debug_candidates[0] = candidate;
	boost_existing_upper_clean_keyboard_visual_notes(without_other_grid, NoteGrid{}, ownership);
	runner.expect(note_grid_midi_visual_level(without_other_grid, 90) < 0.739f,
		      "upper keyboard visual profile: expected unmatched keyboard alias to stay dim");
}

void check_residual_polyphonic_pitch_set_recovery(Runner &runner)
{
	std::array<float, kNoteProbeCount> powers = {};
	// C5 is a strong partial of C4; E4 is a quieter independent chord tone.
	set_probe_level(powers, 60, 1.00f);
	set_probe_level(powers, 72, 0.55f);
	set_probe_level(powers, 64, 0.12f);
	NoteCandidateList candidates;
	candidates.push_back(NoteCandidate{60, 1.00f});
	append_residual_polyphonic_candidates(candidates, powers, 48, 84, 4);
	runner.expect(pitch_set_contains_midi(candidates, 64),
		      "residual pitch set: expected independent quiet E4 chord tone recovered");
	runner.expect(!pitch_set_contains_midi(candidates, 72),
		      "residual pitch set: expected explained C5 octave partial rejected");
}

void check_probe_supported_guitar_rootless_major_seventh_with_analysis_residue(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "Am=Am7=C6=C=C7");
	state.confidence = 0.989f;
	NoteGrid display_grid = {};
	set_pitch(display_grid, 0, 0.40f);
	set_pitch(display_grid, 4, 0.53f);
	set_pitch(display_grid, 9, 0.77f);
	NoteGrid analysis_grid = display_grid;
	set_pitch(analysis_grid, 7, 0.13f);
	set_pitch(analysis_grid, 8, 0.04f);
	set_pitch(analysis_grid, 10, 0.05f);
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 53, 0.865f);
	set_probe_level(powers, 57, 0.770f);
	set_probe_level(powers, 60, 1.000f);
	set_probe_level(powers, 64, 0.561f);

	append_probe_supported_guitar_rootless_major_seventh_alias_after_final_prune(
		state, display_grid, analysis_grid, powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(state.label, "Fmaj7"),
		      std::string("rootless maj7 analysis residue: expected Fmaj7 recovered, got `") +
			      state.label + "`");

	InstrumentState root_present = {};
	std::snprintf(root_present.label, sizeof(root_present.label), "Am=Am7=C6=C=C7");
	root_present.confidence = 0.989f;
	NoteGrid root_present_analysis = analysis_grid;
	set_pitch(root_present_analysis, 5, 0.13f);
	append_probe_supported_guitar_rootless_major_seventh_alias_after_final_prune(
		root_present, display_grid, root_present_analysis, powers, kGuitarMinMidi,
		kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(root_present.label, "Fmaj7"),
		      std::string("rootless maj7 analysis residue: expected visible analysis root to block Fmaj7, got `") +
			      root_present.label + "`");
}

void check_probe_supported_guitar_rootless_minor_sixth_alias(Runner &runner)
{
	InstrumentState state = {};
	std::snprintf(state.label, sizeof(state.label), "E=C#m");
	state.confidence = 0.534f;
	NoteGrid display_grid = {};
	set_pitch(display_grid, 4, 0.76f);
	set_pitch(display_grid, 8, 0.70f);
	set_pitch(display_grid, 10, 0.27f);
	NoteGrid analysis_grid = display_grid;
	set_pitch(analysis_grid, 5, 0.01f);
	set_pitch(analysis_grid, 6, 0.03f);
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 49, 0.166f);
	set_probe_level(powers, 52, 1.000f);
	set_probe_level(powers, 53, 0.012f);
	set_probe_level(powers, 56, 0.920f);
	set_probe_level(powers, 58, 0.358f);

	append_probe_supported_guitar_rootless_minor_sixth_alias_after_final_prune(
		state, display_grid, analysis_grid, powers, kGuitarMinMidi, kGuitarMaxMidi);
	runner.expect(chord_label_has_exact_component(state.label, "C#m6"),
		      std::string("rootless minor sixth: expected C#m6 recovered, got `") + state.label +
			      "`");
	runner.expect(chord_label_has_exact_component(state.label, "A#m7b5"),
		      std::string("rootless minor sixth: expected equivalent A#m7b5 recovered, got `") +
			      state.label + "`");

	InstrumentState root_present = {};
	std::snprintf(root_present.label, sizeof(root_present.label), "E=C#m");
	root_present.confidence = 0.534f;
	NoteGrid root_present_analysis = analysis_grid;
	set_pitch(root_present_analysis, 1, 0.06f);
	append_probe_supported_guitar_rootless_minor_sixth_alias_after_final_prune(
		root_present, display_grid, root_present_analysis, powers, kGuitarMinMidi,
		kGuitarMaxMidi);
	runner.expect(!chord_label_has_exact_component(root_present.label, "C#m6"),
		      std::string("rootless minor sixth: expected analysis root to block C#m6, got `") +
			      root_present.label + "`");
}

void check_note_tracking_temporal_stability(Runner &runner)
{
	constexpr int kMidi = 60;
	constexpr int kReplacementMidi = 62;
	InstrumentState state = {};
	NoteGrid grid = {};
	std::array<NoteTrackingState, kNoteProbeCount> tracking = {};
	std::array<bool, kNoteProbeCount> tuning_filter;
	tuning_filter.fill(true);

	auto process = [&](int midi, const std::array<bool, kNoteProbeCount> *filter = nullptr) {
		grid = {};
		if (midi >= 0)
			write_note_grid_cell(grid, NoteCandidate{midi, 1.0f}, 1.0f, 1.0f);
		smooth_note_grid_envelope(grid, state, tracking, -1, 0.05f, 1, filter,
					 2, 2.0f, 0.65f, kNoteEnvelopeVisibleFloor);
	};
	auto visible = [&](int midi) { return note_grid_midi_level(grid, midi) > 0.0f; };

	process(kMidi);
	runner.expect(!visible(kMidi),
		      "note tracking attack: rejected a one-frame note");

	InstrumentState interrupted_state = {};
	NoteGrid interrupted_grid = {};
	std::array<NoteTrackingState, kNoteProbeCount> interrupted_tracking = {};
	auto process_interrupted = [&](int midi) {
		interrupted_grid = {};
		if (midi >= 0)
			write_note_grid_cell(interrupted_grid, NoteCandidate{midi, 1.0f}, 1.0f, 1.0f);
		smooth_note_grid_envelope(interrupted_grid, interrupted_state, interrupted_tracking, -1,
					  0.05f, 1, nullptr, 2, 2.0f, 0.65f, kNoteEnvelopeVisibleFloor);
	};
	process_interrupted(kMidi);
	process_interrupted(-1);
	process_interrupted(kMidi);
	runner.expect(note_grid_midi_level(interrupted_grid, kMidi) == 0.0f,
		      "note tracking attack: did not carry confirmation across a missed frame");
	process_interrupted(kMidi);
	runner.expect(note_grid_midi_level(interrupted_grid, kMidi) > 0.0f,
		      "note tracking attack: confirmed the note after two new consecutive frames");

	process(kMidi);
	runner.expect(visible(kMidi),
		      "note tracking attack: confirmed a two-frame note");

	process(-1);
	runner.expect(visible(kMidi),
		      "note tracking release: held through the first missed frame");
	process(-1);
	runner.expect(visible(kMidi) &&
			      tracking[static_cast<std::size_t>(kMidi - kFirstMidi)].consecutive_misses >= 2,
		      "note tracking release: held through the second missed frame");

	tuning_filter[static_cast<std::size_t>(kMidi - kFirstMidi)] = false;
	process(kMidi, &tuning_filter);
	runner.expect(visible(kMidi),
		      "note tracking tuning hysteresis: retained an active note through one failed gate");

	for (int frame = 0; frame < 12; ++frame) {
			process(-1);
			runner.expect(visible(kMidi),
			      "note tracking release: did not clear before the configured release period");
		}
	process(-1);
	runner.expect(!visible(kMidi),
		      "note tracking release: cleared after the configured release period");

	InstrumentState replacement_state = {};
	NoteGrid replacement_grid = {};
	std::array<NoteTrackingState, kNoteProbeCount> replacement_tracking = {};
	auto process_replacement = [&](int midi) {
		replacement_grid = {};
		write_note_grid_cell(replacement_grid, NoteCandidate{midi, 1.0f}, 1.0f, 1.0f);
		smooth_note_grid_envelope(replacement_grid, replacement_state, replacement_tracking, -1,
					  0.05f, 1, nullptr, 2, 2.0f, 0.65f, kNoteEnvelopeVisibleFloor);
	};
	process_replacement(kMidi);
	process_replacement(kMidi);
	process_replacement(kReplacementMidi);
	runner.expect(note_grid_midi_level(replacement_grid, kMidi) > 0.0f,
		      "note tracking replacement: retained the confirmed note during a one-frame candidate");
	process_replacement(kReplacementMidi);
	runner.expect(note_grid_midi_level(replacement_grid, kReplacementMidi) > 0.0f,
		      "note tracking replacement: exposed a consistently detected replacement note");
}

void check_chord_tracking_preserves_equivalent_alias_order(Runner &runner)
{
	InstrumentState state = {};
	ChordTrackingState tracking = {};
	const ChordResult c_am = make_stable_chord("C=Am", 0);
	const ChordResult am_c = make_stable_chord("Am=C", 9);
	const ChordResult g = make_stable_chord("G", 7);

	stabilize_chord(state, tracking, c_am, c_am, true, 0.05f);
	runner.expect(state.label[0] == '-' || state.label[0] == '\0',
		      std::string("chord tracking initial confirmation: expected pending initial C=Am, got `") +
			      state.label + "`");
	stabilize_chord(state, tracking, c_am, c_am, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C=Am") == 0,
		      std::string("chord tracking initial confirmation: expected confirmed C=Am, got `") +
			      state.label + "`");

	stabilize_chord(state, tracking, am_c, am_c, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C=Am") == 0,
		      std::string("chord tracking alias order: expected stable primary spelling C=Am, got `") +
			      state.label + "`");

	stabilize_chord(state, tracking, g, g, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C=Am") == 0,
		      std::string("chord tracking real switch: expected pending G to keep C=Am, got `") +
			      state.label + "`");
	stabilize_chord(state, tracking, g, g, true, 0.05f);
	runner.expect(std::strcmp(state.label, "G") == 0,
		      std::string("chord tracking real switch: expected confirmed G, got `") + state.label + "`");
}

void check_chord_tracking_holds_partial_frames_and_clears_silence(Runner &runner)
{
	InstrumentState state = {};
	ChordTrackingState tracking = {};
	const ChordResult c = make_stable_chord("C", 0);
	const ChordResult g = make_stable_chord("G", 7);
	const ChordResult missing = {};
	ChordResult strong_d = make_stable_chord("D", 2);
	strong_d.confidence = 0.95f;
	InstrumentState strong_state = {};
	ChordTrackingState strong_tracking = {};
	stabilize_chord(strong_state, strong_tracking, strong_d, strong_d, true, 0.05f);
	runner.expect(std::strcmp(strong_state.label, "D") == 0,
		      std::string("chord tracking strong initial: expected immediate unambiguous D, got `") +
			      strong_state.label + "`");

	stabilize_chord(state, tracking, c, c, true, 0.05f);
	stabilize_chord(state, tracking, c, c, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C") == 0,
		      std::string("chord tracking hold: expected confirmed C, got `") + state.label + "`");

	stabilize_chord(state, tracking, missing, missing, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C") == 0,
			      std::string("chord tracking hold: expected C through one missing frame, got `") + state.label + "`");

	for (int frame = 0; frame < 8; ++frame) {
		// The raw frame is incomplete, but the smoothed grid still carries the
		// held chord while audio remains present.
		stabilize_chord(state, tracking, missing, c, true, 0.05f);
		runner.expect(std::strcmp(state.label, "C") == 0,
			      "chord tracking smoothed hold: expected C through incomplete raw frame");
	}

	stabilize_chord(state, tracking, g, g, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C") == 0,
		      std::string("chord tracking replacement: expected pending G to retain C, got `") + state.label + "`");
	stabilize_chord(state, tracking, g, g, true, 0.05f);
	runner.expect(std::strcmp(state.label, "G") == 0,
		      std::string("chord tracking replacement: expected confirmed G, got `") + state.label + "`");

	for (int frame = 0; frame < 8; ++frame)
		stabilize_chord(state, tracking, missing, missing, true, 0.05f);
	runner.expect(state.label[0] == '-' || state.label[0] == '\0',
		      std::string("chord tracking silence: expected cleared G after hold, got `") + state.label + "`");
}

void check_chord_tracking_replaces_same_root_quality(Runner &runner)
{
	InstrumentState state = {};
	ChordTrackingState tracking = {};
	const ChordResult sus4 = make_stable_chord("G7sus4", 7);
	const ChordResult dominant = make_stable_chord("G7", 7);

	stabilize_chord(state, tracking, sus4, sus4, true, 0.05f);
	stabilize_chord(state, tracking, sus4, sus4, true, 0.05f);
	runner.expect(std::strcmp(state.label, "G7sus4") == 0,
		      std::string("chord tracking quality: expected initial G7sus4, got `") + state.label + "`");

	stabilize_chord(state, tracking, dominant, dominant, true, 0.05f);
	runner.expect(std::strcmp(state.label, "G7sus4") == 0,
		      std::string("chord tracking quality: expected pending G7 to retain G7sus4, got `") +
			      state.label + "`");
	stabilize_chord(state, tracking, dominant, dominant, true, 0.05f);
	runner.expect(std::strcmp(state.label, "G7") == 0,
		      std::string("chord tracking quality: expected confirmed G7, got `") + state.label + "`");
}

void check_chord_tracking_switches_on_strong_raw_change(Runner &runner)
{
	InstrumentState state = {};
	ChordTrackingState tracking = {};
	const ChordResult c = make_stable_chord("C", 0);
	const ChordResult g = make_stable_chord("G", 7);
	ChordResult strong_raw_g = g;
	strong_raw_g.confidence = 0.80f;
	ChordResult lingering_smoothed_c = c;
	lingering_smoothed_c.confidence = 1.0f;

	stabilize_chord(state, tracking, c, c, true, 0.05f);
	stabilize_chord(state, tracking, c, c, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C") == 0,
		      std::string("chord tracking raw transition: expected initial C, got `") + state.label + "`");

	stabilize_chord(state, tracking, strong_raw_g, lingering_smoothed_c, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C") == 0,
		      std::string("chord tracking raw transition: expected pending G to retain C, got `") +
			      state.label + "`");
	stabilize_chord(state, tracking, strong_raw_g, lingering_smoothed_c, true, 0.05f);
	runner.expect(std::strcmp(state.label, "G") == 0,
		      std::string("chord tracking raw transition: expected confirmed G, got `") + state.label + "`");
}

void check_global_chord_tracking_honors_selected_raw_change(Runner &runner)
{
	InstrumentState state = {};
	ChordTrackingState tracking = {};
	ChordResult c = make_stable_chord("C", 0);
	c.confidence = 0.99f;
	ChordResult strong_g = make_stable_chord("G", 7);
	strong_g.confidence = 0.99f;
	strong_g.margin = 0.30f;
	auto process = [&](const ChordResult &raw, const ChordResult &smoothed) {
		std::array<float, 12> chroma = {};
		if (raw.root == 7) chroma[7] = chroma[11] = chroma[2] = 1.0f;
		else chroma[0] = chroma[4] = chroma[7] = 1.0f;
		stabilize_chord(state, tracking, raw, smoothed, true, 0.05f,
			true, true, true, true, false, false, &chroma);
	};
	process(c, c);
	process(c, c);
	process(strong_g, c);
	runner.expect(std::strcmp(state.label, "C") == 0,
		"global chord raw change: a single transient must retain C");
	process(c, c);
	runner.expect(tracking.pending_frames == 0,
		"global chord raw change: returning to C must cancel the transient");
	for (int frame = 0; frame < kChordSwitchConfirmFrames; ++frame) process(strong_g, c);
	runner.expect(std::strcmp(state.label, "G") == 0,
		"global chord raw change: confirmed selected G must replace lingering smoothed C");
	for (int control = 0; control < 2; ++control) {
		state = {};
		tracking = {};
		process(c, c);
		process(c, c);
		ChordResult weak_change = strong_g;
		if (control == 0) weak_change.uncertain = true;
		else weak_change.margin = kChordCandidateMarginFloor * 0.5f;
		for (int frame = 0; frame < 4; ++frame) process(weak_change, c);
		runner.expect(std::strcmp(state.label, "C") == 0,
			"global chord raw change: uncertain or low-margin evidence must retain smoothed C");
	}
	std::array<float, 12> overlapping = {};
	overlapping[0] = overlapping[4] = overlapping[7] = overlapping[11] = overlapping[2] = 1.0f;
	runner.expect(!current_chroma_confirms_plain_triad_change(&overlapping, "C", strong_g),
		"global chord raw change: overlapping supported C and G must not displace the held chord");
	overlapping[0] = overlapping[4] = 0.0f;
	overlapping[11] = 0.20f;
	runner.expect(!current_chroma_confirms_plain_triad_change(&overlapping, "C", strong_g),
		"global chord raw change: an incomplete new triad must retain smoothing");
	std::array<float, 12> resolved = {};
	resolved[7] = resolved[11] = resolved[2] = 1.0f;
	runner.expect(current_chroma_confirms_plain_triad_change(&resolved, "Csus2=Gsus4", strong_g),
		"global chord raw change: equivalent suspended aliases must release when their missing tone resolves");
	resolved[0] = 1.0f;
	runner.expect(!current_chroma_confirms_plain_triad_change(&resolved, "Csus2=Gsus4", strong_g),
		"global chord raw change: a supported suspension must retain smoothing");
	resolved[0] = 0.0f;
	runner.expect(!current_chroma_confirms_plain_triad_change(&resolved, "Csus2=G", strong_g),
		"global chord raw change: aliases with different tone sets must not be treated as one suspension");
}

void check_chord_uncertainty_preserves_the_displayed_candidate(Runner &runner)
{
	AnalysisSnapshot snapshot = {};
	InstrumentState &state = snapshot.global_chord;
	ChordTrackingState tracking = {};
	const ChordResult certain_c = make_stable_chord("C", 0);
	for (int frame = 0; frame < kChordSwitchConfirmFrames; ++frame)
		stabilize_chord(state, tracking, certain_c, certain_c, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C") == 0 && !state.uncertain,
		      "chord uncertainty: a resolved candidate should display without a warning");

	ChordResult competing_candidates = {};
	copy_text(competing_candidates.label, sizeof(competing_candidates.label), "--");
	competing_candidates.confidence = 0.38f;
	competing_candidates.margin = 0.01f;
	competing_candidates.uncertain = true;
	stabilize_chord(state, tracking, competing_candidates, certain_c, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C") == 0,
		      "chord uncertainty: a conflicting frame must not replace the held chord label");
	runner.expect(std::fabs(state.confidence - certain_c.confidence) < 1.0e-6f,
		      "chord uncertainty: a conflict marker must not change the selected candidate score");
	runner.expect(state.uncertain,
		      "chord uncertainty: a held label should expose a low-margin competing frame");

	stabilize_chord(state, tracking, certain_c, certain_c, true, 0.05f);
	runner.expect(std::strcmp(state.label, "C") == 0 && !state.uncertain,
		      "chord uncertainty: resolved evidence should clear the warning without changing the label");
}

void check_chord_candidate_prefers_unambiguous_raw_common_chord(Runner &runner)
{
	ChordResult raw = make_stable_chord("G9", 7);
	raw.confidence = 0.58f;
	raw.margin = 0.08f;
	ChordResult smoothed = make_stable_chord("Dm6=Bm7b5", 2);
	smoothed.confidence = 0.92f;
	smoothed.margin = 0.01f;

	const ChordResult selected = choose_chord_candidate(raw, smoothed);
	runner.expect(std::strcmp(selected.label, "G9") == 0,
			      std::string("raw common chord chooser: expected G9 over ambiguous smoothed alias, got `") +
				      selected.label + "`");
}

void check_chord_suspension_requires_missing_third(Runner &runner)
{
	std::array<float, 12> dominant_with_suspension_spill = {};
	dominant_with_suspension_spill[7] = 0.82f; // G root
	dominant_with_suspension_spill[11] = 0.70f; // B major third
	dominant_with_suspension_spill[2] = 0.65f; // D fifth
	dominant_with_suspension_spill[5] = 0.76f; // F seventh
	dominant_with_suspension_spill[0] = 0.72f; // C suspension-like spill
	const ChordResult dominant = detect_chord(dominant_with_suspension_spill);
	runner.expect(std::strcmp(dominant.label, "G7") == 0,
		      std::string("suspension disambiguation: expected G7 when its third is strong, got `") +
			      dominant.label + "`");

	std::array<float, 12> real_suspension = {};
	real_suspension[7] = 0.82f; // G root
	real_suspension[11] = 0.24f; // weak B residue
	real_suspension[2] = 0.65f; // D fifth
	real_suspension[5] = 0.76f; // F seventh
	real_suspension[0] = 0.72f; // C suspended fourth
	const ChordResult suspension = detect_chord(real_suspension);
	runner.expect(std::strcmp(suspension.label, "G7sus4") == 0,
			      std::string("suspension disambiguation: expected real G7sus4 to remain suspended, got `") +
			      suspension.label + "`");
}

void check_chord_recovery_accepts_weak_keyboard_root(Runner &runner)
{
	std::array<float, 12> weak_root_major = {};
	weak_root_major[0] = 0.14f;
	weak_root_major[4] = 0.86f;
	weak_root_major[7] = 0.78f;
	const ChordResult recovered = detect_chord(weak_root_major, -1, true, true, false, true);
	runner.expect(std::strcmp(recovered.label, "C") == 0,
			  std::string("weak keyboard root recovery: expected C, got `") + recovered.label + "`");

	const ChordResult strict = detect_chord(weak_root_major, -1, true, true, false, false);
	runner.expect(std::strcmp(strict.label, "C") != 0,
			  "weak keyboard root recovery: strict path must not accept the weak root");

	std::array<float, 12> weak_root_dyad = {};
	weak_root_dyad[0] = 0.14f;
	weak_root_dyad[7] = 0.82f;
	const ChordResult dyad = detect_chord(weak_root_dyad, -1, true, true, false, true);
	runner.expect(std::strcmp(dyad.label, "C") != 0,
			  "weak keyboard root recovery: two tones must not become a major chord");
}

void check_keyboard_minor_quality_survives_major_seventh_residue(Runner &runner)
{
	NoteGrid grid = {};
	auto add_note = [&](int midi, float level) {
		write_note_grid_cell(grid, NoteCandidate{midi, level, 1.0f, true}, level, level);
	};
	add_note(62, 0.82f);  // D root
	add_note(65, 0.322f); // F minor third
	add_note(69, 0.923f); // A fifth
	add_note(61, 0.404f); // C# residue
	add_note(68, 0.910f); // unrelated resonance
	char reason[128] = {};
	const ChordResult chord =
		detect_keyboard_chord_from_grid(grid, true, 2, reason, sizeof(reason), 0.12f, true);
	runner.expect(std::strcmp(chord.label, "Dm") == 0,
			  std::string("keyboard minor residue: expected Dm over DmMaj7/power fallback, got `") +
				  chord.label + "` reason `" + reason + "`");
}

void check_keyboard_strong_minor_major_seventh_is_preserved(Runner &runner)
{
	NoteGrid grid = {};
	auto add_note = [&](int midi, float level) {
		write_note_grid_cell(grid, NoteCandidate{midi, level, 1.0f, true}, level, level);
	};
	add_note(62, 0.90f);  // D root
	add_note(65, 0.80f);  // F minor third
	add_note(69, 0.85f);  // A fifth
	add_note(73, 0.78f);  // C# major seventh
	char reason[128] = {};
	const ChordResult chord =
		detect_keyboard_chord_from_grid(grid, true, 2, reason, sizeof(reason), 0.12f, true);
	runner.expect(std::strstr(chord.label, "DmMaj7") != nullptr,
			  std::string("keyboard minor major seventh: expected strong DmMaj7, got `") +
				  chord.label + "` reason `" + reason + "`");
}

void check_initial_chord_confirmation_preserves_minor_third_evidence(Runner &runner)
{
	auto sequence = [&](const char *second_quality, int frames = 4, bool weak_second = false) {
		InstrumentState state = {};
		ChordTrackingState tracking = {};
		for (int frame = 0; frame < frames; ++frame) {
			const bool alternate = frame % 2 != 0;
			ChordResult candidate = make_stable_chord(alternate ? second_quality : "Dm", 2);
			candidate.confidence = alternate ? (weak_second ? 0.50f : 0.69f) : 0.72f;
			candidate.margin = 0.10f;
			candidate.tones[2] = true;
			candidate.tones[std::strcmp(candidate.label, "D") == 0 ? 6 : 5] = true;
			candidate.tones[std::strcmp(candidate.label, "Ddim") == 0 ? 8 : 9] = true;
			stabilize_chord(state, tracking, candidate, candidate, true, 0.05f,
				true, true, true, true);
		}
		return state;
	};
	runner.expect(sequence("Ddim").label[0] != '-',
		"initial chord confirmation: repeated root/minor-third evidence must not remain blank when fifth alternates");
	runner.expect(sequence("Ddim", 2).label[0] == '-',
		"initial chord confirmation: changing fifth requires a third confirming frame");
	runner.expect(std::strcmp(sequence("Ddim", 3).label, "Dm") == 0,
		"initial chord confirmation: publish current minor quality after three frames");
	runner.expect(sequence("Ddim", 4, true).label[0] == '-',
		"initial chord confirmation: weak fifth-quality evidence cannot accumulate confirmation");
	runner.expect(sequence("D").label[0] == '-',
		"initial chord confirmation: changing major/minor third must still require a new stable quality");
}

void check_chord_candidate_prefers_same_root_smoothed_triad(Runner &runner)
{
	ChordResult raw_d_power = make_stable_chord("Dpow", 2);
	raw_d_power.confidence = 1.0f;
	raw_d_power.tones[2] = raw_d_power.tones[9] = true;
	ChordResult smoothed_diminished = make_stable_chord("Ddim", 2);
	smoothed_diminished.confidence = 0.60f;
	smoothed_diminished.margin = 0.10f;
	smoothed_diminished.tones[2] = smoothed_diminished.tones[5] =
		smoothed_diminished.tones[8] = true;
	const ChordResult diminished_selected = choose_chord_candidate(raw_d_power, smoothed_diminished);
	runner.expect(std::strcmp(diminished_selected.label, "Ddim") == 0,
		      "chord candidate smoothing: complete confirmed diminished triad must not collapse to raw power");
	ChordResult weak_diminished = smoothed_diminished;
	weak_diminished.confidence = 0.50f;
	runner.expect(std::strcmp(choose_chord_candidate(raw_d_power, weak_diminished).label, "Dpow") == 0,
		      "chord candidate smoothing: weak diminished estimate must keep raw power");
	ChordResult incomplete_diminished = smoothed_diminished;
	incomplete_diminished.tones[8] = false;
	runner.expect(std::strcmp(choose_chord_candidate(raw_d_power, incomplete_diminished).label, "Dpow") == 0,
		      "chord candidate smoothing: incomplete diminished evidence must keep raw power");
	ChordResult low_margin_diminished = smoothed_diminished;
	low_margin_diminished.margin = 0.0f;
	runner.expect(std::strcmp(choose_chord_candidate(raw_d_power, low_margin_diminished).label, "Dpow") == 0,
		      "chord candidate smoothing: low-margin diminished evidence must keep raw power");

	const ChordResult raw_power = make_stable_chord("Cpow", 0);
	const ChordResult smoothed_major = make_stable_chord("C", 0);
	const ChordResult selected = choose_chord_candidate(raw_power, smoothed_major);
	ChordResult raw_suspended = make_stable_chord("Fsus4=A#sus2", 5);
	raw_suspended.confidence = 1.0f;
	ChordResult smoothed_power = make_stable_chord("A#pow", 10);
	smoothed_power.confidence = 0.70f;
	const ChordResult rescued = choose_chord_candidate(raw_suspended, smoothed_power);
	runner.expect(std::strcmp(rescued.label, "A#pow") == 0,
		      std::string("chord candidate smoothing: expected A#pow over raw suspended residue, got `") +
			      rescued.label + "`");
	const ChordResult strict_suspended = make_stable_chord("G7sus4", 7);
	const ChordResult recovered_dominant = make_stable_chord("G7", 7);
	runner.expect(should_use_recovered_keyboard_chord(strict_suspended, recovered_dominant),
		      "raw keyboard recovery: resolve a same-root suspended dominant with a weak third");
	const ChordResult strict_altered_dominant = make_stable_chord("G7#5", 7);
	runner.expect(should_use_recovered_keyboard_chord(strict_altered_dominant, recovered_dominant),
		      "raw keyboard recovery: simplify a weak altered dominant to plain 7");
	const ChordResult strict_major = make_stable_chord("A#", 10);
	const ChordResult recovered_add9 = make_stable_chord("A#add9", 10);
	runner.expect(!should_use_recovered_keyboard_chord(strict_major, recovered_add9),
			  "raw keyboard recovery: preserve a valid plain triad over weak add9 residue");
	const ChordResult recovered_major_seventh = make_stable_chord("A#maj7", 10);
	runner.expect(should_use_recovered_keyboard_chord(strict_major, recovered_major_seventh),
			  "raw keyboard recovery: preserve a same-root major seventh when its evidence is comparable");
	InstrumentState displayed_state = {};
	std::snprintf(displayed_state.label, sizeof(displayed_state.label), "%s", "C");
	displayed_state.confidence = 0.64f;
	ChordTrackingState displayed_tracking = {};
	std::snprintf(displayed_tracking.displayed_label,
				 sizeof(displayed_tracking.displayed_label), "%s", "C");
	runner.expect(!keyboard_chord_display_below_floor_should_clear(
				 displayed_state, displayed_tracking, false),
				 "chord display floor: preserve an already displayed low-confidence chord");

	ChordTrackingState pending_tracking = {};
	runner.expect(keyboard_chord_display_below_floor_should_clear(
				 displayed_state, pending_tracking, false),
				 "chord display floor: suppress an unconfirmed low-confidence chord");

	const ChordResult c_chord = make_stable_chord("C", 0);
	const ChordResult g_chord = make_stable_chord("G", 7);
	InstrumentState transition_state = {};
	ChordTrackingState transition_tracking = {};
	stabilize_chord(transition_state, transition_tracking, c_chord, c_chord, true, 0.05f,
			       true, false, false, true, true);
	stabilize_chord(transition_state, transition_tracking, c_chord, c_chord, true, 0.05f,
			       true, false, false, true, true);
	for (int frame = 0; frame < kChordSwitchConfirmFrames - 1; ++frame)
		stabilize_chord(transition_state, transition_tracking, g_chord, g_chord, true, 0.05f,
					   true, false, false, true, true);
	runner.expect(std::strcmp(transition_state.label, "C") == 0,
			      "chord tracking: do not switch C to a one-frame G candidate");
	stabilize_chord(transition_state, transition_tracking, g_chord, g_chord, true, 0.05f,
			       true, false, false, true, true);
	runner.expect(std::strcmp(transition_state.label, "G") == 0,
			      "chord tracking: switch to G after consistent confirmation");
	runner.expect(std::strcmp(selected.label, "C") == 0,
		      std::string("chord candidate smoothing: expected same-root C triad over Cpow, got `") +
				  selected.label + "`");
}

void check_keyboard_chord_keeps_a_weak_third(Runner &runner)
{
	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{60, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{64, 0.17f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{67, 0.90f}, 1.0f, 1.0f);

	const ChordResult chord = detect_keyboard_chord_from_grid(grid, false, -1);
	runner.expect(std::strcmp(chord.label, "C") == 0,
		      std::string("keyboard weak-third chord: expected C, got `") + chord.label + "`");

	grid = {};
	write_note_grid_cell(grid, NoteCandidate{69, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{72, 0.17f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{76, 0.90f}, 1.0f, 1.0f);
	const ChordResult minor = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(minor.label, "Am") == 0,
		      std::string("keyboard weak-minor-third chord: expected Am, got `") + minor.label + "`");

	grid = {};
	write_note_grid_cell(grid, NoteCandidate{60, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{63, 0.17f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{64, 0.17f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{67, 0.90f}, 1.0f, 1.0f);
	const ChordResult ambiguous = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(ambiguous.label, "Cpow") == 0,
		      std::string("keyboard ambiguous weak-third chord: expected Cpow, got `") +
			  ambiguous.label + "`");

	grid = {};
	write_note_grid_cell(grid, NoteCandidate{60, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{62, 0.14f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{67, 0.90f}, 1.0f, 1.0f);
	const ChordResult sus2 = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(sus2.label, "Csus2=Gsus4") == 0,
		      std::string("keyboard weak sus2 chord: expected Csus2=Gsus4, got `") + sus2.label + "`");

	grid = {};
	write_note_grid_cell(grid, NoteCandidate{60, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{63, 0.14f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{66, 0.14f}, 1.0f, 1.0f);
	const ChordResult diminished = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(diminished.label, "Cdim") == 0,
		      std::string("keyboard weak diminished chord: expected Cdim, got `") +
			  diminished.label + "`");

	grid = {};
	write_note_grid_cell(grid, NoteCandidate{60, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{64, 0.90f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{68, 0.14f}, 1.0f, 1.0f);
	const ChordResult augmented = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(augmented.label, "Caug=Eaug=G#aug") == 0,
		      std::string("keyboard weak augmented chord: expected Caug=Eaug=G#aug, got `") +
			  augmented.label + "`");

	grid = {};
	write_note_grid_cell(grid, NoteCandidate{60, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{64, 0.90f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{67, 0.90f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{70, 0.14f}, 1.0f, 1.0f);
	const ChordResult seventh = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(seventh.label, "C7") == 0,
		      std::string("keyboard weak seventh chord: expected C7, got `") + seventh.label + "`");

	grid = {};
	write_note_grid_cell(grid, NoteCandidate{36, 1.0f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{40, 0.55f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{43, 0.90f}, 1.0f, 1.0f);
	const ChordResult low_register = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(low_register.label, "C") == 0,
				  std::string("keyboard low-register weak-third chord: expected C, got `") +
					  low_register.label + "`");

	grid = {};
	write_note_grid_cell(grid, NoteCandidate{60, 0.030f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{64, 0.021f}, 1.0f, 1.0f);
	write_note_grid_cell(grid, NoteCandidate{67, 0.036f}, 1.0f, 1.0f);
	const ChordResult quiet_major = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(quiet_major.label, "C") == 0,
				  std::string("keyboard quiet major chord: expected C, got `") +
					  quiet_major.label + "`");
}

void check_keyboard_chord_prefers_supported_plain_quality(Runner &runner)
{
	NoteGrid grid = {};
	// A dominant voicing with a clearly measured major third is not a suspended
	// dominant, even when the fourth is also present in the analysis grid.
	write_note_grid_cell(grid, NoteCandidate{60, 1.00f}, 1.0f, 1.0f); // C4
	write_note_grid_cell(grid, NoteCandidate{64, 0.84f}, 1.0f, 1.0f); // E4
	write_note_grid_cell(grid, NoteCandidate{67, 0.90f}, 1.0f, 1.0f); // G4
	write_note_grid_cell(grid, NoteCandidate{70, 0.80f}, 1.0f, 1.0f); // Bb4
	write_note_grid_cell(grid, NoteCandidate{65, 0.82f}, 1.0f, 1.0f); // F4
	const ChordResult dominant_with_fourth = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(dominant_with_fourth.label, "C7") == 0,
			  std::string("keyboard supported dominant: expected C7, got `") +
				  dominant_with_fourth.label + "`");

	grid = {};
	// The smoothed grid may retain a measurable but sub-threshold third.  It is
	// still enough evidence to reject a suspended label when the other dominant
	// tones are strong.
	write_note_grid_cell(grid, NoteCandidate{60, 1.00f}, 1.0f, 1.0f); // C4
	write_note_grid_cell(grid, NoteCandidate{64, 0.17f}, 1.0f, 1.0f); // weak E4
	write_note_grid_cell(grid, NoteCandidate{67, 0.90f}, 1.0f, 1.0f); // G4
	write_note_grid_cell(grid, NoteCandidate{70, 0.82f}, 1.0f, 1.0f); // Bb4
	write_note_grid_cell(grid, NoteCandidate{65, 0.84f}, 1.0f, 1.0f); // F4
	const ChordResult recovered_dominant =
		detect_keyboard_chord_from_grid(grid, true, -1, nullptr, 0, 0.12f, true);
	runner.expect(std::strcmp(recovered_dominant.label, "C7") == 0,
			  std::string("keyboard recovered dominant: expected C7, got `") +
				  recovered_dominant.label + "`");

	grid = {};
	// A weak minor third should not turn an otherwise ordinary dominant chord
	// into a #9 chord; a genuine altered voicing has a strong altered tone.
	write_note_grid_cell(grid, NoteCandidate{60, 1.00f}, 1.0f, 1.0f); // C4
	write_note_grid_cell(grid, NoteCandidate{64, 0.88f}, 1.0f, 1.0f); // E4
	write_note_grid_cell(grid, NoteCandidate{67, 0.90f}, 1.0f, 1.0f); // G4
	write_note_grid_cell(grid, NoteCandidate{70, 0.82f}, 1.0f, 1.0f); // Bb4
	write_note_grid_cell(grid, NoteCandidate{63, 0.28f}, 1.0f, 1.0f); // Eb4, weak #9
	const ChordResult weak_sharp_ninth = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(weak_sharp_ninth.label, "C7") == 0,
			  std::string("keyboard weak #9: expected C7, got `") + weak_sharp_ninth.label + "`");

	grid = {};
	// Likewise, a weak major seventh over a minor triad is usually resonance,
	// not enough evidence to expose the uncommon mMaj7 label.
	write_note_grid_cell(grid, NoteCandidate{65, 1.00f}, 1.0f, 1.0f); // F4
	write_note_grid_cell(grid, NoteCandidate{68, 0.86f}, 1.0f, 1.0f); // G#4
	write_note_grid_cell(grid, NoteCandidate{72, 0.88f}, 1.0f, 1.0f); // C5
	write_note_grid_cell(grid, NoteCandidate{76, 0.28f}, 1.0f, 1.0f); // E5, weak maj7
	const ChordResult weak_minor_major_seventh = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(weak_minor_major_seventh.label, "Fm") == 0,
			  std::string("keyboard weak mMaj7: expected Fm, got `") +
				  weak_minor_major_seventh.label + "`");

	const auto make_dominant_with_weak_alteration = [](int alteration_midi) {
		NoteGrid altered_grid = {};
		write_note_grid_cell(altered_grid, NoteCandidate{60, 1.00f}, 1.0f, 1.0f); // C4
		write_note_grid_cell(altered_grid, NoteCandidate{64, 0.88f}, 1.0f, 1.0f); // E4
		write_note_grid_cell(altered_grid, NoteCandidate{67, 0.90f}, 1.0f, 1.0f); // G4
		write_note_grid_cell(altered_grid, NoteCandidate{70, 0.82f}, 1.0f, 1.0f); // Bb4
		write_note_grid_cell(altered_grid, NoteCandidate{alteration_midi, 0.28f}, 1.0f, 1.0f);
		return altered_grid;
	};
	for (const int alteration_midi : {66, 68, 63, 61}) {
		const ChordResult plain_dominant = detect_keyboard_chord_from_grid(
			make_dominant_with_weak_alteration(alteration_midi), true, -1,
			nullptr, 0, 0.12f, true);
		runner.expect(std::strcmp(plain_dominant.label, "C7") == 0,
				  std::string("keyboard weak dominant alteration: expected C7, got `") +
					  plain_dominant.label + "`");
	}

	std::array<float, 12> strong_altered_chroma = {};
	strong_altered_chroma[0] = 1.00f;
	strong_altered_chroma[4] = 0.88f;
	strong_altered_chroma[7] = 0.90f;
	strong_altered_chroma[10] = 0.82f;
	strong_altered_chroma[8] = 0.72f;
	const ChordResult strong_altered_input = make_stable_chord("C7#5", 0);
	const ChordResult strong_altered_output = simplify_weak_keyboard_altered_dominant(
		strong_altered_chroma, strong_altered_input, 1.0f, true, true);
	runner.expect(std::strcmp(strong_altered_output.label, "C7#5") == 0,
			  std::string("keyboard strong altered dominant: expected C7#5, got `") +
				  strong_altered_output.label + "`");
}

void check_keyboard_power_chord_recovers_buried_fifth(Runner &runner)
{
	NoteGrid grid = {};
	// A weak spectral spill should not erase a measurable root/fifth pair.
	write_note_grid_cell(grid, NoteCandidate{66, 1.00f}, 1.0f, 1.0f); // F#4
	write_note_grid_cell(grid, NoteCandidate{73, 0.34f}, 1.0f, 1.0f); // C#5
	write_note_grid_cell(grid, NoteCandidate{67, 0.24f}, 1.0f, 1.0f); // weak G4 spill

	const ChordResult chord = detect_keyboard_chord_from_grid(grid, true, -1);
	runner.expect(std::strcmp(chord.label, "F#pow") == 0,
			  std::string("keyboard buried-fifth power chord: expected F#pow, got `") +
				  chord.label + "`");
}

void check_keyboard_power_chord_crosses_hand_span(Runner &runner)
{
	NoteGrid grid = {};
	// Some rendered piano power voicings place the root and fifth just beyond
	// the normal two-octave hand cluster.  Keep this recovery limited to the
	// sparse root/fifth shape rather than widening ordinary chord clustering.
	write_note_grid_cell(grid, NoteCandidate{61, 0.58f}, 1.0f, 1.0f); // C#4
	write_note_grid_cell(grid, NoteCandidate{90, 1.00f}, 1.0f, 1.0f); // F#6

	const ChordResult chord = detect_keyboard_chord_from_grid(grid, false, -1);
	runner.expect(std::strcmp(chord.label, "F#pow") == 0,
			  std::string("keyboard cross-span power chord: expected F#pow, got `") +
				  chord.label + "`");
}

void check_keyboard_power_chord_recovers_weak_inverted_root(Runner &runner)
{
	NoteGrid grid = {};
	// A high piano root can be much quieter than a lower fifth. The nearby C
	// is a bounded spectral spill, not a third of the B power dyad.
	write_note_grid_cell(grid, NoteCandidate{66, 1.00f}, 1.0f, 1.0f); // F#4
	write_note_grid_cell(grid, NoteCandidate{95, 0.15f}, 1.0f, 1.0f); // B6
	write_note_grid_cell(grid, NoteCandidate{96, 0.10f}, 1.0f, 1.0f); // C7 spill

	const ChordResult chord = detect_keyboard_chord_from_grid(grid, false, -1);
	runner.expect(std::strcmp(chord.label, "Bpow") == 0,
			  std::string("keyboard weak inverted-root power chord: expected Bpow, got `") +
				  chord.label + "`");
}

void check_keyboard_power_chord_display_floor(Runner &runner)
{
	InstrumentState power = {};
	std::snprintf(power.label, sizeof(power.label), "F#pow");
	power.confidence = 0.50f;
	ChordTrackingState empty_tracking = {};
	runner.expect(!keyboard_chord_display_below_floor_should_clear(power, empty_tracking, false),
			  "keyboard power display floor: expected a validated F#pow to remain visible");

	InstrumentState plain = power;
	std::snprintf(plain.label, sizeof(plain.label), "F#");
	runner.expect(keyboard_chord_display_below_floor_should_clear(plain, empty_tracking, false),
			  "keyboard plain display floor: expected a low-confidence plain chord to stay suppressed");
}

void check_keyboard_chord_recovers_wide_span_weak_dim(Runner &runner)
{
	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{68, 1.00f}, 1.0f, 1.0f); // G#4
	write_note_grid_cell(grid, NoteCandidate{71, 0.80f}, 1.0f, 1.0f); // B4
	write_note_grid_cell(grid, NoteCandidate{98, 0.15f}, 1.0f, 1.0f); // D7, weak and beyond the hand span

	const ChordResult chord =
		detect_keyboard_chord_from_grid(grid, true, -1, nullptr, 0, 0.12f, true);
	runner.expect(std::strcmp(chord.label, "G#dim") == 0,
			  std::string("keyboard wide-span weak dim: expected G#dim, got `") + chord.label + "`");

	// The offline recovery experiment tests diminished quality with extensions
	// disabled. Normal FullMix builds still suppress this weak, wide-span case.
	const ChordResult mixed_chord =
		detect_keyboard_chord_from_grid(grid, false, -1, nullptr, 0, 0.12f, true);
#if defined(MAO_GOAL_DIM_RECOVERY)
	runner.expect(std::strcmp(mixed_chord.label, "G#dim") == 0,
			  std::string("keyboard FullMix weak dim: expected G#dim, got `") + mixed_chord.label + "`");
#else
	runner.expect(!valid_chord_result(mixed_chord),
			  "normal FullMix weak dim: experimental wide-span recovery must remain disabled");
#endif
}

void check_keyboard_quality_recovery_ignores_resonance(Runner &runner)
{
	NoteGrid grid = {};
	// Keep the diminished third weak while adding several quieter resonance
	// classes. The strongest three classes still form G#dim and should win.
	write_note_grid_cell(grid, NoteCandidate{68, 0.62f}, 1.0f, 1.0f); // G#4
	write_note_grid_cell(grid, NoteCandidate{71, 1.00f}, 1.0f, 1.0f); // B4
	write_note_grid_cell(grid, NoteCandidate{74, 0.12f}, 1.0f, 1.0f); // D5
	write_note_grid_cell(grid, NoteCandidate{72, 0.115f}, 1.0f, 1.0f); // C5 resonance
	write_note_grid_cell(grid, NoteCandidate{75, 0.11f}, 1.0f, 1.0f); // D#5 resonance
	write_note_grid_cell(grid, NoteCandidate{70, 0.105f}, 1.0f, 1.0f); // A#4 resonance

	const ChordResult chord = detect_keyboard_chord_from_grid(
		grid, true, -1, nullptr, 0, 0.12f, true);
	runner.expect(std::strcmp(chord.label, "G#dim") == 0,
			  std::string("keyboard resonance quality recovery: expected G#dim, got `") +
				  chord.label + "`");
}

void check_keyboard_chord_only_grid_recovers_weak_tone(Runner &runner)
{
	std::array<float, kNoteProbeCount> powers = {};
	set_probe_level(powers, 60, 1.00f); // C4
	set_probe_level(powers, 64, 0.13f); // E4, below the visible-note floor
	set_probe_level(powers, 67, 0.90f); // G4

	NoteGrid visible_grid = {};
	InstrumentState visible_state = {};
	set_instrument_note_set(visible_grid, visible_state, powers, kKeyboardMinMidi,
					kKeyboardMaxMidi, -1, 1.0f, 0.10f, 10, nullptr, nullptr,
					false, nullptr, 0.15f, false, false);

	NoteGrid chord_grid = {};
	InstrumentState chord_state = {};
	set_instrument_note_set(chord_grid, chord_state, powers, kKeyboardMinMidi,
					kKeyboardMaxMidi, -1, 1.0f, 0.10f, 12, nullptr, nullptr,
					false, nullptr, 0.08f, false, false);

	runner.expect(note_grid_midi_visual_level(visible_grid, 64) == 0.0f,
		      "keyboard chord-only grid: expected weak E4 to stay out of visible notes");
	runner.expect(note_grid_midi_visual_level(chord_grid, 64) > 0.0f,
		      "keyboard chord-only grid: expected weak E4 in analysis candidates");
	const ChordResult chord = detect_keyboard_chord_from_grid(chord_grid, true, -1);
	runner.expect(std::strcmp(chord.label, "C") == 0,
		      std::string("keyboard chord-only grid: expected C, got `") + chord.label + "`");

	NoteGrid very_weak_grid = {};
	write_note_grid_cell(very_weak_grid, NoteCandidate{60, 1.00f}, 1.0f, 1.0f);
	write_note_grid_cell(very_weak_grid, NoteCandidate{64, 0.09f}, 1.0f, 1.0f);
	write_note_grid_cell(very_weak_grid, NoteCandidate{67, 0.90f}, 1.0f, 1.0f);
	const ChordResult default_recovery = detect_keyboard_chord_from_grid(very_weak_grid, true, -1);
	const ChordResult relaxed_recovery =
		detect_keyboard_chord_from_grid(very_weak_grid, true, -1, nullptr, 0, 0.08f);
	runner.expect(std::strcmp(default_recovery.label, "C") != 0,
		      "keyboard chord-only grid: expected default floor to reject very weak third");
	runner.expect(std::strcmp(relaxed_recovery.label, "C") == 0,
		      std::string("keyboard chord-only grid: expected relaxed floor C, got `") +
			  relaxed_recovery.label + "`");
}

void check_keyboard_smoothed_grid_tolerates_chromatic_spill(Runner &runner)
{
	NoteGrid grid = {};
	write_note_grid_cell(grid, NoteCandidate{60, 1.00f}, 1.0f, 1.0f); // C4
	write_note_grid_cell(grid, NoteCandidate{61, 0.85f}, 1.0f, 1.0f); // adjacent spectral spill
	write_note_grid_cell(grid, NoteCandidate{62, 0.85f}, 1.0f, 1.0f); // adjacent spectral spill
	write_note_grid_cell(grid, NoteCandidate{63, 0.75f}, 1.0f, 1.0f); // adjacent spectral spill
	write_note_grid_cell(grid, NoteCandidate{64, 0.85f}, 1.0f, 1.0f); // E4
	write_note_grid_cell(grid, NoteCandidate{67, 0.82f}, 1.0f, 1.0f); // G4

	const ChordResult raw_chord = detect_keyboard_chord_from_grid(grid, true, 0);
	runner.expect(raw_chord.root < 0,
		      "keyboard raw chromatic spill: expected strict frame to reject crowded candidate");

	char debug_reason[64] = {};
	const ChordResult chord = detect_keyboard_chord_from_grid(
		grid, true, 0, debug_reason, sizeof(debug_reason), 0.12f, true);
	runner.expect(chord.root == 0 && valid_chord_result(chord),
		      std::string("keyboard smoothed chromatic spill: expected stable C chord, got `") +
			  chord.label + "` reason `" + debug_reason + "`");
}

void check_keyboard_owned_clean_low_mid_guitar_display(Runner &runner)
{
	FullMixDebugCandidate debug = {};
	debug.owner = InstrumentKind::Keyboard;
	debug.midi = 60;
	debug.keyboard_score = 0.91f;
	debug.guitar_score = 0.16f;
	debug.spectral_level = 0.92f;
	debug.pitch_confidence = 0.90f;
	debug.periodicity = 0.76f;
	debug.harmonic_fit_error = 0.042f;
	debug.local_noise_level = 0.030f;
	debug.spectral_centroid = 0.068f;
	debug.spectral_slope = 0.031f;
	debug.harmonic_ratios = {1.0f, 0.096f, 0.020f, 0.004f, 0.002f};

	runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Guitar, debug, debug.midi),
		      "clean low-mid guitar mirror: expected keyboard-owned C4 clean pluck to remain visible on guitar");
}

void check_shared_keyboard_display_recovers_strong_pitched_body(Runner &runner)
{
	FullMixDebugCandidate piano_like_guitar = {};
	piano_like_guitar.midi = 71; // B4, a common keyboard/guitar overlap.
	piano_like_guitar.owner = InstrumentKind::Guitar;
	piano_like_guitar.ownership_confidence = 1.0f;
	piano_like_guitar.guitar_score = 1.0f;
	piano_like_guitar.spectral_level = 1.0f;
	piano_like_guitar.pitch_confidence = 0.92f;
	piano_like_guitar.periodicity = 0.85f;
	piano_like_guitar.harmonic_fit_error = 0.12f;
	piano_like_guitar.local_noise_level = 0.01f;
	piano_like_guitar.harmonic_ratios = {1.0f, 0.60f, 0.036f, 0.004f, 0.008f};
	runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Keyboard,
									 piano_like_guitar, piano_like_guitar.midi),
				      "shared keyboard display: expected a strong pitched keyboard-range body to be retained");
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = piano_like_guitar;
	ownership.keyboard_display_suppressed[static_cast<std::size_t>(piano_like_guitar.midi - kFirstMidi)] = true;
	ownership.global_note_levels[static_cast<std::size_t>(piano_like_guitar.midi - kFirstMidi)] = 1.0f;
	const NoteCandidateList keyboard_display =
		full_mix_display_candidates(ownership, FullMixDisplayRow::Keyboard);
	runner.expect(candidate_list_has_midi(keyboard_display, piano_like_guitar.midi),
			      "shared keyboard display: expected a suppressed pitch to be recovered by the display builder");
	runner.expect(candidate_score_for_midi(keyboard_display, piano_like_guitar.midi) >= 0.34f,
			      "shared keyboard display: expected the recovery to retain its visual score floor");

	FullMixDebugCandidate vocal_body = piano_like_guitar;
	vocal_body.owner = InstrumentKind::Vocal;
	vocal_body.vocal_score = 1.0f;
	vocal_body.guitar_score = 0.0f;
	runner.expect(!full_mix_display_mirror_supported(FullMixDisplayRow::Keyboard,
								  vocal_body, vocal_body.midi),
			      "shared keyboard display: expected a confirmed vocal body to stay out of keyboard");
}

void check_full_mix_direct_vocal_owner_requires_voice_evidence(Runner &runner)
{
	NoteEvidence guitar_like = {};
	guitar_like.ownership_scores[static_cast<std::size_t>(InstrumentKind::Vocal)] = 0.591f;
	runner.expect(!full_mix_direct_vocal_owner_supported(guitar_like),
		      "direct vocal ownership: expected guitar-like low-score profile to be rejected");

	NoteEvidence confident_voice = {};
	confident_voice.ownership_scores[static_cast<std::size_t>(InstrumentKind::Vocal)] = 0.82f;
	confident_voice.harmonic_product_score = 10.0f;
	confident_voice.third_octave_ratio = 0.01f;
	confident_voice.harmonic_ratios = {1.0f, 0.18f, 0.08f, 0.03f, 0.02f};
	runner.expect(full_mix_direct_vocal_owner_supported(confident_voice),
		      "direct vocal ownership: expected confident vocal score to remain accepted");

	NoteEvidence profiled_voice = {};
	profiled_voice.vocal_tone_profile_supported = true;
	profiled_voice.ownership_scores[static_cast<std::size_t>(InstrumentKind::Vocal)] = 0.72f;
	profiled_voice.harmonic_product_score = 10.0f;
	profiled_voice.third_octave_ratio = 0.01f;
	profiled_voice.harmonic_ratios = {1.0f, 0.45f, 0.24f, 0.05f, 0.024f};
	runner.expect(full_mix_direct_vocal_owner_supported(profiled_voice),
		      "direct vocal ownership: expected supported vocal timbre to remain accepted");

	NoteEvidence sparse_instrument = confident_voice;
	sparse_instrument.ownership_scores[static_cast<std::size_t>(InstrumentKind::Vocal)] = 0.80f;
	sparse_instrument.harmonic_ratios = {1.0f, 0.20f, 0.04f, 0.003f, 0.001f};
	runner.expect(!full_mix_direct_vocal_owner_supported(sparse_instrument, 64),
		      "direct vocal ownership: expected sparse instrument without fifth partial to stay out");

	NoteEvidence clean_keyboard_profile = {};
	clean_keyboard_profile.vocal_tone_profile_supported = true;
	clean_keyboard_profile.ownership_scores[static_cast<std::size_t>(InstrumentKind::Vocal)] = 0.80f;
	clean_keyboard_profile.harmonic_product_score = 12.0f;
	clean_keyboard_profile.third_octave_ratio = 0.001f;
	clean_keyboard_profile.harmonic_ratios = {1.0f, 0.25f, 0.12f, 0.06f, 0.02f};
	clean_keyboard_profile.spectral_centroid = 0.18f;
	clean_keyboard_profile.spectral_slope = 0.12f;
	clean_keyboard_profile.local_noise_level = 0.02f;
	runner.expect(!full_mix_direct_vocal_owner_supported(clean_keyboard_profile, 69),
		      "direct vocal ownership: expected ordinary clean keyboard profile to be rejected");

	FullMixDebugCandidate weak_sustained_voice = {};
	weak_sustained_voice.owner = InstrumentKind::Keyboard;
	weak_sustained_voice.midi = 69;
	weak_sustained_voice.spectral_level = 0.30f;
	weak_sustained_voice.pitch_confidence = 0.29f;
	weak_sustained_voice.periodicity = 0.64f;
	weak_sustained_voice.harmonic_fit_error = 0.04f;
	weak_sustained_voice.local_noise_level = 0.408f;
	weak_sustained_voice.spectral_centroid = 0.20f;
	weak_sustained_voice.harmonic_product_score = 10.0f;
	weak_sustained_voice.harmonic_ratios = {1.0f, 0.095f, 0.030f, 0.022f, 0.013f};
	runner.expect(full_mix_supported_misrouted_vocal_display(weak_sustained_voice),
		      "vocal mirror: expected weak sustained voice to recover from a keyboard owner");
	FullMixDebugCandidate keyboard_sustained_voice = {};
	keyboard_sustained_voice.owner = InstrumentKind::Keyboard;
	keyboard_sustained_voice.midi = 69;
	keyboard_sustained_voice.spectral_level = 1.0f;
	keyboard_sustained_voice.pitch_confidence = 0.84f;
	keyboard_sustained_voice.periodicity = 0.68f;
	keyboard_sustained_voice.harmonic_fit_error = 0.067f;
	keyboard_sustained_voice.local_noise_level = 0.207f;
	keyboard_sustained_voice.spectral_centroid = 0.135f;
	keyboard_sustained_voice.spectral_slope = 0.151f;
	keyboard_sustained_voice.harmonic_product_score = 12.0f;
	keyboard_sustained_voice.harmonic_ratios = {1.0f, 0.024f, 0.006f, 0.027f, 0.122f};
	runner.expect(full_mix_supported_misrouted_vocal_display(keyboard_sustained_voice),
		      "vocal mirror: expected a sustained keyboard-owned voice to recover");
	FullMixOwnership protected_vocal_display = {};
	protected_vocal_display.debug_candidate_count = 1;
	protected_vocal_display.debug_candidates[0] = keyboard_sustained_voice;
	runner.expect(full_mix_vocal_display_profile_protected(protected_vocal_display, 69),
		      "vocal mirror: expected the measured keyboard-owned voice to keep visual contrast");
	weak_sustained_voice.spectral_level = 0.80f;
	runner.expect(!full_mix_supported_misrouted_vocal_display(weak_sustained_voice),
		      "vocal mirror: expected an ordinary louder keyboard fundamental to stay out");

	FullMixDebugCandidate guitar_without_voice = {};
	guitar_without_voice.owner = InstrumentKind::Guitar;
	guitar_without_voice.midi = 64;
	guitar_without_voice.ownership_confidence = 0.78f;
	guitar_without_voice.guitar_score = 0.78f;
	guitar_without_voice.vocal_score = 0.0f;
	guitar_without_voice.spectral_level = 0.82f;
	guitar_without_voice.pitch_confidence = 0.86f;
	guitar_without_voice.periodicity = 0.77f;
	guitar_without_voice.harmonic_fit_error = 0.18f;
	guitar_without_voice.local_noise_level = 0.18f;
	guitar_without_voice.spectral_centroid = 0.19f;
	guitar_without_voice.spectral_slope = 0.16f;
	guitar_without_voice.harmonic_ratios = {1.0f, 0.36f, 0.18f, 0.08f, 0.03f};
	runner.expect(!full_mix_display_mirror_supported(FullMixDisplayRow::Vocal,
							guitar_without_voice, guitar_without_voice.midi),
			      "vocal mirror: expected stable guitar without vocal evidence to stay out of vocal row");

	FullMixDebugCandidate clean_keyboard_fundamental = {};
	clean_keyboard_fundamental.owner = InstrumentKind::Keyboard;
	clean_keyboard_fundamental.midi = 69;
	clean_keyboard_fundamental.ownership_confidence = 0.86f;
	clean_keyboard_fundamental.keyboard_score = 0.86f;
	clean_keyboard_fundamental.vocal_score = 0.31f;
	clean_keyboard_fundamental.guitar_score = 0.04f;
	clean_keyboard_fundamental.other_score = 0.04f;
	clean_keyboard_fundamental.spectral_level = 0.95f;
	clean_keyboard_fundamental.pitch_confidence = 0.95f;
	clean_keyboard_fundamental.periodicity = 0.90f;
	clean_keyboard_fundamental.harmonic_fit_error = 0.02f;
	clean_keyboard_fundamental.local_noise_level = 0.02f;
	clean_keyboard_fundamental.spectral_centroid = 0.18f;
	clean_keyboard_fundamental.spectral_slope = 0.12f;
	clean_keyboard_fundamental.harmonic_product_score = 12.0f;
	clean_keyboard_fundamental.third_octave_ratio = 0.001f;
	clean_keyboard_fundamental.harmonic_ratios = {1.0f, 0.25f, 0.12f, 0.06f, 0.02f};
	runner.expect(!full_mix_display_mirror_supported(FullMixDisplayRow::Vocal,
							 clean_keyboard_fundamental, clean_keyboard_fundamental.midi),
			      "vocal mirror: expected ordinary clean keyboard fundamental to stay out of vocal row");

	FullMixDebugCandidate clean_keyboard_ooh = {};
	clean_keyboard_ooh.owner = InstrumentKind::Keyboard;
	clean_keyboard_ooh.midi = 64;
	clean_keyboard_ooh.ownership_confidence = 0.86f;
	clean_keyboard_ooh.keyboard_score = 0.86f;
	clean_keyboard_ooh.vocal_score = 0.0f;
	clean_keyboard_ooh.spectral_level = 0.95f;
	clean_keyboard_ooh.pitch_confidence = 0.95f;
	clean_keyboard_ooh.periodicity = 0.90f;
	clean_keyboard_ooh.harmonic_fit_error = 0.02f;
	clean_keyboard_ooh.harmonic_ratios = {1.0f, 0.30f, 0.05f, 0.075f, 0.05f};
	runner.expect(!full_mix_display_mirror_supported(FullMixDisplayRow::Vocal,
							 clean_keyboard_ooh, clean_keyboard_ooh.midi),
			      "vocal mirror: expected clean keyboard Ooh-shaped pitch without vocal evidence to stay out");

	FullMixDebugCandidate keyboard_ooh_alias = {};
	keyboard_ooh_alias.owner = InstrumentKind::Keyboard;
	keyboard_ooh_alias.midi = 76;
	keyboard_ooh_alias.ownership_confidence = 0.72f;
	keyboard_ooh_alias.keyboard_score = 0.72f;
	keyboard_ooh_alias.guitar_score = 0.21f;
	keyboard_ooh_alias.vocal_score = 0.0f;
	keyboard_ooh_alias.spectral_level = 0.70f;
	keyboard_ooh_alias.pitch_confidence = 0.65f;
	keyboard_ooh_alias.periodicity = 0.92f;
	keyboard_ooh_alias.harmonic_fit_error = 0.05f;
	keyboard_ooh_alias.harmonicity = 0.50f;
	keyboard_ooh_alias.harmonic_ratios = {1.0f, 0.22f, 0.31f, 0.13f, 0.19f};
	runner.expect(!full_mix_display_mirror_supported(FullMixDisplayRow::Vocal,
							 keyboard_ooh_alias, keyboard_ooh_alias.midi - 12),
			      "vocal mirror: expected clean keyboard octave alias without vocal evidence to stay out");

	FullMixOwnership vocal_mirror_ownership = {};
	runner.expect(!mao::production_full_mix_vocal_mirror_candidate_allowed(vocal_mirror_ownership, 64,
													0.20f),
			      "vocal mirror: expected an unowned low-confidence mirror to stay hidden");
	vocal_mirror_ownership.vocal[64 - kFirstMidi] = true;
	runner.expect(mao::production_full_mix_vocal_mirror_candidate_allowed(vocal_mirror_ownership, 64,
													0.20f),
			      "vocal mirror: expected a direct vocal owner to keep its low-confidence candidate");
	vocal_mirror_ownership.vocal[64 - kFirstMidi] = false;
	runner.expect(!mao::production_full_mix_vocal_mirror_candidate_allowed(vocal_mirror_ownership, 64,
															0.24f),
				      "vocal mirror: expected an unowned boundary-confidence mirror to stay hidden");
	runner.expect(mao::production_full_mix_vocal_mirror_candidate_allowed(vocal_mirror_ownership, 64,
													0.25f),
			      "vocal mirror: expected a measured higher-confidence mirror to remain available");
}

void check_confirmed_exact_other_owner_display(Runner &runner)
{
	mao::FullMixOwnership ownership = {};
	ownership.ambiguous[77 - mao::kFirstMidi] = true;
	mao::FullMixDebugCandidate &dominant = ownership.debug_candidates[0];
	dominant.midi = 77; // F5
	dominant.owner = mao::InstrumentKind::Other;
	dominant.ownership_confidence = 0.84f;
	dominant.other_score = 0.84f;
	dominant.guitar_score = 0.14f;
	dominant.keyboard_score = 0.04f;
	runner.expect(mao::full_mix_confirmed_exact_other_owner_display(ownership, dominant, 77),
		      "Other display ownership: expected dominant exact pitch to survive same-pitch ambiguity");

	mao::FullMixDebugCandidate weak = dominant;
	weak.other_score = 0.62f;
	weak.guitar_score = 0.34f;
	runner.expect(!mao::full_mix_confirmed_exact_other_owner_display(ownership, weak, 77),
		      "Other display ownership: expected weak ambiguous ownership to stay suppressed");

	mao::FullMixDebugCandidate shifted = dominant;
	runner.expect(!mao::full_mix_confirmed_exact_other_owner_display(ownership, shifted, 78),
		      "Other display ownership: expected a different display pitch to stay suppressed");

	ownership.ambiguous[77 - mao::kFirstMidi] = false;
	runner.expect(mao::full_mix_confirmed_exact_other_owner_display(ownership, weak, 77),
			      "Other display ownership: expected a clear exact owner without ambiguity");
}

void check_measured_guitar_owned_b3_vocal_display_recovery(Runner &runner)
{
	mao::FullMixDebugCandidate keyboard_owned_upper_voice = {};
	keyboard_owned_upper_voice.owner = mao::InstrumentKind::Keyboard;
	keyboard_owned_upper_voice.midi = 69;
	keyboard_owned_upper_voice.ownership_confidence = 0.96f;
	keyboard_owned_upper_voice.keyboard_score = 0.96f;
	keyboard_owned_upper_voice.vocal_score = 0.0f;
	keyboard_owned_upper_voice.spectral_level = 1.0f;
	keyboard_owned_upper_voice.pitch_confidence = 0.89f;
	keyboard_owned_upper_voice.periodicity = 0.69f;
	keyboard_owned_upper_voice.harmonic_fit_error = 0.05f;
	keyboard_owned_upper_voice.spectral_centroid = 0.05f;
	keyboard_owned_upper_voice.spectral_slope = 0.04f;
	keyboard_owned_upper_voice.local_noise_level = 0.10f;
	keyboard_owned_upper_voice.harmonic_product_score = 10.0f;
	keyboard_owned_upper_voice.third_octave_ratio = 0.01f;
	keyboard_owned_upper_voice.harmonic_ratios = {1.0f, 0.020f, 0.004f, 0.010f, 0.001f};
	runner.expect(mao::full_mix_display_mirror_supported(
			mao::FullMixDisplayRow::Vocal, keyboard_owned_upper_voice, 69),
			"upper voice display: expected a clean keyboard-owned sustained voice recovery");
	keyboard_owned_upper_voice.harmonic_ratios[1] = 0.12f;
	runner.expect(!mao::full_mix_display_mirror_supported(
			mao::FullMixDisplayRow::Vocal, keyboard_owned_upper_voice, 69),
			"upper voice display: expected a broad piano partial stack to stay suppressed");
	keyboard_owned_upper_voice.harmonic_ratios[1] = 0.020f;
	mao::FullMixOwnership clean_upper_ownership = {};
	clean_upper_ownership.global_note_levels[69 - mao::kFirstMidi] = 1.0f;
	clean_upper_ownership.debug_candidate_count = 1;
	clean_upper_ownership.debug_candidates[0] = keyboard_owned_upper_voice;
	runner.expect(mao::full_mix_clean_upper_vocal_fundamental_supported(keyboard_owned_upper_voice),
			      "upper voice display: expected clean upper profile predicate");
	runner.expect(mao::full_mix_display_mirror_midi(mao::FullMixDisplayRow::Vocal,
									 keyboard_owned_upper_voice, clean_upper_ownership) == 69,
			      "upper voice display: expected exact pitch mirror");
	mao::NoteCandidateList clean_upper_candidates;
	mao::add_full_mix_display_mirror(clean_upper_candidates, clean_upper_ownership,
						 keyboard_owned_upper_voice, mao::FullMixDisplayRow::Vocal);
	runner.expect(candidate_list_has_midi(clean_upper_candidates, 69),
				      "upper voice display: expected production mirror assembly to retain a clean upper voice");
		for (const mao::NoteCandidate &clean_upper_candidate : clean_upper_candidates) {
			if (clean_upper_candidate.midi == 69) {
				runner.expect(clean_upper_candidate.ownership_confidence >= 0.88f,
					      "upper voice display: expected clean upper voice to keep full visual ownership");
				break;
		}
	}
	std::array<float, mao::kNoteProbeCount> clean_upper_raw_powers = {};
	clean_upper_raw_powers[69 - mao::kFirstMidi] = 1.0f;
	mao::NoteCandidateList clean_upper_raw_candidates;
	mao::append_full_mix_raw_exact_pitch_candidates(clean_upper_raw_candidates,
										 clean_upper_ownership,
										 mao::FullMixDisplayRow::Vocal,
										 clean_upper_raw_powers);
		for (const mao::NoteCandidate &clean_upper_candidate : clean_upper_raw_candidates) {
			if (clean_upper_candidate.midi == 69) {
				runner.expect(clean_upper_candidate.ownership_confidence >= 0.88f,
					      "upper voice display: expected raw exact-pitch merge to preserve full visual ownership");
				break;
			}
		}

	// Both real vocal B3 fixtures have this same full-mix profile after the
	// Guitar owner wins arbitration. Keep the regression tied to that shape.
	mao::FullMixDebugCandidate candidate = {};
	candidate.owner = mao::InstrumentKind::Guitar;
	candidate.midi = 59;
	candidate.ownership_confidence = 1.0f;
	candidate.guitar_score = 1.0f;
	candidate.spectral_level = 0.810f;
	candidate.pitch_confidence = 0.601f;
	candidate.periodicity = 0.768f;
	candidate.harmonicity = 1.407f;
	candidate.harmonic_fit_error = 0.328f;
	candidate.spectral_centroid = 0.278f;
	candidate.spectral_slope = 0.077f;
	candidate.local_noise_level = 0.257f;
	candidate.harmonic_product_score = 5.002f;
	candidate.harmonic_ratios = {1.0f, 1.235f, 0.082f, 0.043f, 0.047f};
	runner.expect(mao::full_mix_display_mirror_supported(mao::FullMixDisplayRow::Vocal, candidate, 59),
			      "B3 vocal display: expected measured guitar-owned vocal body recovery");
	candidate.harmonic_ratios[1] = 0.95f;
	runner.expect(!mao::full_mix_display_mirror_supported(mao::FullMixDisplayRow::Vocal, candidate, 59),
			      "B3 vocal display: expected unrelated guitar partial shape to stay out");

	candidate.harmonic_ratios[1] = 1.235f;
	mao::FullMixOwnership ownership = {};
	ownership.guitar[59 - mao::kFirstMidi] = true;
	ownership.global_note_levels[59 - mao::kFirstMidi] = 1.0f;
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = candidate;
	mao::NoteCandidateList candidates;
	mao::add_full_mix_display_mirror(candidates, ownership, candidate,
						 mao::FullMixDisplayRow::Vocal);
	bool mirrored = false;
	for (const mao::NoteCandidate &mirrored_candidate : candidates) {
		if (mirrored_candidate.midi == 59) {
			mirrored = true;
			break;
		}
	}
	runner.expect(mirrored, "B3 vocal display: expected production mirror insertion");
	const mao::NoteCandidateList assembled =
		mao::full_mix_display_candidates(ownership, mao::FullMixDisplayRow::Vocal);
	bool assembled_mirrored = false;
	for (const mao::NoteCandidate &assembled_candidate : assembled) {
		if (assembled_candidate.midi == 59) {
			assembled_mirrored = true;
			break;
		}
	}
	runner.expect(assembled_mirrored,
	      "B3 vocal display: expected full display-candidate assembly to retain the mirror");
	mao::NoteGrid vocal_grid = {};
	mao::NoteGrid guitar_grid = {};
	mao::NoteCell &vocal_cell = vocal_grid.cells[59 % 12];
	mao::NoteCell &guitar_cell = guitar_grid.cells[59 % 12];
	vocal_cell.active = true;
	vocal_cell.midi = 59;
	vocal_cell.level = 1.0f;
	vocal_cell.visual_level = 1.0f;
	guitar_cell.active = true;
	guitar_cell.midi = 59;
	guitar_cell.level = 1.0f;
	guitar_cell.visual_level = 1.0f;
	mao::InstrumentState vocal_state = {};
	mao::suppress_named_owned_same_pitch_vocal_shadows(
		vocal_grid, vocal_state, guitar_grid, ownership, mao::InstrumentKind::Guitar, -1);
	runner.expect(vocal_grid.cells[59 % 12].active,
		      "B3 vocal display: expected Guitar-owned Vocal mirror to survive shadow cleanup");
}

void check_generic_full_mix_recovers_strong_raw_fundamental(Runner &runner)
{
	std::array<float, kNoteProbeCount> powers = {};
	std::array<float, kNoteProbeCount> detection_powers = {};
	std::array<float, kNoteProbeCount> previous_levels = {};
	std::array<float, kNoteProbeCount> current_levels = {};
	constexpr int lower_midi = 64;
	constexpr int upper_midi = lower_midi + 12;

	// The upper octave wins peak ranking, while the direct lower fundamental is
	// still strong in the raw probe. This is the common full-mix guitar/string
	// failure mode that named-source recovery already handles.
	set_probe_level(detection_powers, upper_midi, 1.0f);
	set_probe_level(powers, upper_midi, 1.0f);
	set_probe_level(powers, lower_midi, 0.50f);

	const FullMixOwnership ownership = build_full_mix_ownership(
			powers, detection_powers, 1.0f, previous_levels, current_levels,
			AnalysisInputMode::FullMix, false, true, true);
	runner.expect(current_levels[static_cast<std::size_t>(lower_midi - kFirstMidi)] > 0.0f,
			      "generic full mix raw fundamental: expected lower note level recovery");
	runner.expect(full_mix_debug_for_midi(ownership, lower_midi) != nullptr,
			      "generic full mix raw fundamental: expected lower debug candidate");

	current_levels.fill(0.0f);
	const FullMixOwnership disabled_optional_rows = build_full_mix_ownership(
			powers, detection_powers, 1.0f, previous_levels, current_levels,
			AnalysisInputMode::FullMix, false, false, false);
	runner.expect(disabled_optional_rows.vocal_candidates.empty(),
			      "disabled full mix Vocal path: expected no Vocal candidates");
	runner.expect(disabled_optional_rows.other_candidates.empty(),
			      "disabled full mix Other path: expected no Other candidates");

	powers.fill(0.0f);
	detection_powers.fill(0.0f);
	current_levels.fill(0.0f);
	set_probe_level(detection_powers, upper_midi, 1.0f);
	set_probe_level(powers, upper_midi, 1.0f);
	set_probe_level(powers, lower_midi, 0.14f);
	const FullMixOwnership quiet_ownership = build_full_mix_ownership(
			powers, detection_powers, 1.0f, previous_levels, current_levels,
			AnalysisInputMode::FullMix, false, true, true);
	runner.expect(current_levels[static_cast<std::size_t>(lower_midi - kFirstMidi)] > 0.0f,
			      "generic full mix raw fundamental: expected measurable quiet lower recovery");
	runner.expect(full_mix_debug_for_midi(quiet_ownership, lower_midi) != nullptr,
			      "generic full mix raw fundamental: expected quiet lower debug candidate");

	set_probe_level(powers, lower_midi, 0.08f);
	current_levels.fill(0.0f);
	const FullMixOwnership noise_ownership = build_full_mix_ownership(
			powers, detection_powers, 1.0f, previous_levels, current_levels,
			AnalysisInputMode::FullMix, false, true, true);
	runner.expect(current_levels[static_cast<std::size_t>(lower_midi - kFirstMidi)] == 0.0f,
			      "generic full mix raw fundamental: expected sub-floor lower probe to stay out");
	runner.expect(full_mix_debug_for_midi(noise_ownership, lower_midi) == nullptr,
			      "generic full mix raw fundamental: expected no sub-floor lower debug candidate");
}

void check_raw_shared_pitch_display_fallback(Runner &runner)
{
	std::array<float, kNoteProbeCount> raw_powers = {};
	const int midi = 60;
	set_probe_level(raw_powers, midi, 1.0f);

	FullMixOwnership ownership;
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = midi;
	debug.owner = InstrumentKind::Keyboard;
	debug.ownership_confidence = 1.0f;
	debug.keyboard_score = 0.80f;
	debug.guitar_score = 0.18f;
	debug.vocal_score = 0.34f;
	// Keep this a measured shared-pitch recovery case, not the clean instrumental
	// profile that is intentionally blocked from the Vocal display row.
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.90f;
	debug.periodicity = 0.80f;
	debug.harmonic_fit_error = 0.04f;
	debug.local_noise_level = 0.08f;
	debug.harmonicity = 1.40f;
	debug.harmonic_product_score = 10.0f;
	debug.third_octave_ratio = 0.01f;
	debug.spectral_centroid = 0.20f;
	debug.spectral_slope = 0.25f;
	debug.harmonic_ratios = {1.0f, 0.20f, 0.12f, 0.10f, 0.05f};
	ownership.global_note_levels[static_cast<std::size_t>(midi - kFirstMidi)] = 1.0f;

	const NoteCandidateList guitar =
		full_mix_display_candidates(ownership, FullMixDisplayRow::Guitar, &raw_powers);
	const NoteCandidateList vocal =
		full_mix_display_candidates(ownership, FullMixDisplayRow::Vocal, &raw_powers);
	runner.expect(candidate_list_has_midi(guitar, midi),
			  "raw shared pitch fallback preserves a keyboard-owned guitar-range pitch");
	runner.expect(candidate_list_has_midi(vocal, midi),
			  "raw shared pitch fallback preserves a keyboard-owned vocal-range pitch");

		FullMixOwnership bright_vocal_ownership;
		bright_vocal_ownership.debug_candidate_count = 1;
		FullMixDebugCandidate &bright_vocal = bright_vocal_ownership.debug_candidates[0];
		bright_vocal.midi = midi;
		bright_vocal.owner = InstrumentKind::Other;
		bright_vocal.ownership_confidence = 0.82f;
	bright_vocal.other_score = 0.82f;
	bright_vocal.guitar_score = 0.18f;
	bright_vocal.vocal_score = 0.34f;
		bright_vocal.spectral_level = 0.32f;
		bright_vocal.pitch_confidence = 0.22f;
		bright_vocal.periodicity = 0.72f;
		bright_vocal.harmonic_fit_error = 0.62f;
		bright_vocal.local_noise_level = 0.09f;
		bright_vocal.spectral_centroid = 0.49f;
		bright_vocal.spectral_slope = 1.45f;
	bright_vocal.harmonicity = 2.89f;
	bright_vocal.harmonic_product_score = 10.0f;
	bright_vocal.third_octave_ratio = 0.01f;
		bright_vocal.harmonic_ratios = {1.0f, 0.59f, 1.86f, 0.29f, 0.15f};
		const NoteCandidateList bright_vocal_candidates =
			full_mix_display_candidates(bright_vocal_ownership, FullMixDisplayRow::Vocal,
							   &raw_powers);
		runner.expect(candidate_list_has_midi(bright_vocal_candidates, midi),
				  "raw shared pitch fallback preserves a bright vocal fundamental owned by Other");
		runner.expect(candidate_score_for_midi(bright_vocal_candidates, midi) > 1.0f,
				  "raw shared pitch fallback promotes the bright vocal fundamental over its harmonic alias");

		FullMixOwnership borderline_vocal_ownership;
		borderline_vocal_ownership.debug_candidate_count = 1;
		FullMixDebugCandidate &borderline_vocal = borderline_vocal_ownership.debug_candidates[0];
		borderline_vocal.midi = 59;
	borderline_vocal.owner = InstrumentKind::Guitar;
	borderline_vocal.ownership_confidence = 0.82f;
	borderline_vocal.guitar_score = 0.82f;
	borderline_vocal.vocal_score = 0.34f;
		borderline_vocal.spectral_level = 0.57f;
		borderline_vocal.pitch_confidence = 0.42f;
		borderline_vocal.periodicity = 0.77f;
		borderline_vocal.harmonic_fit_error = 0.33f;
		borderline_vocal.local_noise_level = 0.26f;
		borderline_vocal.spectral_centroid = 0.28f;
	borderline_vocal.harmonicity = 1.40f;
	borderline_vocal.harmonic_product_score = 10.0f;
	borderline_vocal.third_octave_ratio = 0.01f;
		borderline_vocal.harmonic_ratios = {1.0f, 0.18f, 0.12f, 0.08f, 0.04f};
		std::array<float, kNoteProbeCount> borderline_raw_powers = {};
		set_probe_level(borderline_raw_powers, borderline_vocal.midi, 0.24f);
		const NoteCandidateList borderline_vocal_candidates =
			full_mix_display_candidates(borderline_vocal_ownership, FullMixDisplayRow::Vocal,
							   &borderline_raw_powers);
		runner.expect(candidate_list_has_midi(borderline_vocal_candidates, borderline_vocal.midi),
				  "raw shared pitch fallback preserves a noisy but coherent vocal-range fundamental");
	runner.expect(candidate_score_for_midi(borderline_vocal_candidates, borderline_vocal.midi) > 1.0f,
				  "raw shared pitch fallback gives a noisy coherent vocal fundamental strong evidence");

	FullMixOwnership raw_exact_ownership;
	std::array<float, kNoteProbeCount> raw_exact_powers = {};
	set_probe_level(raw_exact_powers, 72, 1.0f);
	set_probe_level(raw_exact_powers, 71, 0.20f);
	set_probe_level(raw_exact_powers, 73, 0.12f);
	NoteCandidateList raw_keyboard_candidates;
	append_full_mix_raw_exact_pitch_candidates(raw_keyboard_candidates, raw_exact_ownership,
													 FullMixDisplayRow::Keyboard, raw_exact_powers);
	runner.expect(candidate_list_has_midi(raw_keyboard_candidates, 72),
				  "exact raw Keyboard pitch is recovered without a classifier candidate");
        NoteCandidateList raw_guitar_candidates;
        append_full_mix_raw_exact_pitch_candidates(raw_guitar_candidates, raw_exact_ownership,
                                                    FullMixDisplayRow::Guitar, raw_exact_powers);
        runner.expect(candidate_list_has_midi(raw_guitar_candidates, 72),
                      "exact raw Guitar pitch is recovered without a classifier candidate");

        NoteCandidateList raw_vocal_candidates;
        append_full_mix_raw_exact_pitch_candidates(raw_vocal_candidates, raw_exact_ownership,
                                                    FullMixDisplayRow::Vocal, raw_exact_powers);
        runner.expect(candidate_list_has_midi(raw_vocal_candidates, 72),
                      "exact raw Vocal pitch is recovered without a classifier candidate");
        runner.expect(candidate_score_for_midi(raw_vocal_candidates, 72) > 1.0f,
                      "exact raw Vocal pitch receives strong display evidence");
    }

void check_raw_supported_guitar_display_recovery(Runner &runner)
{
	constexpr int lower_midi = 45;
	constexpr int upper_midi = lower_midi + 12;
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = upper_midi;
	debug.owner = InstrumentKind::Other;
	debug.guitar_score = 0.13f;
	debug.other_score = 0.87f;

	std::array<float, kNoteProbeCount> tuned_powers = {};
	set_probe_level(tuned_powers, lower_midi, 0.90f);
	set_probe_level(tuned_powers, upper_midi, 1.00f);
	set_probe_level(tuned_powers, upper_midi + 12, 8.00f);
	NoteCandidateList candidates;
	restore_raw_supported_guitar_display_candidates(candidates, ownership, tuned_powers);
	runner.expect(candidate_list_has_midi(candidates, lower_midi),
			      "raw guitar display recovery: expected strong lower fundamental mirror");

	set_probe_level(tuned_powers, lower_midi, 0.10f);
	candidates = {};
	restore_raw_supported_guitar_display_candidates(candidates, ownership, tuned_powers);
	runner.expect(!candidate_list_has_midi(candidates, lower_midi),
			      "raw guitar display recovery: expected weak lower probe to stay out");

	debug.owner = InstrumentKind::Keyboard;
	debug.guitar_score = 0.0f;
	tuned_powers = {};
	set_probe_level(tuned_powers, lower_midi, 0.90f);
	set_probe_level(tuned_powers, upper_midi, 1.00f);
	candidates = {};
	restore_raw_supported_guitar_display_candidates(candidates, ownership, tuned_powers);
	runner.expect(candidate_list_has_midi(candidates, lower_midi),
			      "raw guitar display recovery: expected non-vocal pitched alias to remain visible");
}

void check_shared_pitch_vocal_display_recovery(Runner &runner)
{
	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.owner = InstrumentKind::Keyboard;
	debug.midi = 57;
	debug.keyboard_score = 0.70f;
	debug.vocal_score = 0.0f;
	debug.spectral_level = 1.0f;
	debug.pitch_confidence = 0.82f;
	debug.periodicity = 0.84f;
	debug.harmonic_fit_error = 0.20f;
	debug.local_noise_level = 0.18f;
	debug.spectral_centroid = 0.34f;
	debug.harmonic_ratios = {1.0f, 0.18f, 0.65f, 0.15f, 0.05f};
	ownership.global_note_levels[static_cast<std::size_t>(57 - kFirstMidi)] = 1.0f;
	ownership.guitar_candidates.push_back(NoteCandidate{57, 0.77f, 0.77f});
	ownership.other_candidates.push_back(NoteCandidate{57, 0.95f, 0.95f});

	runner.expect(full_mix_shared_pitch_vocal_display_supported(debug, ownership, 57),
			  "shared vocal pitch: expected a strong exact-pitch display recovery");
	FullMixDebugCandidate clean_high_instrument = debug;
	clean_high_instrument.owner = InstrumentKind::Ambiguous;
	clean_high_instrument.keyboard_score = 0.0f;
	clean_high_instrument.vocal_score = 0.0f;
	clean_high_instrument.spectral_centroid = 0.076f;
	clean_high_instrument.harmonic_ratios = {1.0f, 0.12f, 0.037f, 0.015f, 0.0f};
	runner.expect(!full_mix_shared_pitch_vocal_display_supported(clean_high_instrument, ownership, 57),
			  "shared vocal pitch: expected clean high instrumental shape to stay out");
	runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Vocal, debug, ownership, 57),
			  "shared vocal pitch: expected Vocal mirror support");
	NoteCandidateList candidates;
	add_full_mix_display_mirror(candidates, ownership, debug, FullMixDisplayRow::Vocal);
	runner.expect(candidate_list_has_midi(candidates, 57),
			  "shared vocal pitch: expected Vocal candidate after mirror assembly");
	NoteGrid protected_vocal_grid = {};
	set_midi(protected_vocal_grid, 57, 0.24f);
	InstrumentState protected_vocal_state = {};
	NoteGrid protected_keyboard_grid = {};
	set_midi(protected_keyboard_grid, 57, 0.40f);
	suppress_named_owned_same_pitch_vocal_shadows(protected_vocal_grid, protected_vocal_state,
								  protected_keyboard_grid, ownership,
								  InstrumentKind::Keyboard, -1);
	runner.expect(note_grid_midi_visual_level(protected_vocal_grid, 57) > 0.0f,
				  "shared vocal pitch: expected exact-pitch Vocal mirror to survive shadow cleanup");
	debug.midi = 69;
	ownership.guitar_candidates.push_back(NoteCandidate{57, 0.77f, 0.77f});
	ownership.other_candidates.push_back(NoteCandidate{57, 0.95f, 0.95f});
	runner.expect(full_mix_display_mirror_midi(FullMixDisplayRow::Vocal, debug, ownership) == 57,
			  "shared vocal pitch: expected octave alias without lower global envelope");
	runner.expect(full_mix_shared_pitch_vocal_display_protected(ownership, 57),
			  "shared vocal pitch: expected cleanup protection for an octave alias");

	ownership.guitar_candidates.count = 0;
	ownership.other_candidates.count = 0;
	runner.expect(!full_mix_shared_pitch_vocal_display_supported(debug, ownership, 57),
			  "shared vocal pitch: expected no recovery without a competing measured pitch");
	debug.vocal_rejected_for_polyphony = true;
	ownership.guitar_candidates.push_back(NoteCandidate{57, 0.80f, 0.80f});
	runner.expect(!full_mix_shared_pitch_vocal_display_supported(debug, ownership, 57),
			  "shared vocal pitch: expected polyphony rejection to remain authoritative");
}

void check_root_initial_lock_window(Runner &runner)
{
	runner.expect(!root_initial_lock_ready(1, 150, 0.10f),
		      "root tracking: one 100 ms vote must not lock the initial root");
	runner.expect(root_initial_lock_ready(10, 150, 0.10f),
		      "root tracking: one second of stable votes should lock the initial root");
	runner.expect(root_initial_lock_ready(2, 2, 0.10f),
		      "root tracking: a shorter configured window should cap the initial lock");
	runner.expect(!root_initial_lock_ready(0, 150, 0.10f),
		      "root tracking: an empty vote window must not lock the initial root");
}

void check_tempo_peak_refractory(Runner &runner)
{
	runner.expect(tempo_peak_too_close(0.10f, 0.0f),
			  "tempo peak refractory: adjacent 100 ms crests must merge");
	runner.expect(!tempo_peak_too_close(0.16f, 0.0f),
			  "tempo peak refractory: exact 160 ms boundary must remain distinct");
	runner.expect(!tempo_peak_too_close(0.0f, 0.10f),
			  "tempo peak refractory: non-forward time must not merge");
}

void check_tempo_switch_confirmation_policy(Runner &runner)
{
	runner.expect(
		std::abs(tempo_switch_confirmation_seconds(true, false, true) - 0.70f) < 0.001f,
		"tempo switch policy: harmonic rivals retain the long hold");
	runner.expect(
		std::abs(tempo_switch_confirmation_seconds(true, false, false) - 0.70f) < 0.001f,
		"tempo switch policy: weak harmonic rival must retain the long hold");
	runner.expect(
		std::abs(tempo_switch_confirmation_seconds(true, true, false) - 0.14f) < 0.001f,
		"tempo switch policy: corrected midtempo grid keeps its short confirmation");
	runner.expect(
		std::abs(tempo_switch_confirmation_seconds(false, false, true) - 0.14f) < 0.001f,
		"tempo switch policy: directly supported ordinary change stays responsive");
	runner.expect(
		std::abs(tempo_switch_confirmation_seconds(false, false, false) - 0.32f) < 0.001f,
		"tempo switch policy: uncertain ordinary change keeps a grace period");
}

void check_full_mix_secondary_display_candidate_recovery(Runner &runner)
{
	FullMixOwnership ownership;
	FullMixDebugCandidate &debug = ownership.debug_candidates[0];
	debug.midi = 64;
	debug.owner = InstrumentKind::Keyboard;
	debug.ownership_confidence = 0.86f;
	debug.keyboard_score = 0.92f;
	debug.guitar_score = 0.68f;
	ownership.debug_candidate_count = 1;

	runner.expect(
		full_mix_secondary_display_supported(debug, FullMixDisplayRow::Guitar),
		"full-mix secondary display: strong guitar timbre must survive keyboard ownership");
	runner.expect(
		!full_mix_secondary_display_supported(debug, FullMixDisplayRow::Vocal),
		"full-mix secondary display: unsupported vocal alternative must stay out");

	NoteGrid guitar;
	restore_full_mix_secondary_display_candidates(
		guitar, ownership, FullMixDisplayRow::Guitar, 0.20f, 6);
	runner.expect(
		note_grid_has_midi(guitar, 64),
		"full-mix secondary display: accepted guitar candidate must be visible");

	debug.guitar_score = 0.20f;
	runner.expect(
		!full_mix_secondary_display_supported(debug, FullMixDisplayRow::Guitar),
		"full-mix secondary display: weak timbre alternative must stay out");
	debug.guitar_score = 0.68f;
	debug.midi = kGuitarMinMidi - 1;
	runner.expect(
		!full_mix_secondary_display_supported(debug, FullMixDisplayRow::Guitar),
		"full-mix secondary display: out-of-range guitar pitch must stay out");
}

void check_low_guitar_owned_bass_display_recovery(Runner &runner)
{
	FullMixDebugCandidate candidate = {};
	candidate.owner = InstrumentKind::Guitar;
	candidate.midi = 40;
	candidate.ownership_confidence = 1.0f;
	candidate.guitar_score = 1.0f;
	candidate.spectral_level = 1.0f;
	candidate.pitch_confidence = 0.69f;
	candidate.periodicity = 0.69f;
	candidate.harmonicity = 0.83f;
	candidate.harmonic_fit_error = 0.08f;
	candidate.spectral_centroid = 0.25f;
	candidate.local_noise_level = 0.56f;
	candidate.harmonic_ratios = {1.0f, 0.56f, 0.17f, 0.08f, 0.04f};
	runner.expect(full_mix_debug_bass_display_supported(candidate),
		      "low guitar-owned bass: expected noisy E2 fundamental recovery");

	FullMixOwnership ownership = {};
	ownership.debug_candidate_count = 1;
	ownership.debug_candidates[0] = candidate;
	NoteGrid bass_grid;
	NoteGrid guitar_grid;
	InstrumentState bass_state = {};
	write_note_grid_cell(bass_grid, NoteCandidate{40, 0.50f}, 1.0f, 1.0f);
	write_note_grid_cell(guitar_grid, NoteCandidate{40, 1.0f}, 1.0f, 1.0f);
	suppress_guitar_dominant_same_pitch_bass_shadows(
		bass_grid, bass_state, guitar_grid, ownership, -1, false);
	runner.expect(note_grid_has_midi(bass_grid, 40),
		      "low guitar-owned bass: cleanup must preserve the recovered bass row");

	candidate.midi = 44;
	runner.expect(!full_mix_debug_bass_display_supported(candidate),
		      "low guitar-owned bass: expected recovery to stay within measured range");
}

void check_live_drum_context_arbitration(Runner &runner)
{
	runner.expect(
		music_analyzer::update_live_drum_context(0.0f, 0.72f, true) >= 0.71f,
		"live drum context: strong current hit must seed context");
	runner.expect(
		music_analyzer::update_live_drum_context(0.72f, 0.0f, true) >= 0.59f,
		"live drum context: one missed frame must retain recent context");
	runner.expect(
		music_analyzer::preserved_live_drum_cap(0.72f, 0.80f, 0.40f, true, false) >= 0.62f,
		"live drum context: established secondary hit must resist primary cap");
	runner.expect(
		music_analyzer::preserved_live_drum_cap(0.20f, 0.80f, 0.40f, true, false) == 0.40f,
		"live drum context: unconfirmed context must not bypass cap");
	runner.expect(
		music_analyzer::preserved_live_drum_cap(0.72f, 0.80f, 0.40f, false, false) == 0.40f,
		"live drum context: isolated input must keep existing arbitration");
	runner.expect(
		music_analyzer::preserved_live_drum_cap(0.72f, 0.80f, 0.40f, true, true) == 0.40f,
		"live drum context: one-shot fixtures must keep existing arbitration");
}

void check_generic_tonal_drum_bleed(Runner &runner)
{
	runner.expect(
		music_analyzer::should_suppress_full_mix_low_band_weak_rim_bleed(
			true, 0.72f, 30.28f),
		"full-mix low-band Rim bleed: weak candidate at the measured boundary is suppressed");
	runner.expect(
		music_analyzer::should_suppress_full_mix_low_band_weak_rim_bleed(
			true, 0.60f, 20.0f),
		"full-mix low-band Rim bleed: label-independent measured weak candidate is suppressed");
	runner.expect(
		!music_analyzer::should_suppress_full_mix_low_band_weak_rim_bleed(
			true, 0.73f, 20.0f),
		"full-mix low-band Rim bleed: strong Rim candidate remains visible");
	runner.expect(
		!music_analyzer::should_suppress_full_mix_low_band_weak_rim_bleed(
			true, 0.60f, 30.281f),
		"full-mix low-band Rim bleed: stronger band evidence remains visible");
	runner.expect(
		!music_analyzer::should_suppress_full_mix_low_band_weak_rim_bleed(
			true, 0.30f, 20.0f),
		"full-mix low-band Rim bleed: inactive candidate is unchanged");
	runner.expect(
		!music_analyzer::should_suppress_full_mix_low_band_weak_rim_bleed(
			false, 0.60f, 20.0f),
		"full-mix low-band Rim bleed: non-full-mix input keeps existing behavior");
	runner.expect(
		music_analyzer::should_suppress_generic_tonal_drum_bleed(true, false, true),
		"generic tonal drum bleed: full-mix unlabelled tone must be suppressed");
	runner.expect(
		!music_analyzer::should_suppress_generic_tonal_drum_bleed(true, true, true),
		"generic tonal drum bleed: named drum source must retain calibration");
	runner.expect(
		!music_analyzer::should_suppress_generic_tonal_drum_bleed(true, false, false),
		"generic tonal drum bleed: corroborated transient must retain detection");
		runner.expect(
		!music_analyzer::should_suppress_generic_tonal_drum_bleed(false, false, true),
		"generic tonal drum bleed: isolated mode must retain existing behavior");
	runner.expect(
		music_analyzer::should_suppress_generic_cymbal_cluster_bleed(true, false, 0.70f, 0.65f,
												0.72f, 0.05f),
			"generic cymbal cluster: empty generic cymbal probes must be suppressed");
	runner.expect(
		!music_analyzer::should_suppress_generic_cymbal_cluster_bleed(true, true, 0.70f, 0.65f,
												0.72f, 0.05f),
			"generic cymbal cluster: named drum source must retain calibration");
	runner.expect(
		!music_analyzer::should_suppress_generic_cymbal_cluster_bleed(true, false, 0.70f, 0.65f,
												0.72f, 0.12f),
			"generic cymbal cluster: supported raw cymbal evidence must remain visible");
	runner.expect(
		!music_analyzer::should_suppress_generic_cymbal_cluster_bleed(false, false, 0.70f, 0.65f,
																0.72f, 0.05f),
			"generic cymbal cluster: isolated mode must retain existing behavior");
	runner.expect(
		music_analyzer::should_suppress_generic_unsupported_drum_bleed(
			true, false, false, 0.34f, 1.20f, 1.42f),
		"generic unsupported drum bleed: unlabelled unsupported row must be suppressed");
	runner.expect(
		!music_analyzer::should_suppress_generic_unsupported_drum_bleed(
			true, true, false, 0.34f, 1.20f, 1.42f),
		"generic unsupported drum bleed: named drum source must retain calibration");
	runner.expect(
		!music_analyzer::should_suppress_generic_unsupported_drum_bleed(
			true, false, true, 0.34f, 1.20f, 1.42f),
		"generic unsupported drum bleed: supported shape must remain visible");
	runner.expect(
		!music_analyzer::should_suppress_generic_unsupported_drum_bleed(
			true, false, false, 0.34f, 1.42f, 1.42f),
		"generic unsupported drum bleed: threshold-reaching score must remain visible");
	runner.expect(
		!music_analyzer::should_suppress_generic_unsupported_drum_bleed(
			false, false, false, 0.34f, 1.20f, 1.42f),
		"generic unsupported drum bleed: isolated mode must retain existing behavior");
	runner.expect(
				music_analyzer::should_suppress_generic_low_band_pitched_kick_bleed(
						true, false, true, false, true, false, 0.85f, 0.90f, 0.12f, 0.03f, 0.08f, 1.0f),
		"generic pitched kick bleed: low-band vocal tail must be suppressed");
	runner.expect(
				!music_analyzer::should_suppress_generic_low_band_pitched_kick_bleed(
						true, true, true, false, true, false, 0.85f, 0.90f, 0.12f, 0.03f, 0.08f, 1.0f),
		"generic pitched kick bleed: named drum source must retain calibration");
	runner.expect(
				!music_analyzer::should_suppress_generic_low_band_pitched_kick_bleed(
						true, false, true, false, true, true, 0.85f, 0.90f, 0.12f, 0.03f, 0.08f, 1.0f),
		"generic pitched kick bleed: corroborated non-kick shape must remain visible");
	runner.expect(
				!music_analyzer::should_suppress_generic_low_band_pitched_kick_bleed(
						true, false, true, false, true, false, 0.85f, 0.90f, 0.12f, 0.03f, 0.18f, 1.0f),
		"generic pitched kick bleed: kick click evidence must remain visible");
	runner.expect(
				!music_analyzer::should_suppress_generic_low_band_pitched_kick_bleed(
						true, false, false, false, true, false, 0.85f, 0.90f, 0.12f, 0.03f, 0.08f, 1.0f),
		"generic pitched kick bleed: unpitched kick must retain generic detection");
	runner.expect(
				!music_analyzer::should_suppress_generic_low_band_pitched_kick_bleed(
						false, false, true, false, true, false, 0.85f, 0.90f, 0.12f, 0.03f, 0.08f, 1.0f),
		"generic pitched kick bleed: isolated mode must retain existing behavior");
	runner.expect(
		music_analyzer::should_suppress_source_hinted_vocal_drum_bleed(true, false, true, 0.70f),
		"vocal source drum bleed: explicit vocal source must suppress unlabelled row");
	runner.expect(
		!music_analyzer::should_suppress_source_hinted_vocal_drum_bleed(true, true, true, 0.70f),
		"vocal source drum bleed: named drum source must retain kit detection");
	runner.expect(
		!music_analyzer::should_suppress_source_hinted_vocal_drum_bleed(true, false, false, 0.70f),
		"vocal source drum bleed: generic full mix must retain existing detection");
	runner.expect(
		!music_analyzer::should_suppress_source_hinted_vocal_drum_bleed(false, false, true, 0.70f),
		"vocal source drum bleed: isolated mode must retain existing behavior");
	runner.expect(
		music_analyzer::should_suppress_generic_high_confidence_vocal_drum_bleed(
			true, false, 0.90f, false, 1.0f, 0.70f),
		"generic confident vocal drum bleed: quiet generic kit row must be suppressed");
	runner.expect(
		!music_analyzer::should_suppress_generic_high_confidence_vocal_drum_bleed(
			true, false, 0.899f, false, 1.0f, 0.70f),
		"generic confident vocal drum bleed: confidence below boundary must remain visible");
	runner.expect(
		!music_analyzer::should_suppress_generic_high_confidence_vocal_drum_bleed(
			true, false, 0.95f, true, 1.0f, 0.70f),
		"generic confident vocal drum bleed: corroborated transient must remain visible");
	runner.expect(
		!music_analyzer::should_suppress_generic_high_confidence_vocal_drum_bleed(
			true, true, 0.95f, false, 1.0f, 0.70f),
		"generic confident vocal drum bleed: named drum source must retain calibration");
	runner.expect(
		!music_analyzer::should_suppress_generic_high_confidence_vocal_drum_bleed(
			false, false, 0.95f, false, 1.0f, 0.70f),
		"generic confident vocal drum bleed: isolated mode must retain existing behavior");
	runner.expect(
		!music_analyzer::should_suppress_generic_high_confidence_vocal_drum_bleed(
			true, false, 0.95f, false, 1.0f, 0.30f),
		"generic confident vocal drum bleed: display-floor row must remain unchanged");
	runner.expect(
		!music_analyzer::should_suppress_generic_high_confidence_vocal_drum_bleed(
			true, false, 0.95f, false, 1.11f, 0.70f),
		"generic confident vocal drum bleed: measurable transient ratio must remain visible");
	runner.expect(
		music_analyzer::should_suppress_generic_voiced_drum_bleed(
			true, false, true, false, 1.20f, 0.70f),
		"generic voiced drum bleed: quiet non-kick row without a transient must be suppressed");
	runner.expect(
		!music_analyzer::should_suppress_generic_voiced_drum_bleed(
			true, false, true, true, 1.20f, 0.70f),
		"generic voiced drum bleed: corroborated transient must remain visible");
	runner.expect(
		!music_analyzer::should_suppress_generic_voiced_drum_bleed(
			true, true, true, false, 1.20f, 0.70f),
		"generic voiced drum bleed: named drum source must retain calibration");
	runner.expect(
		!music_analyzer::should_suppress_generic_voiced_drum_bleed(
			true, false, true, false, 1.26f, 0.70f),
		"generic voiced drum bleed: stronger transient ratio must remain visible");
	runner.expect(
				music_analyzer::should_suppress_generic_tonal_non_kick_drum_bleed(true, false, true, false, false,
															0.70f),
		"generic tonal non-kick drum bleed: unlabelled soft tonal row must be suppressed");
	runner.expect(
				music_analyzer::should_suppress_generic_tonal_non_kick_drum_bleed(true, false, true, false, true,
															0.70f),
		"generic tonal non-kick drum bleed: vocal harmonic shape must not bypass suppression");
	runner.expect(
				!music_analyzer::should_suppress_generic_tonal_non_kick_drum_bleed(true, false, true, false, true,
															0.70f, 1.30f),
		"generic tonal non-kick drum bleed: supported soft crest must remain visible");
	runner.expect(
				music_analyzer::should_suppress_generic_tonal_non_kick_drum_bleed(true, false, true, false, true,
															0.70f, 1.10f),
		"generic tonal non-kick drum bleed: supported low crest must be suppressed");
	runner.expect(
				!music_analyzer::should_suppress_generic_tonal_non_kick_drum_bleed(true, false, true, true, false,
															0.70f),
		"generic tonal non-kick drum bleed: corroborated transient must remain visible");
	runner.expect(
				!music_analyzer::should_suppress_generic_tonal_non_kick_drum_bleed(true, true, true, false, false,
															0.70f),
		"generic tonal non-kick drum bleed: named drum source must retain calibration");
	runner.expect(
				!music_analyzer::should_suppress_generic_tonal_non_kick_drum_bleed(true, false, true, false, false,
															0.30f),
		"generic tonal non-kick drum bleed: display-floor row must remain unchanged");
	runner.expect(
		music_analyzer::should_suppress_generic_pitched_empty_drum_band_bleed(
			true, false, true, true, 0.95f, 0.01f, 0.31f, 0.26f, 0.20f, 0.54f),
		"generic empty drum band: pitched onset bleed must be suppressed");
	runner.expect(
		!music_analyzer::should_suppress_generic_pitched_empty_drum_band_bleed(
			true, false, true, true, 0.95f, 0.08f, 0.31f, 0.26f, 0.20f, 0.54f),
		"generic empty drum band: measured class band must remain visible");
	runner.expect(
		!music_analyzer::should_suppress_generic_pitched_empty_drum_band_bleed(
			true, true, true, true, 0.95f, 0.01f, 0.31f, 0.26f, 0.20f, 0.54f),
		"generic empty drum band: named drum source must retain calibration");
	runner.expect(
		!music_analyzer::should_suppress_generic_pitched_empty_drum_band_bleed(
			true, false, true, true, 0.95f, 0.01f, 0.31f, 0.50f, 0.20f, 0.30f),
		"generic empty drum band: low-band hit must retain existing detection");
	runner.expect(
		music_analyzer::should_suppress_generic_monophonic_pitched_drum_bleed(
			true, false, 1, 0.60f, 1.55f, 1.90f, 0.08f, 0.76f, 0.16f),
		"generic monophonic pitched drum bleed: weak mid-dominant tone must be suppressed");
	runner.expect(
		music_analyzer::should_suppress_generic_monophonic_pitched_drum_bleed(
			true, false, 1, 0.60f, 1.55f, 1.90f, 0.60f, 0.33f, 0.07f),
		"generic monophonic pitched drum bleed: weak low-dominant tone must be suppressed");
	runner.expect(
		!music_analyzer::should_suppress_generic_monophonic_pitched_drum_bleed(
			true, false, 2, 0.60f, 1.55f, 1.90f, 0.08f, 0.76f, 0.16f),
		"generic monophonic pitched drum bleed: polyphonic mix must retain detection");
	runner.expect(
		!music_analyzer::should_suppress_generic_monophonic_pitched_drum_bleed(
			true, true, 1, 0.60f, 1.55f, 1.90f, 0.08f, 0.76f, 0.16f),
		"generic monophonic pitched drum bleed: named drum source must retain calibration");
	runner.expect(
		!music_analyzer::should_suppress_generic_monophonic_pitched_drum_bleed(
			true, false, 1, 0.60f, 1.95f, 1.90f, 0.08f, 0.76f, 0.16f),
		"generic monophonic pitched drum bleed: sharp transient must retain detection");
}

void check_direct_display_prioritizes_owned_candidates(Runner &runner)
{
	NoteCandidateList candidates;
	candidates.push_back(NoteCandidate{72, 1.0f, 0.20f, true});
	candidates.push_back(NoteCandidate{60, 0.15f, 0.75f, false});
	prioritize_confident_direct_display_candidates(candidates, 0.55f);

	NoteGrid grid;
	InstrumentState state = {};
	set_instrument_note_set_from_candidates(grid, state, candidates, -1, 1.0f, 0.10f, 1);
	runner.expect(note_grid_has_midi(grid, 60),
			  "direct display priority: expected owned direct note to win over a mirror");
	runner.expect(!note_grid_has_midi(grid, 72),
			  "direct display priority: expected displaced mirror to stay out of the one-note view");
}

void check_vocal_mirror_confidence_boundary(Runner &runner)
{
	FullMixOwnership ownership = {};
	static constexpr int kMidi = 60;
	runner.expect(
		!production_full_mix_vocal_mirror_candidate_allowed(ownership, kMidi, 0.24f),
		"vocal mirror boundary: expected unconfirmed 0.24 mirror to stay out");
	ownership.vocal[static_cast<std::size_t>(kMidi - kFirstMidi)] = true;
	runner.expect(
		production_full_mix_vocal_mirror_candidate_allowed(ownership, kMidi, 0.24f),
		"vocal mirror boundary: expected confirmed Vocal row to retain its boundary candidate");
	runner.expect(
		production_full_mix_vocal_mirror_candidate_allowed(FullMixOwnership{}, kMidi, 0.25f),
		"vocal mirror boundary: expected stronger mirror evidence to remain available");
}

void check_shared_pitch_vocal_requires_voice_evidence(Runner &runner)
{
	FullMixOwnership ownership = {};
	ownership.other_candidates.push_back(NoteCandidate{60, 0.80f, 0.90f, false});
	FullMixDebugCandidate debug = {};
	debug.owner = InstrumentKind::Other;
	debug.midi = 60;
	debug.vocal_score = 0.0f;
	debug.spectral_level = 0.90f;
	debug.pitch_confidence = 0.90f;
	debug.periodicity = 0.80f;
	debug.harmonic_fit_error = 0.20f;
	debug.spectral_centroid = 0.20f;
	debug.local_noise_level = 0.10f;
	debug.harmonic_ratios[1] = 0.20f;
	debug.harmonic_ratios[2] = 0.10f;

	runner.expect(
		!full_mix_shared_pitch_vocal_display_supported(debug, ownership, 60),
		"shared Vocal pitch: expected an unprofiled zero-score instrumental to stay out");
	debug.vocal_tone_profile_supported = true;
	runner.expect(
		full_mix_shared_pitch_vocal_display_supported(debug, ownership, 60),
		"shared Vocal pitch: expected a profile-backed recovery to remain available");
	debug.vocal_tone_profile_supported = false;
	debug.owner = InstrumentKind::Ambiguous;
	runner.expect(
		!full_mix_shared_pitch_vocal_display_supported(debug, ownership, 60),
		"shared Vocal pitch: expected an unprofiled zero-score ambiguous owner to stay out");
}

void check_low_mid_vocal_recovery_requires_voice_evidence(Runner &runner)
{
	FullMixDebugCandidate instrumental_b3 = {};
	instrumental_b3.owner = InstrumentKind::Guitar;
	instrumental_b3.midi = 59;
	instrumental_b3.spectral_level = 0.95f;
	instrumental_b3.pitch_confidence = 0.90f;
	instrumental_b3.periodicity = 0.82f;
	instrumental_b3.harmonic_fit_error = 0.08f;
	instrumental_b3.local_noise_level = 0.08f;
	instrumental_b3.spectral_centroid = 0.20f;
	instrumental_b3.spectral_slope = 0.16f;
	instrumental_b3.harmonic_product_score = 12.0f;
	instrumental_b3.harmonic_ratios = {1.0f, 0.30f, 0.10f, 0.04f, 0.02f};
	runner.expect(
		!full_mix_low_mid_vocal_recovery_supported(instrumental_b3),
		"low-mid Vocal recovery: expected an unprofiled instrumental B3 to stay hidden");

	FullMixDebugCandidate profiled_voice = instrumental_b3;
	profiled_voice.vocal_score = 0.20f;
	profiled_voice.vocal_tone_profile_supported = true;
	runner.expect(
		full_mix_low_mid_vocal_recovery_supported(profiled_voice),
		"low-mid Vocal recovery: expected a profiled low-register voice to remain supported");
}

void check_compact_mid_voice_profile_boundary(Runner &runner)
{
	NoteEvidence compact_voice = {};
	compact_voice.spectral_level = 1.0f;
	compact_voice.pitch_confidence = 0.89f;
	compact_voice.periodicity = 0.83f;
	compact_voice.harmonic_fit_error = 0.04f;
	compact_voice.local_noise_level = 0.15f;
	compact_voice.spectral_centroid = 0.24f;
        compact_voice.spectral_slope = 0.26f;
        compact_voice.simultaneous_onset = 0.25f;
        compact_voice.pitch_stability = 0.42f;
        compact_voice.harmonic_ratios = {1.0f, 0.32f, 0.25f, 0.05f, 0.04f};
        runner.expect(
            full_mix_vocal_tone_profile_supported(compact_voice, 60, 0.32f, 0.25f, 0.05f, 0.04f),
            "compact Vocal profile: expected a settled mid voice to be admitted");
        compact_voice.ownership_scores[static_cast<std::size_t>(InstrumentKind::Vocal)] = 0.70f;
        runner.expect(
            full_mix_direct_vocal_owner_supported(compact_voice, 60),
            "compact Vocal profile: expected the full-mix owner gate to retain the admitted voice");

        compact_voice.pitch_confidence = 0.70f;
        runner.expect(
		!full_mix_vocal_tone_profile_supported(compact_voice, 60, 0.32f, 0.25f, 0.05f, 0.04f),
		"compact Vocal profile: expected weak pitch confidence to stay rejected");
	compact_voice.local_noise_level = 0.15f;
	compact_voice.pitch_confidence = 0.89f;
	compact_voice.simultaneous_onset = 0.45f;
	runner.expect(
		!full_mix_vocal_tone_profile_supported(compact_voice, 60, 0.32f, 0.25f, 0.05f, 0.04f),
		"compact Vocal profile: expected crowded onset to stay rejected");
}

void check_misrouted_vocal_harmonic_stack_boundary(Runner &runner)
{
	FullMixDebugCandidate voice = {};
	voice.midi = 60;
	voice.spectral_level = 0.92f;
	voice.pitch_confidence = 0.89f;
	voice.periodicity = 0.78f;
	voice.harmonic_fit_error = 0.06f;
	voice.local_noise_level = 0.14f;
	voice.spectral_centroid = 0.22f;
	voice.spectral_slope = 0.18f;
	voice.harmonic_ratios = {1.0f, 0.18f, 0.08f, 0.06f, 0.04f};
	runner.expect(
		full_mix_misrouted_vocal_harmonic_stack_supported(voice),
		"misrouted Vocal profile: expected a voiced upper-harmonic tail to qualify for display recovery");

	voice.harmonic_ratios = {1.0f, 0.32f, 0.05f, 0.03f, 0.002f};
	runner.expect(
		!full_mix_misrouted_vocal_harmonic_stack_supported(voice),
		"misrouted Vocal profile: expected a clean guitar-like decay to stay rejected");
	voice.harmonic_ratios = {1.0f, 0.08f, 0.05f, 0.006f, 0.001f};
	runner.expect(
		!full_mix_misrouted_vocal_harmonic_stack_supported(voice),
		"misrouted Vocal profile: expected a clean piano-like decay to stay rejected");

	voice.harmonic_ratios = {1.0f, 0.18f, 0.08f, 0.06f, 0.04f};
	voice.local_noise_level = 0.40f;
	runner.expect(
		!full_mix_misrouted_vocal_harmonic_stack_supported(voice),
		"misrouted Vocal profile: expected a noisy transient to stay rejected");
}

int run()
{
	Runner runner;
	check_measured_low_hihat_crash_primary_recovery(runner);
	check_measured_ride_shape_recovery(runner);
    check_confirmed_exact_other_owner_display(runner);
	check_measured_guitar_owned_b3_vocal_display_recovery(runner);
	check_generic_full_mix_recovers_strong_raw_fundamental(runner);
	check_raw_shared_pitch_display_fallback(runner);
	check_raw_supported_guitar_display_recovery(runner);
	mao::FullMixDebugCandidate sparse_vocal_octave_alias;
	sparse_vocal_octave_alias.owner = mao::InstrumentKind::Vocal;
	sparse_vocal_octave_alias.midi = 60;
	sparse_vocal_octave_alias.vocal_score = 0.807f;
	sparse_vocal_octave_alias.keyboard_score = 0.193f;
	sparse_vocal_octave_alias.spectral_level = 1.0f;
	sparse_vocal_octave_alias.pitch_confidence = 0.915f;
	sparse_vocal_octave_alias.periodicity = 0.702f;
	sparse_vocal_octave_alias.harmonic_fit_error = 0.042f;
	sparse_vocal_octave_alias.local_noise_level = 0.057f;
	sparse_vocal_octave_alias.spectral_centroid = 0.021f;
	sparse_vocal_octave_alias.spectral_slope = 0.011f;
	sparse_vocal_octave_alias.harmonic_ratios = {1.0f, 0.033f, 0.010f, 0.000f, 0.001f};
	mao::FullMixOwnership sparse_vocal_octave_ownership;
	sparse_vocal_octave_ownership.global_note_levels[48 - mao::kFirstMidi] = 0.20f;
	runner.expect(mao::full_mix_display_mirror_midi(mao::FullMixDisplayRow::Guitar,
							 sparse_vocal_octave_alias,
							 sparse_vocal_octave_ownership) == 48,
		      "sparse vocal-owned C4 guitar body: expected C3 display alias");
	runner.expect(mao::full_mix_display_mirror_supported(mao::FullMixDisplayRow::Guitar,
						      sparse_vocal_octave_alias, 48),
		      "sparse vocal-owned C4 guitar body: expected C3 mirror support");
	FullMixDebugCandidate partial_rich_guitar;
	partial_rich_guitar.midi = 57;
	partial_rich_guitar.harmonic_ratios = {1.0f, 0.46f, 0.048f, 0.072f, 0.010f};
	runner.expect(mao::partial_rich_misrouted_guitar_display_supported(partial_rich_guitar),
		      "partial-rich middle guitar body: expected shadow-pruning recovery");
	partial_rich_guitar.harmonic_ratios[4] = 0.002f;
	runner.expect(!mao::partial_rich_misrouted_guitar_display_supported(partial_rich_guitar),
		      "partial-rich middle guitar body: expected lower-bound rejection");
	FullMixDebugCandidate low_other_guitar = {};
	low_other_guitar.midi = 45;
	low_other_guitar.owner = InstrumentKind::Other;
	low_other_guitar.ownership_confidence = 0.86f;
	low_other_guitar.other_score = 0.86f;
	low_other_guitar.guitar_score = 0.14f;
	low_other_guitar.spectral_level = 0.80f;
	low_other_guitar.pitch_confidence = 0.55f;
	low_other_guitar.periodicity = 0.74f;
	low_other_guitar.harmonic_fit_error = 0.30f;
	low_other_guitar.local_noise_level = 0.34f;
	low_other_guitar.harmonic_ratios = {1.0f, 1.12f, 0.62f, 0.24f, 0.05f};
	runner.expect(full_mix_display_mirror_supported(FullMixDisplayRow::Guitar, low_other_guitar, 45),
		      "low other-owned guitar body: expected bounded A2 mirror");
	low_other_guitar.midi = 48;
	runner.expect(!full_mix_display_mirror_supported(FullMixDisplayRow::Guitar, low_other_guitar, 48),
		      "low other-owned guitar body: expected range guard");
	check_other_owned_electric_bass_body_recovery(runner);
	check_keyboard_owned_clean_low_mid_guitar_display(runner);
	check_shared_keyboard_display_recovers_strong_pitched_body(runner);
	check_full_mix_direct_vocal_owner_requires_voice_evidence(runner);
	check_misrouted_vocal_mirror_requires_classifier_evidence(runner);
	check_soft_vocal_display_recovers_exact_midrange_pitch(runner);
	check_sustained_other_owned_vocal_display_recovery(runner);
	check_shared_pitch_vocal_display_recovery(runner);
	check_clean_instrumental_vocal_mirror_blocks_misclassified_owner(runner);
	check_vocal_confirmation_suppresses_all_pending_candidates(runner);
	check_tracked_vocal_continuation(runner);
	check_generic_vocal_display_confirmation(runner);
	check_low_vocal_alias_requires_classifier_evidence(runner);
	check_missing_low_acoustic_e1_keyboard_octave_alias(runner);
	check_clean_acoustic_guitar_piano_confusion_recovery(runner);
	check_ambiguous_full_mix_display_fallback(runner);
	check_initial_generic_snare_onset_recovery(runner);
	check_low_wind_other_octave_alias_without_lower_level(runner);
	check_mid_acoustic_guitar_display_floor(runner);
	check_auto_source_mode_resolution(runner);
	check_low_acoustic_bass_suboctave_display(runner);
	check_low_brass_suboctave_display(runner);
	check_quiet_monophonic_other_recovery_bounds(runner);
	check_quiet_monophonic_other_visual_floor(runner);
	check_recovered_monophonic_fundamental_blocks_lower_repromotion(runner);
	check_supported_low_monophonic_other_fundamental(runner);
	check_direct_upper_other_octave_primary(runner);
	check_crowded_guitar_prune_modes(runner);
	check_displayed_same_root_plain_guitar_primary(runner);
	check_displayed_supported_plain_guitar_primary(runner);
	check_tightly_labeled_plain_major_guitar_third_recovery(runner);
	check_guitar_major_triad_analysis_flat_seventh_recovery(runner);
	check_source_supported_plain_guitar_alias_recovery(runner);
	check_crowded_probe_supported_guitar_rootless_plain_alias(runner);
	check_probe_supported_guitar_extension_base_alias_recovery(runner);
	check_probe_supported_guitar_plain_triad_replaces_weak_relative_primary(runner);
	check_probe_only_guitar_plain_triad_recovery(runner);
	check_visible_diminished_guitar_alias_recovery(runner);
	check_visible_augmented_guitar_alias_recovery(runner);
	check_mixed_global_superset_extension_aliases(runner);
	check_strict_symmetric_dim7_global_recovery(runner);
	check_strict_weak_root_dominant_global_recovery(runner);
	check_mixed_global_display_chord_fallback(runner);
	check_plain_guitar_voicing_rejects_crowded_root_fifth_quality(runner);
	check_displayed_guitar_single_note_probe_profile(runner);
	check_displayed_guitar_root_residue_rejects_harmonic_stack(runner);
	check_supported_guitar_candidate_alias_merge(runner);
	check_visible_root_fifth_power_alias_survives_probe_third_leak(runner);
	check_supported_guitar_display_extension_aliases(runner);
	check_measured_final_guitar_dominant_seventh_promotion(runner);
	check_analysis_complete_guitar_display_major_seventh_aliases(runner);
	check_analysis_complete_guitar_source_dominant_seventh_aliases_after_prune(runner);
	check_probe_supported_guitar_source_dominant_seventh_aliases_after_prune(runner);
	check_probe_supported_guitar_rootless_major_seventh_with_analysis_residue(runner);
	check_probe_supported_guitar_rootless_minor_sixth_alias(runner);
	check_note_tracking_temporal_stability(runner);
	check_chord_tracking_preserves_equivalent_alias_order(runner);
	check_chord_tracking_holds_partial_frames_and_clears_silence(runner);
	check_chord_tracking_replaces_same_root_quality(runner);
	check_chord_tracking_switches_on_strong_raw_change(runner);
	check_global_chord_tracking_honors_selected_raw_change(runner);
	check_chord_uncertainty_preserves_the_displayed_candidate(runner);
	check_chord_candidate_prefers_unambiguous_raw_common_chord(runner);
	check_chord_suspension_requires_missing_third(runner);
	check_chord_recovery_accepts_weak_keyboard_root(runner);
	check_keyboard_minor_quality_survives_major_seventh_residue(runner);
	check_keyboard_strong_minor_major_seventh_is_preserved(runner);
	check_chord_candidate_prefers_same_root_smoothed_triad(runner);
	check_initial_chord_confirmation_preserves_minor_third_evidence(runner);
	check_keyboard_chord_keeps_a_weak_third(runner);
	check_keyboard_chord_prefers_supported_plain_quality(runner);
	check_keyboard_power_chord_recovers_buried_fifth(runner);
	check_keyboard_power_chord_crosses_hand_span(runner);
	check_keyboard_power_chord_recovers_weak_inverted_root(runner);
	check_keyboard_power_chord_display_floor(runner);
	check_keyboard_chord_recovers_wide_span_weak_dim(runner);
	check_keyboard_quality_recovery_ignores_resonance(runner);
	check_keyboard_chord_only_grid_recovers_weak_tone(runner);
	check_keyboard_smoothed_grid_tolerates_chromatic_spill(runner);
	check_ambiguous_guitar_power_quality_keeps_both_plain_aliases(runner);
	check_display_guitar_power_opposite_quality_alias(runner);
	check_compact_guitar_power_raw_profile_third_aliases(runner);
	check_same_pitch_guitar_bass_shadow_uses_any_matching_debug(runner);
	check_keyboard_owned_same_pitch_vocal_shadow_uses_weak_target_guard(runner);
	check_other_owned_same_pitch_vocal_shadow_uses_measured_threshold(runner);
	check_vocal_owned_same_pitch_bass_shadow_uses_measured_ratio(runner);
	check_measured_vocal_survives_bass_duplicate_cleanup(runner);
	check_other_owned_same_pitch_bass_shadow_uses_measured_ratio(runner);
	check_direct_full_mix_bass_survives_alias_cleanup(runner);
	check_keyboard_owned_same_pitch_bass_shadow_uses_weak_ceiling(runner);
	check_keyboard_owned_same_pitch_bass_shadow_uses_dominant_ratio(runner);
	check_other_owned_pitch_class_keyboard_shadow_is_attenuated(runner);
	check_measured_other_fundamental_display_level_boost(runner);
	check_electronic_keyboard_other_shadow_is_attenuated(runner);
	check_lower_other_pitch_class_keyboard_octave_shadow_is_attenuated(runner);
    check_low_electronic_keyboard_octave_alias_mirrors_lower_note(runner);
    check_missing_low_g1_keyboard_octave_alias_mirrors_without_lower_note(runner);
    check_missing_low_ambiguous_g1_keyboard_octave_alias_mirrors(runner);
    check_missing_low_ambiguous_e1_f1_keyboard_octave_aliases(runner);
    check_other_owned_electronic_keyboard_alias_mirrors_upper_note(runner);
	check_clean_organ_keyboard_alias_mirrors_supported_upper_note(runner);
	check_low_confidence_bass_octave_keyboard_alias_visual_cap(runner);
	check_ambiguous_electronic_keyboard_promotes_exact_lower_octave(runner);
	check_raw_supported_mid_keyboard_lower_octave_promotes_alias(runner);
	check_measured_low_keyboard_octave_alias_becomes_primary(runner);
	check_measured_low_keyboard_double_octave_alias_becomes_primary(runner);
	check_lower_non_guitar_pitch_class_guitar_octave_shadow_uses_measured_levels(runner);
	check_final_low_bass_harmonic_alias_cap(runner);
	check_final_low_keyboard_display_recovery(runner);
	check_non_guitar_owned_guitar_octave_alias_display_is_suppressed(runner);
	check_other_dominant_same_pitch_guitar_display_is_pruned(runner);
	check_other_dominant_octave_alias_guitar_display_is_pruned(runner);
	check_display_ownership_scale_keeps_confirmed_mid_confidence_visible(runner);
	check_direct_display_promotion_is_post_cleanup_only(runner);
	check_stable_vocal_display_floor_keeps_score_and_confidence_in_sync(runner);
	check_low_confidence_mirror_cell_uses_visual_floor_without_changing_level(runner);
	check_note_smoothing_preserves_visual_floor_and_display_attenuation(runner);
	check_low_acoustic_guitar_display_mirror_gets_bright_score_floor(runner);
    check_high_clean_acoustic_guitar_display_mirror_gets_bright_score_floor(runner);
    check_moderate_guitar_owner_display_survives_shadow_cleanup(runner);
    check_low_other_owned_guitar_mirror_survives_shadow_cleanup(runner);
	check_existing_upper_clean_guitar_visual_note_is_brightened(runner);
	check_existing_upper_keyboard_visual_note_profile(runner);
	check_mixed_source_plain_chord_fallback(runner);
	check_existing_ambiguous_upper_guitar_visual_note_is_brightened(runner);
	check_verified_ambiguous_upper_guitar_mirror_keeps_contrast(runner);
	check_ambiguous_upper_guitar_visual_cap_preserves_verified_pitch(runner);
	check_existing_reed_brass_other_visual_note_is_brightened(runner);
	check_other_owned_low_wind_alias_maps_to_lower_octave(runner);
	check_ambiguous_smooth_violin_alias_maps_to_lower_octave(runner);
	check_vocal_owned_upper_alias_promotes_supported_lower_primary(runner);
	check_visible_lower_octave_primary_preserves_visual_strength(runner);
	check_low_wind_other_octave_alias_promotes_raw_fundamental(runner);
	check_low_wind_other_octave_alias_requires_upper_stack(runner);
	check_measured_missing_low_sax_fundamental_is_promoted(runner);
	check_mixed_other_harmonic_stack_recovers_low_fundamental(runner);
	check_isolated_vocal_lower_harmonic_fundamental(runner);
	check_harmonic_product_subharmonic_evidence(runner);
	check_residual_polyphonic_pitch_set_recovery(runner);
	check_root_initial_lock_window(runner);
	check_tempo_peak_refractory(runner);
	check_tempo_switch_confirmation_policy(runner);
	check_full_mix_secondary_display_candidate_recovery(runner);
	check_low_guitar_owned_bass_display_recovery(runner);
	check_live_drum_context_arbitration(runner);
	check_generic_tonal_drum_bleed(runner);
	check_direct_display_prioritizes_owned_candidates(runner);
	check_vocal_mirror_confidence_boundary(runner);
	check_shared_pitch_vocal_requires_voice_evidence(runner);
	check_low_mid_vocal_recovery_requires_voice_evidence(runner);
	check_compact_mid_voice_profile_boundary(runner);
	check_misrouted_vocal_harmonic_stack_boundary(runner);
	if (runner.failures) {
		std::fprintf(stderr, "analyzer_internal: %d/%d checks failed\n", runner.failures,
			     runner.checks);
		return 1;
	}
	std::printf("analyzer_internal: %d checks passed\n", runner.checks);
	return 0;
}

} // namespace test_internal
} // namespace mao

int main()
{
	return mao::test_internal::run();
}
