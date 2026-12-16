#pragma once

#include "bpm_display_stability.hpp"
#include "audio_activity_gate.hpp"
#include "pcm_tempo_history.hpp"
#include "pcm_spectral_tempo.hpp"
#include "key_mode_estimator.hpp"
#include "routing_duplicate_consensus.hpp"
#include "native_timbre_features.hpp"

#if defined(MAO_ENABLE_BASIC_PITCH)
#include "basic_pitch_onnx_worker.hpp"
#include "basic_pitch_pcm_history.hpp"
#include "basic_pitch_result_timing.hpp"
#endif

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

struct Opaque_BTT_Struct;

namespace mao {

constexpr std::size_t kLegacyAnalysisWindow = 4096;
constexpr std::size_t kAnalysisWindow = 8192;
// Keep the optional Other classifier code available for diagnostics without
// enabling a low-confidence catch-all instrument result in normal products.
constexpr bool kEnableVocalDetection = true;
constexpr bool kEnableOtherDetection = true;
// The optional tracker may fill an otherwise uncertain BPM only after it
// clears the cross-corpus no-misleading-output gate at its stricter certainty
// threshold.  The source-separated phase tracker remains the primary path.
// OBS BPM is strictly the freshly recomputed three-second Kick/Bass/Snare
// window.  The broad tracker retains longer state and must never overwrite it.
constexpr bool kEnablePermissiveBeatTrackerFallback = false;
// A second, conservative BTT path needs agreement with the independent phase
// estimate, rather than standalone tracker certainty. Its 0.30 phase floor
// and 2 BPM agreement were calibrated offline across Ballroom, FiloBass, and
// GTZAN before it can reveal a previously withheld BPM.
// Offline BTT probe agreement was insufficiently identical to the live BTT
// state: the live Ballroom replay exposed a double-time display. Keep the
// calibrated path available for diagnostics, but disabled until the live
// source can reproduce zero wrong displays across every corpus.
constexpr bool kEnablePhaseBeatTrackerConsensus = false;
// A high-range-only BTT setting remains diagnostic-only: it independently
// reproduces the same marginal phase regression as the concurrent experiment.
constexpr bool kUseHighTempoPermissiveTracker = false;
// The constrained high-tempo tracker remains available for diagnostics but
// is disabled in live processing: even post-phase scheduling perturbed the
// next buffer's phase state into one wrong Ballroom display.
constexpr bool kEnableHighTempoBeatTrackerFallback = false;
// Keep the matching visual section independently disabled.  This remains false
// even if the detector is later enabled for diagnostics, so a deliberately
// reviewed UI change is required before OTHERS can consume visualizer space.
constexpr bool kEnableOtherRendering = false;
// Preserve the investigated F5/F#5 Keyboard-to-Vocal mirror for replay, but
// do not emit it live: expanded protected full-mix replay shows the broad
// choir profile can expose string, brass, and reed candidates as Vocal.
constexpr bool kEnableMeasuredHighSopranoVocalMirror = true;
constexpr uint32_t kDefaultAnalysisWindowMs = 100;
constexpr std::size_t kDrumCount = 7;
constexpr std::size_t kNoteRowCount = 3;
constexpr std::size_t kFullMixDebugCandidateCount = 24;
constexpr std::size_t kTempoDebugCandidateCount = 5;
// Tempo is a display promise, not merely a running estimate. This floor was
// calibrated against generated percussion (all correct at >=0.626) and real
// FiloBass stems (every false visible estimate <=0.550).
constexpr float kBpmDisplayConfidenceThreshold = 0.60f;
constexpr int kFirstAnalyzedMidi = 21;
constexpr int kLastAnalyzedMidi = 108;
constexpr std::size_t kNoteProbeCount = static_cast<std::size_t>(kLastAnalyzedMidi - kFirstAnalyzedMidi + 1);

enum DrumIndex : std::size_t {
	Kick = 0,
	Snare = 1,
	HiHat = 2,
	Crash = 3,
	Tom = 4,
	Ride = 5,
	Rim = 6,
};

enum DrumDebugRuleFlag : uint64_t {
	DrumDebugGeneratedGmSource = 1ull << 0,
	DrumDebugOneShotSource = 1ull << 1,
	DrumDebugRealTrackSource = 1ull << 2,
	DrumDebugTomKickPrimaryRecovery = 1ull << 3,
	DrumDebugProtectedTomKickPrimaryRecovery = 1ull << 4,
	DrumDebugNarrowTomKickPrimaryRecovery = 1ull << 5,
	DrumDebugGmOrchestraTomRecovery = 1ull << 6,
	DrumDebugSnareCrackTomBleed = 1ull << 7,
	DrumDebugStrongLowKickTomBleed = 1ull << 8,
	DrumDebugSaturatedKickTomBleed = 1ull << 9,
	DrumDebugGmHighTomRecovery = 1ull << 10,
	DrumDebugHighBandKickBodyTomBleed = 1ull << 11,
	DrumDebugMassiveTomBodySnarePrimaryRecovery = 1ull << 12,
	DrumDebugUpperTomSnareActiveBleed = 1ull << 13,
	DrumDebugBrightKickActiveBleed = 1ull << 14,
	DrumDebugUpperTomFromSnareActiveBleed = 1ull << 15,
	DrumDebugDeepKickSnareActiveBleed = 1ull << 16,
	DrumDebugCrashHihatActiveBleed = 1ull << 17,
	DrumDebugHihatCrashActiveBleed = 1ull << 18,
	DrumDebugKickTomActiveBleed = 1ull << 19,
	DrumDebugRimSnareActiveBleed = 1ull << 20,
	DrumDebugHihatRideActiveBleed = 1ull << 21,
	DrumDebugCymbalTomKickActiveBleed = 1ull << 22,
	DrumDebugSnareBodyHihatActiveBleed = 1ull << 23,
	DrumDebugHihatTomActiveBleed = 1ull << 24,
	DrumDebugInitialBrightCrash = 1ull << 25,
	DrumDebugInitialAmbiguousCrash = 1ull << 26,
	DrumDebugRealMixWeakHihatBleed = 1ull << 27,
	DrumDebugStrongTransientCrashRecovery = 1ull << 28,
	DrumDebugHighLocalHihatRecovery = 1ull << 29,
	DrumDebugDenseFullMixHihatRecovery = 1ull << 30,
	DrumDebugTomBodySnareTieRecovery = 1ull << 31,
	DrumDebugStrongCrashRideBleed = 1ull << 32,
	DrumDebugHighCrackSnareRecovery = 1ull << 33,
};

enum class AnalysisInputMode {
	Auto,
	FullMix,
	IsolatedBass,
	IsolatedGuitar,
	IsolatedKeyboard,
	IsolatedVocal,
	IsolatedOther,
};

enum class InstrumentKind {
	Bass,
	Guitar,
	Keyboard,
	Vocal,
	Other,
	Ambiguous,
};

struct AnalysisSettings {
	uint32_t sample_rate = 48000;
	float sensitivity = 1.0f;
	float analysis_interval_seconds = 0.05f;
	float analysis_window_seconds = static_cast<float>(kDefaultAnalysisWindowMs) / 1000.0f;
	uint32_t analysis_window_samples = 0;
	float root_window_seconds = 15.0f;
	AnalysisInputMode input_mode = AnalysisInputMode::Auto;
	// Vocal and Other rows are diagnostic opt-ins. Product frontends leave them
	// disabled so the normal analysis path only tracks drums, bass, keys, and
	// guitar; corpus tests can enable them explicitly.
	bool enable_vocal_detection = false;
	bool enable_other_detection = false;
	// Test/corpus-harness diagnostic only. When set, retain this candidate in
	// the final tempo debug snapshot even when it is not in the score top five.
	int tempo_debug_probe_bpm = 0;
	bool experimental_piano_guitar_filter = false;
	bool native_piano_duplicate_consensus = true;
	// Experimental causal three-second PCM agreement can correct supported
	// half-tempo estimates; keep it opt-in until rolling validation is stable.
	bool experimental_pcm_tempo_correction = false;
	// Conservative native Voice-bleed trial. Kept off until paired integrated
	// corpus checks establish preservation of correct native Voice cells.
	bool experimental_keyboard_voice_suppression = false;
	// Offline corpus-harness diagnostic. When enabled, retain the top chord
	// template and strongest incompatible alternative for keyboard traces.
	bool trace_chord_candidate_evidence = false;
	// Optional Basic Pitch mirror configuration.  These paths are deliberately
	// empty by default: model loading and inference remain outside OBS's audio
	// callback and the feature stays disabled unless the user supplies both
	// local files.
	bool basic_pitch_vocal_fusion_enabled = false;
	std::string basic_pitch_runtime_library;
	std::string basic_pitch_model;
};

// Basic Pitch uses a two-second causal window and is substantially more
// expensive than the native analyzer. Keep the PCM history at the analyzer
// cadence, but submit inference at most four times per second.
constexpr std::size_t basic_pitch_submit_interval_samples(uint32_t sample_rate)
{
	return sample_rate >= 4 ? static_cast<std::size_t>(sample_rate / 4u) : 1u;
}

constexpr bool basic_pitch_submit_due(std::size_t accumulated_samples, uint32_t sample_rate)
{
	return accumulated_samples >= basic_pitch_submit_interval_samples(sample_rate);
}

struct DrumState {
	char label[12] = {};
	float level = 0.0f;
	bool active = false;
};

struct InstrumentState {
	char label[256] = {};
	float confidence = 0.0f;
	// Chord states may retain their selected label while the current evidence is ambiguous.
	bool uncertain = false;
};

struct NoteCell {
	char label[8] = {};
	float level = 0.0f;
	float visual_level = -1.0f;
	int midi = -1;
	bool active = false;
};

struct NoteGrid {
	std::array<NoteCell, 12> cells = {};
	std::array<std::array<NoteCell, 12>, kNoteRowCount> rows = {};
};

struct FullMixDebugCandidate {
	int midi = -1;
	InstrumentKind owner = InstrumentKind::Ambiguous;
	float ownership_confidence = 0.0f;
	float onset_strength = 0.0f;
	float decay_rate = 0.0f;
	float pitch_stability = 0.0f;
	float simultaneous_onset = 0.0f;
	float bass_score = 0.0f;
	float keyboard_score = 0.0f;
	float guitar_score = 0.0f;
	float vocal_score = 0.0f;
	float other_score = 0.0f;
	float spectral_level = 0.0f;
	float pitch_confidence = 0.0f;
	float periodicity = 0.0f;
	float harmonicity = 0.0f;
	float harmonic_fit_error = 0.0f;
	float spectral_centroid = 0.0f;
	float spectral_slope = 0.0f;
	float local_noise_level = 0.0f;
	float lower_octave_ratio = 0.0f;
	// Geometric support across the direct, octave, fifth, and second-octave
	// probes.  This is exported for a source-independent octave audit before it
	// is allowed to alter candidate routing.
	float harmonic_product_score = 0.0f;
	float lower_subharmonic_product_ratio = 0.0f;
	float adjacent_lower_ratio = 0.0f;
	float adjacent_upper_ratio = 0.0f;
	float third_octave_ratio = 0.0f;
	bool vocal_tone_profile_supported = false;
	bool vocal_rejected_for_polyphony = false;
	std::array<float, 5> harmonic_ratios = {};
};

// Corpus-harness diagnostic only. These records describe how display candidates
// were formed after ownership routing; they are not used by analysis or rendering.
constexpr std::size_t kFullMixDisplayProvenanceCount = kNoteProbeCount * 2;
struct FullMixDisplayProvenance {
	int display_midi = -1;
	int source_midi = -1;
	InstrumentKind source_owner = InstrumentKind::Ambiguous;
	float score = 0.0f;
	bool mirrored = false;
};

struct TempoDebugCandidate {
	int bpm = 0;
	float score = 0.0f;
	float adjacent_score = 0.0f;
	float body_score = 0.0f;
	float adjacent_body_score = 0.0f;
	float subdivision_score = 0.0f;
	float adjacent_subdivision_score = 0.0f;
	float phase_score = 0.0f;
	float phase_locked_score = 0.0f;
	float meter_score = 0.0f;
	// Lag-normalized recurrence, retained separately from the summed comb score
	// so dense fast grids cannot appear stronger solely by having more pairs.
	float recurrence_score = 0.0f;
	float kick_recurrence_score = 0.0f;
	float bass_recurrence_score = 0.0f;
	float kick_phase_coverage = 0.0f;
	float bass_phase_coverage = 0.0f;
	float snare_phase_coverage = 0.0f;
	float tonal_phase_coverage = 0.0f;
	// Fraction of a source's recent onset energy captured by this candidate's
	// phase grid. Unlike binary coverage, this distinguishes a grid that merely
	// intersects dense subdivision activity from one that explains its attacks.
	float kick_phase_energy_alignment = 0.0f;
	float bass_phase_energy_alignment = 0.0f;
	// Same-frame kick and bass onset energy. Nearby independent attacks do not
	// count as a shared downbeat.
	float kick_bass_phase_energy_alignment = 0.0f;
	float snare_phase_energy_alignment = 0.0f;
	float tonal_phase_energy_alignment = 0.0f;
	float phase_body_coverage = 0.0f;
	float phase_all_coverage = 0.0f;
	float phase_offset_seconds = 0.0f;
};

struct AnalysisSnapshot {
	uint64_t sequence = 0;
	char source[64] = {};
	float rms = 0.0f;
	float peak = 0.0f;
	float low_energy = 0.0f;
	float mid_energy = 0.0f;
	float high_energy = 0.0f;
	float estimated_bpm = 0.0f;
	float bpm_confidence = 0.0f;
	// The short-horizon estimate from local Kick/Bass/Snare onset crests. It is
	// reported separately so replay tooling can audit it without conflating it
	// with the normal phase tracker or display fallback decision.
	float immediate_source_bpm = 0.0f;
	float immediate_source_bpm_confidence = 0.0f;
	float extended_source_bpm = 0.0f;
	float extended_source_bpm_confidence = 0.0f;
	float permissive_tracker_bpm = 0.0f;
	float permissive_tracker_confidence = 0.0f;
	float high_tempo_tracker_bpm = 0.0f;
	float high_tempo_tracker_confidence = 0.0f;
	float phase_estimated_bpm = 0.0f;
	float phase_bpm_confidence = 0.0f;
	float tempo_debug_event_strength = 0.0f;
	float tempo_debug_body_strength = 0.0f;
	float tempo_debug_subdivision_strength = 0.0f;
	float tempo_debug_kick_strength = 0.0f;
	float tempo_debug_bass_strength = 0.0f;
	float tempo_debug_snare_strength = 0.0f;
	float tempo_debug_tonal_strength = 0.0f;
	std::size_t tempo_debug_candidate_count = 0;
	std::array<TempoDebugCandidate, kTempoDebugCandidateCount> tempo_debug_candidates = {};
	uint64_t dropped_windows = 0;
	uint64_t audio_frames = 0;
	uint64_t analyzed_windows = 0;
	float cpu_percent = -1.0f;
	float ram_mb = -1.0f;
	float battery_percent = -1.0f;
	bool battery_charging = false;
	bool audio_seen = false;
	std::array<DrumState, kDrumCount> drums = {};
	std::array<float, kDrumCount> drum_debug_bands = {};
	std::array<float, kDrumCount> drum_debug_segment_bands = {};
	std::array<float, kDrumCount> drum_debug_shape_scores = {};
	std::array<float, kDrumCount> drum_debug_trigger_scores = {};
	std::array<float, kDrumCount> drum_debug_trigger_thresholds = {};
	std::array<bool, kDrumCount> drum_debug_shape_supported = {};
	float drum_debug_transient_ratio = 0.0f;
	float drum_debug_onset = 0.0f;
	float drum_debug_kick_body = 0.0f;
	float drum_debug_snare_body = 0.0f;
	float drum_debug_snare_crack = 0.0f;
	float drum_debug_tom_body = 0.0f;
	float drum_debug_upper_tom_body = 0.0f;
	int drum_debug_body_shape = -1;
	int drum_debug_cymbal_shape = -1;
	float drum_debug_ride_tail_ratio = 0.0f;
	float drum_debug_cymbal_tail_ratio = 0.0f;
	uint64_t drum_debug_rule_flags = 0;
	bool drum_debug_tonal_suppressed = false;
	bool drum_debug_named_source = false;
	int bass_debug_spectral_midi = -1;
	float bass_debug_spectral_confidence = 0.0f;
	float bass_debug_spectral_score = 0.0f;
	int bass_debug_periodic_midi = -1;
	float bass_debug_periodic_confidence = 0.0f;
	float bass_debug_periodic_score = 0.0f;
	int bass_debug_displayed_midi = -1;
	float bass_debug_displayed_confidence = 0.0f;
	float bass_debug_displayed_score = 0.0f;
	std::size_t full_mix_debug_candidate_count = 0;
	std::array<FullMixDebugCandidate, kFullMixDebugCandidateCount> full_mix_debug_candidates = {};
	std::size_t full_mix_keyboard_display_provenance_count = 0;
	std::array<FullMixDisplayProvenance, kFullMixDisplayProvenanceCount>
		full_mix_keyboard_display_provenance = {};
	std::size_t full_mix_vocal_display_provenance_count = 0;
	std::array<FullMixDisplayProvenance, kFullMixDisplayProvenanceCount>
		full_mix_vocal_display_provenance = {};
	std::size_t full_mix_guitar_display_provenance_count = 0;
	std::array<FullMixDisplayProvenance, kFullMixDisplayProvenanceCount>
		full_mix_guitar_display_provenance = {};
	std::array<bool, kNoteProbeCount> full_mix_guitar_display_active = {};
	InstrumentState root = {};
	char root_candidates[64] = {};
	KeyModeEstimate key_mode = {};
	InstrumentState global_chord = {};
	std::array<float, 12> global_chord_debug_chroma = {};
	NoteGrid ambiguous_notes = {};
	InstrumentState bass = {};
	NoteGrid bass_notes = {};
	InstrumentState guitar = {};
	NoteGrid guitar_notes = {};
	InstrumentState guitar_chord = {};
	InstrumentState guitar_raw_chord = {};
	InstrumentState guitar_smoothed_chord = {};
	NoteGrid guitar_chord_analysis_notes = {};
	NoteGrid guitar_chord_smoothed_notes = {};
	std::array<float, 12> guitar_chord_debug_probe_levels = {};
	std::array<float, 12> guitar_chord_debug_detection_levels = {};
	std::array<float, 12> guitar_chord_debug_melodic_probe_levels = {};
	InstrumentState keyboard = {};
	NoteGrid keyboard_notes = {};
	InstrumentState keyboard_chord = {};
	NoteGrid keyboard_chord_analysis_notes = {};
	NoteGrid keyboard_chord_smoothed_notes = {};
	int keyboard_debug_raw_polyphonic_peak_count = 0;
	int keyboard_debug_strict_tuned_note_count = 0;
	std::array<float, 12> keyboard_debug_probe_levels = {};
	std::array<float, 12> keyboard_debug_detection_levels = {};
	char keyboard_chord_raw_label[256] = {};
	float keyboard_chord_raw_confidence = 0.0f;
	char keyboard_chord_smoothed_label[256] = {};
	float keyboard_chord_smoothed_confidence = 0.0f;
	char keyboard_chord_raw_debug_reason[96] = {};
	char keyboard_chord_smoothed_debug_reason[96] = {};
	char keyboard_chord_debug_reason[96] = {};
	char keyboard_chord_strict_candidate_trace[160] = {};
	char keyboard_chord_recovered_candidate_trace[160] = {};
	char keyboard_chord_smoothed_candidate_trace[160] = {};
	InstrumentState vocal = {};
	NoteGrid vocal_notes = {};
	InstrumentState other = {};
	NoteGrid other_notes = {};
	// Read-only diagnostic of the exact monophonic Other candidate selected before
	// envelope smoothing and octave-display preference.  It is intentionally not
	// consumed by any detection or rendering path.
	int other_debug_pre_envelope_midi = -1;
	float other_debug_pre_envelope_score = 0.0f;
	float other_debug_pre_envelope_raw_level = 0.0f;
	int other_debug_pre_envelope_recovered_midi = -1;
	int other_debug_pre_envelope_recovery_lower_midi = -1;
	float other_debug_pre_envelope_recovery_fundamental_ratio = 0.0f;
	float other_debug_pre_envelope_recovery_octave_ratio = 0.0f;
	float other_debug_pre_envelope_recovery_fifth_ratio = 0.0f;
	float other_debug_pre_envelope_recovery_second_octave_ratio = 0.0f;
	float other_debug_pre_envelope_recovery_upper_major_third_ratio = 0.0f;
	float other_debug_pre_envelope_recovery_upper_fifth_ratio = 0.0f;
	int other_debug_pre_envelope_second_octave_lower_midi = -1;
	float other_debug_pre_envelope_second_octave_fundamental_ratio = 0.0f;
	float other_debug_pre_envelope_second_octave_octave_ratio = 0.0f;
	float other_debug_pre_envelope_second_octave_fifth_ratio = 0.0f;
	int other_debug_raw_candidate_midi = -1;
	float other_debug_raw_candidate_score = 0.0f;
	float other_debug_raw_candidate_level = 0.0f;
	int other_debug_raw_recovered_midi = -1;
	int other_debug_raw_recovery_lower_midi = -1;
	float other_debug_raw_recovery_fundamental_ratio = 0.0f;
	float other_debug_raw_recovery_octave_ratio = 0.0f;
	float other_debug_raw_recovery_fifth_ratio = 0.0f;
	float other_debug_raw_recovery_second_octave_ratio = 0.0f;
	float other_debug_raw_recovery_upper_major_third_ratio = 0.0f;
	float other_debug_raw_recovery_upper_fifth_ratio = 0.0f;
	int other_debug_raw_second_octave_lower_midi = -1;
	float other_debug_raw_second_octave_fundamental_ratio = 0.0f;
	float other_debug_raw_second_octave_octave_ratio = 0.0f;
	float other_debug_raw_second_octave_fifth_ratio = 0.0f;
	InstrumentState other_chord = {};
};

struct NoteTrackingState {
	int consecutive_hits = 0;
	int consecutive_misses = 0;
	float envelope = 0.0f;
	float display_scale = 1.0f;
	bool confirmed = false;
};

struct ChordTrackingState {
	char displayed_label[256] = {};
	float displayed_confidence = 0.0f;
	bool displayed_uncertain = false;
	char pending_label[256] = {};
	float pending_confidence = 0.0f;
	int pending_frames = 0;
	char pending_extension_label[256] = {};
	float pending_extension_confidence = 0.0f;
	int pending_extension_frames = 0;
	float missing_seconds = 0.0f;
	float silence_seconds = 0.0f;
};

std::size_t resolve_analysis_window_samples(const AnalysisSettings &settings);

class AnalysisEngine {
public:
	AnalysisEngine();
	~AnalysisEngine();

