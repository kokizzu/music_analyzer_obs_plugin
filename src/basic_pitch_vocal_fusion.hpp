#pragma once

#include "analyzer.hpp"

namespace mao {

// Native octave evidence shared by the causal replay and live restoration.
// Pitch evidence alone cannot establish Vocal ownership. The displayed upper
// note must also have a current native voiced profile and physical lower-pitch
// support. Callers additionally check the upper display and lower absence.
inline bool basic_pitch_vocal_lower_octave_supported(const FullMixDebugCandidate &parent,
						    float lower_confidence, float upper_confidence,
						    double model_age_ms)
{
	const int lower = parent.midi - 12;
	return lower >= 50 && lower <= 84 &&
	       model_age_ms >= 0 && model_age_ms <= 500 &&
	       lower_confidence >= .80f && upper_confidence <= .50f &&
	       !parent.vocal_rejected_for_polyphony && parent.vocal_tone_profile_supported &&
	       parent.vocal_score >= .70f && parent.pitch_confidence >= .80f &&
	       parent.periodicity >= .70f && parent.harmonic_fit_error <= .12f &&
	       parent.lower_subharmonic_product_ratio >= 1.2f;
}

// Preservation policy; live callers also require confidence >= .85 and an
// envelope that has never been influenced by the model during this note.
// A model-backed octave alias may preserve an already-confirmed lower Vocal
// cell. It cannot admit a new note or revive an inaudible analytical envelope.
inline bool basic_pitch_confirmed_vocal_lower_octave_supported(
	const FullMixDebugCandidate &parent, float lower_confidence, float upper_confidence,
	double model_age_ms, bool lower_confirmed, float lower_visible_level)
{
	return lower_confirmed && lower_visible_level >= .015f &&
	       basic_pitch_vocal_lower_octave_supported(parent, lower_confidence,
							upper_confidence, model_age_ms);
}

// This predicate is deliberately independent of model loading and threading.
// The offline replay validates it as a potential Vocal display mirror only
// when both analyzers name the same MIDI and native timbre analysis reports a
// vocal profile. Basic Pitch supplies pitch evidence only; it cannot by itself
// distinguish a sustained instrument from a singer. The native ownership is
// preserved; the live worker uses this only to add a mirrored Vocal display
// candidate.
constexpr float kBasicPitchVocalFusionMinConfidence = 0.80f;
// Keep a small binary-float margin below the measured six-decimal boundary.
// This admits the intended CSD candidate (printed as 0.181744) without
// creating a rounded-boundary discrepancy between the audit and the runtime.
constexpr float kBasicPitchVocalFusionMinKeyboardScore = 0.1817f;
// The reciprocal Keyboard-owned branch is independently reproduced by CSD
// and ESMUC. Keep the same small margin below the six-decimal replay boundary
// (0.205994) so binary-float rounding cannot disagree with the audit.
constexpr float kBasicPitchVocalFusionMinGuitarScore = 0.2059f;
// A very high-confidence model note may recover a narrow Vocal display mirror
// from the residual Other bucket. Keep this above the observed sustained piano
// control range and require decisive native Other ownership.
constexpr float kBasicPitchVocalFusionOtherMinConfidence = 0.87f;
constexpr float kBasicPitchVocalFusionOtherMinScore = 0.75f;

inline bool basic_pitch_strong_native_vocal_body(const FullMixDebugCandidate &native)
{
	const float second = native.harmonic_ratios[1];
	const float third = native.harmonic_ratios[2];
	return native.spectral_level >= 0.85f &&
	       native.pitch_confidence >= 0.80f &&
	       native.periodicity >= 0.75f &&
	       native.harmonic_fit_error <= 0.16f &&
	       native.local_noise_level <= 0.25f &&
	       native.spectral_centroid <= 0.32f &&
	       second >= 0.30f && second <= 0.80f &&
	       third >= 0.12f && third <= 0.60f;
}

inline bool basic_pitch_vocal_fusion_supported(const FullMixDebugCandidate &native,
						       float basic_pitch_confidence)
{
	if (basic_pitch_confidence < kBasicPitchVocalFusionMinConfidence)
		return false;
	if (!native.vocal_tone_profile_supported)
		return false;
	if ((native.owner == InstrumentKind::Guitar || native.owner == InstrumentKind::Keyboard) &&
	    native.vocal_score < 0.30f && !basic_pitch_strong_native_vocal_body(native))
		return false;
	return (native.owner == InstrumentKind::Guitar &&
		native.keyboard_score >= kBasicPitchVocalFusionMinKeyboardScore) ||
	       (native.owner == InstrumentKind::Keyboard &&
		native.guitar_score >= kBasicPitchVocalFusionMinGuitarScore) ||
	       (native.owner == InstrumentKind::Other &&
		basic_pitch_confidence >= kBasicPitchVocalFusionOtherMinConfidence &&
		native.other_score >= kBasicPitchVocalFusionOtherMinScore);
}

} // namespace mao
