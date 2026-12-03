#pragma once
#include "analyzer.hpp"

namespace mao {

// Matches the broad, label-independent prefilter in the candidate replay.
inline bool basic_pitch_low_guitar_native_supported(const FullMixDebugCandidate &c,
	bool other_row_disabled = false)
{
	// Disabling Other leaves its strong native score in an Ambiguous bucket.
	// Recognize that hidden Other context without admitting arbitrary ambiguity.
	const bool supported_owner = c.owner == InstrumentKind::Other ||
		(other_row_disabled && c.owner == InstrumentKind::Ambiguous && c.other_score >= .80f);
	return c.midi >= 40 && c.midi <= 46 && supported_owner &&
	       c.ownership_confidence >= .80f && c.guitar_score >= .05f && c.guitar_score <= .24f &&
	       c.keyboard_score <= .08f && c.vocal_score <= .08f &&
	       c.spectral_level >= .08f && c.spectral_level <= .20f &&
	       c.pitch_confidence >= .02f && c.pitch_confidence <= .07f &&
	       c.periodicity >= .28f && c.periodicity <= .43f &&
	       c.harmonic_fit_error >= 1.3f && c.harmonic_fit_error <= 2.9f;
}

// Guarded optional display mirror. Callers preserve existing cells and labels.
// The global pitch tracker must supply native confirmation independently of
// model fusion. Basic Pitch supplies pitch confidence, not an instrument label.
inline bool basic_pitch_low_guitar_mirror_supported(const FullMixDebugCandidate &c,
	float model_confidence, double model_age_ms, bool native_confirmed, float native_level,
	bool other_row_disabled = false)
{
	return native_confirmed && native_level >= .015f && native_level <= 1.0f &&
	       model_confidence >= .85f && model_confidence <= 1.0f &&
	       model_age_ms >= 0 && model_age_ms <= 500 &&
	       basic_pitch_low_guitar_native_supported(c, other_row_disabled);
}

} // namespace mao