	void configure(uint32_t sample_rate);
	void reset();
	// Capture frontends call this when they intentionally skip analysis hops.
	// It invalidates only the experimental PCM evidence, not native detections.
	void invalidate_pcm_tempo_history();
	// Skipped audio breaks both tempo and model input continuity. Preserve
	// native instrument/note tracking while discarding retained input/results.
	void invalidate_audio_history();
	AnalysisSnapshot analyze(const float *samples, std::size_t count, const AnalysisSettings &settings,
				  const char *source_name, uint64_t dropped_windows);

private:
	void reset_tempo_state();
	// Test harnesses can capture bounded onset histories without adding live I/O.
	friend struct SourceTempoDiagnostics;
	routing::DuplicateConsensus<kNoteProbeCount * 2> routing_duplicate_consensus_;
	timbre::CepstralExtractor routing_cepstra_;
	struct Probe {
		int midi = 0;
		float freq = 0.0f;
		float coeff = 0.0f;
	};

	struct RootVote {
		std::array<float, 12> scores = {};
		bool valid = false;
	};

	struct TuningProbeResult {
		bool matched = false;
		float best_level = 0.0f;
		float center_level = 0.0f;
		float cents = 0.0f;
	};

	static constexpr std::size_t kMaxRootVotes = 1500;
	static constexpr std::size_t kMaxTempoEvents = 96;
	static constexpr std::size_t kMaxTempoFluxFrames = 360;
	static constexpr int kMinTempoBpm = 50;
	static constexpr int kMaxTempoBpm = 220;
	static constexpr std::size_t kTempoBpmCount =
		static_cast<std::size_t>(kMaxTempoBpm - kMinTempoBpm + 1);
	static constexpr std::size_t kTuningProbeCount = 5;

	std::array<float, kAnalysisWindow> window_ = {};
	std::array<Probe, kNoteProbeCount> note_probes_ = {};
	std::array<std::array<Probe, kTuningProbeCount>, kNoteProbeCount> tuning_probes_ = {};
	std::array<Probe, 15> drum_probes_ = {};
	uint32_t sample_rate_ = 0;
	pcm_tempo::History pcm_tempo_history_;
	pcm_tempo::SpectralCache pcm_spectral_cache_;
	pcm_tempo::BandTempos pcm_spectral_tempos_ = {};
	std::vector<float> pcm_tempo_slice_;
	uint64_t pcm_tempo_dropped_windows_ = 0;
	float previous_rms_ = 0.0f;
	std::array<float, 3> previous_tempo_band_levels_ = {};
	std::array<float, 3> tempo_band_average_ = {};
	std::array<float, 12> previous_tempo_chroma_ = {};
	std::array<float, 12> previous_tempo_bass_chroma_ = {};
	std::array<float, kDrumCount> drum_average_ = {};
	std::array<float, kDrumCount> drum_level_ = {};
	std::array<float, kDrumCount> drum_context_ = {};
	std::array<RootVote, kMaxRootVotes> root_votes_ = {};
	std::array<float, 12> root_sum_ = {};
	std::array<float, kMaxTempoEvents> tempo_events_ = {};
	std::array<float, kMaxTempoEvents> tempo_event_strengths_ = {};
	std::array<float, kMaxTempoEvents> tempo_event_body_strengths_ = {};
	std::array<float, kMaxTempoEvents> tempo_event_low_body_strengths_ = {};
	std::array<float, kMaxTempoEvents> tempo_event_mid_body_strengths_ = {};
	std::array<float, kMaxTempoEvents> tempo_event_subdivision_strengths_ = {};
	std::array<float, kMaxTempoFluxFrames> tempo_flux_ = {};
	std::array<float, kMaxTempoFluxFrames> tempo_body_flux_ = {};
	std::array<float, kMaxTempoFluxFrames> tempo_low_body_flux_ = {};
	std::array<float, kMaxTempoFluxFrames> tempo_mid_body_flux_ = {};
	std::array<float, kMaxTempoFluxFrames> tempo_subdivision_flux_ = {};
	// Source-separated onset histories remain independent until beat-phase
	// scoring.  This prevents a steady cymbal or piano texture from pretending
	// to be the kick/bass pulse of a different tempo.
	std::array<float, kMaxTempoFluxFrames> tempo_kick_flux_ = {};
	std::array<float, kMaxTempoFluxFrames> tempo_bass_flux_ = {};
	std::array<float, kMaxTempoFluxFrames> tempo_snare_flux_ = {};
	std::array<float, kMaxTempoFluxFrames> tempo_tonal_flux_ = {};
	int tracked_bass_midi_ = -1;
	int pending_bass_midi_ = -1;
	int pending_bass_hits_ = 0;
	int tracked_bass_misses_ = 0;
	float tracked_bass_confidence_ = 0.0f;
	float tracked_bass_score_ = 0.0f;
	int tracked_vocal_midi_ = -1;
	int pending_vocal_midi_ = -1;
	int pending_vocal_hits_ = 0;
	int tracked_vocal_misses_ = 0;
	float tracked_vocal_score_ = 0.0f;
	std::array<NoteTrackingState, kNoteProbeCount> bass_note_tracking_ = {};
	std::array<NoteTrackingState, kNoteProbeCount> guitar_note_tracking_ = {};
	std::array<NoteTrackingState, kNoteProbeCount> keyboard_note_tracking_ = {};
	std::array<NoteTrackingState, kNoteProbeCount> vocal_note_tracking_ = {};
	std::array<NoteTrackingState, kNoteProbeCount> other_note_tracking_ = {};
	std::array<NoteTrackingState, kNoteProbeCount> full_mix_note_tracking_ = {};
	std::array<NoteTrackingState, kNoteProbeCount> full_mix_other_ownership_tracking_ = {};
	std::array<float, kNoteProbeCount> previous_full_mix_note_levels_ = {};
	std::array<NoteTrackingState, kNoteProbeCount> guitar_chord_note_tracking_ = {};
	std::array<NoteTrackingState, kNoteProbeCount> keyboard_chord_note_tracking_ = {};
	std::array<NoteTrackingState, kNoteProbeCount> other_chord_note_tracking_ = {};
	ChordTrackingState guitar_chord_tracking_ = {};
	ChordTrackingState keyboard_chord_tracking_ = {};
	ChordTrackingState other_chord_tracking_ = {};
	ChordTrackingState global_chord_tracking_ = {};
	std::size_t root_vote_pos_ = 0;
	std::size_t root_vote_count_ = 0;
	std::size_t root_vote_target_ = 0;
	std::size_t tempo_event_pos_ = 0;
	std::size_t tempo_event_count_ = 0;
	std::size_t tempo_flux_pos_ = 0;
	std::size_t tempo_flux_count_ = 0;
	int locked_root_ = -1;
	int provisional_root_ = -1;
	int provisional_root_hits_ = 0;
	float silence_seconds_ = 0.0f;
	float tempo_clock_seconds_ = 0.0f;
	float tempo_silence_seconds_ = 0.0f;
	float last_tempo_event_seconds_ = -10.0f;
	float previous_tempo_flux_level_ = 0.0f;
	std::array<float, 4> previous_tempo_source_levels_ = {};
	float estimated_bpm_ = 0.0f;
	float bpm_confidence_ = 0.0f;
	float tempo_phase_offset_seconds_ = 0.0f;
	float tempo_phase_confidence_ = 0.0f;
	float pending_tempo_bpm_ = 0.0f;
	float pending_tempo_confidence_ = 0.0f;
	float pending_tempo_seconds_ = 0.0f;
	BpmDisplayStability bpm_display_stability_;
	AudioActivityGate audio_activity_gate_;
	KeyModeTracker key_mode_tracker_;
	::Opaque_BTT_Struct *permissive_beat_tracker_ = nullptr;
	::Opaque_BTT_Struct *high_tempo_beat_tracker_ = nullptr;
	std::size_t analysis_window_samples_ = 0;
	AnalysisInputMode active_input_mode_ = AnalysisInputMode::Auto;
	bool has_active_input_mode_ = false;
	char active_source_[64] = {};
#if defined(MAO_ENABLE_BASIC_PITCH)
	std::unique_ptr<BasicPitchOnnxWorker> basic_pitch_worker_;
	std::unique_ptr<BasicPitchPcmHistory> basic_pitch_pcm_history_;
	BasicPitchCausalNotes basic_pitch_notes_ = {};
	std::string basic_pitch_runtime_library_;
	std::string basic_pitch_model_;
	bool basic_pitch_notes_ready_ = false;
	std::size_t basic_pitch_unsubmitted_samples_ = 0;
	BasicPitchResultTiming basic_pitch_result_timing_;
	uint64_t basic_pitch_source_samples_ = 0;
	std::optional<double> basic_pitch_notes_age_ms_;
	uint64_t basic_pitch_notes_sequence_ = 0;
#if defined(MAO_TEST_BASIC_PITCH_REPLAY)
	AnalysisSnapshot basic_pitch_before_octave_recovery_;
#endif
	// Retained until the corresponding Voice envelope fully releases. A model
	// mirror must never serve as native confirmation for octave recovery.
	std::array<bool, kNoteProbeCount> basic_pitch_vocal_model_influenced_ = {};
	bool restore_basic_pitch_vocal_octaves(AnalysisSnapshot &snapshot,
		const FullMixDebugCandidate *parents, std::size_t parent_count, uint64_t clock_ms);
	bool mirror_basic_pitch_low_guitar_notes(AnalysisSnapshot &snapshot,
		const FullMixDebugCandidate *candidates, std::size_t candidate_count, uint64_t clock_ms,
		bool other_row_disabled = false);

	void reset_basic_pitch_vocal_context();
	bool refresh_basic_pitch_result_age(uint64_t sequence, uint64_t clock_ms);
	void update_basic_pitch_vocal_fusion(const float *samples, std::size_t count,
					     const AnalysisSettings &settings);
#endif
	void rebuild_plans(uint32_t sample_rate);
	void rebuild_permissive_beat_tracker();
	void clear_permissive_beat_tracker();
	void rebuild_window(std::size_t window_samples);
	void reset_note_envelopes();
	void reset_analysis_state();
	void update_tempo(float event_strength, float event_body_strength, float event_low_body_strength,
			  float event_mid_body_strength, float event_subdivision_strength,
			  float flux_strength, float flux_body_strength, float flux_low_body_strength,
			  float flux_mid_body_strength, float flux_subdivision_strength,
			  float kick_flux_strength, float bass_flux_strength, float snare_flux_strength,
			  float tonal_flux_strength,
			  float event_time_offset_seconds, float interval_seconds, float rms,
			  int tempo_debug_probe_bpm,
			  AnalysisSnapshot &snapshot);
	struct SourceBpmEstimate {
		float bpm = 0.0f;
		float confidence = 0.0f;
		float score = 0.0f;
		float runner_up_score = 0.0f;
		std::size_t peak_count = 0;
	};
	SourceBpmEstimate estimate_source_bpm(float interval_seconds, float window_seconds) const;
	float estimate_three_second_source_bpm(float interval_seconds) const;
	float goertzel_power(const float *samples, std::size_t count, float mean, const Probe &probe) const;
	float goertzel_power_at_frequency(const float *samples, std::size_t count, float mean, float freq) const;
	TuningProbeResult chromatic_tuning_probe(const float *samples, std::size_t count, float mean, int midi,
						 float tolerance_cents, bool allow_ratio_rescue) const;
	bool chromatic_tuning_match(const float *samples, std::size_t count, float mean, int midi,
				    float tolerance_cents, bool allow_ratio_rescue) const;
	bool tracked_note_active(AnalysisInputMode input_mode, int midi) const;
	void reset_root_window();
	void add_root_vote(const RootVote &vote);
	InstrumentState track_root(const std::array<float, kNoteProbeCount> &powers, float rms,
				   const AnalysisSettings &settings, char *root_candidates,
				   std::size_t root_candidates_size, const NoteGrid &bass_notes,
				   const InstrumentState &global_chord,
				   const InstrumentState &keyboard_chord, const InstrumentState &guitar_chord,
				   const InstrumentState &other_chord);
};

} // namespace mao
