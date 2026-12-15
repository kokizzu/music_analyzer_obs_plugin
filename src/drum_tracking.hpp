#pragma once

#include <algorithm>

namespace music_analyzer {

constexpr float kLiveDrumHoldFloor = 0.34f;
constexpr float kLiveDrumHoldThresholdScale = 0.90f;
constexpr float kLiveDrumHoldDecay = 0.84f;
constexpr float kLiveDrumContextFloor = 0.34f;
constexpr float kLiveDrumContextDecay = 0.88f;

inline float update_live_drum_context(float previous_context, float current_level, bool audio_active)
{
    if (!audio_active)
        return previous_context * 0.50f;
    return std::max(std::clamp(current_level, 0.0f, 1.0f),
                    std::clamp(previous_context, 0.0f, 1.0f) * kLiveDrumContextDecay);
}

inline float preserved_live_drum_cap(float previous_context, float current_level, float cap,
                                     bool full_mix, bool one_shot_source)
{
    if (!full_mix || one_shot_source || previous_context < kLiveDrumContextFloor ||
        current_level < kLiveDrumContextFloor)
        return cap;

    // The frame still has independent evidence for this class. Keep enough of
    // its recent level to prevent primary-kit arbitration from hiding a real
    // concurrent hit, while never increasing the current pre-cap level.
    const float contextual_floor =
        std::min(std::clamp(current_level, 0.0f, 1.0f),
                 std::clamp(previous_context, 0.0f, 1.0f) * kLiveDrumContextDecay);
    return std::max(cap, contextual_floor);
}

inline bool should_hold_live_drum_level(bool one_shot_source,
                                        float previous_level,
                                        float score,
                                        float threshold,
                                        bool shape_supported,
                                        bool event_evidence,
                                        bool kick_gate)
{
    return !one_shot_source && previous_level >= kLiveDrumHoldFloor && shape_supported &&
        event_evidence && kick_gate && score <= threshold &&
        score > threshold * kLiveDrumHoldThresholdScale;
}

inline bool should_suppress_generic_tonal_drum_bleed(bool full_mix,
                                                       bool named_drum_source,
                                                       bool tonal_soft_drum_suppressed)
{
    // The tonal guard already means there is no corroborated transient. Do not
    // let the relaxed generic cymbal/tom paths turn that pitched window into a
    // visible drum event; source-labelled drum tracks retain their calibration.
    return full_mix && !named_drum_source && tonal_soft_drum_suppressed;
}

inline bool should_suppress_full_mix_low_band_weak_rim_bleed(bool full_mix,
                                                             float rim_level,
                                                             float rim_band)
{
	return full_mix && rim_level > 0.30f && rim_level <= 0.72f &&
		rim_band <= 30.28f;
}

inline bool should_suppress_generic_cymbal_cluster_bleed(bool full_mix,
                                                          bool named_drum_source,
                                                          float hihat_level,
                                                          float crash_level,
                                                          float ride_level,
                                                          float strongest_cymbal_band)
{
    // A generic source should not light every cymbal row when the raw cymbal
    // probes are effectively empty. A real named kit and a single supported
    // cymbal articulation remain on their existing paths.
    return full_mix && !named_drum_source && hihat_level > 0.30f && crash_level > 0.30f &&
        ride_level > 0.30f && strongest_cymbal_band < 0.12f;
}

inline bool should_suppress_generic_unsupported_drum_bleed(bool full_mix,
                                                           bool named_drum_source,
                                                           bool shape_supported,
                                                           float level,
                                                           float score,
                                                           float threshold)
{
    // Final recovery paths can leave a generic row above the display floor even
    // when its class-specific shape never crossed the calibrated trigger.
    return full_mix && !named_drum_source && !shape_supported && level > 0.30f &&
        score < threshold;
}

inline bool should_suppress_generic_low_band_pitched_kick_bleed(
    bool full_mix,
    bool named_drum_source,
    bool pitched_content,
    bool drum_transient,
    bool kick_shape_supported,
    bool non_kick_shape_supported,
    float level,
    float low_energy,
    float mid_energy,
    float high_energy,
    float kick_click_peak,
    float kick_body)
{
    // A generic mix can make a sustained pitched low note look like a kick
    // when its body dominates the window but there is no click or corroborated
    // non-kick drum shape. Keep named kits and supported compound hits intact.
    return full_mix && !named_drum_source && pitched_content && !drum_transient &&
        kick_shape_supported &&
        !non_kick_shape_supported && level > 0.30f && low_energy >= 0.80f &&
        mid_energy <= 0.16f && high_energy <= 0.10f && kick_body > 1.0e-6f &&
        kick_click_peak < kick_body * 0.16f;
}

inline bool should_suppress_source_hinted_vocal_drum_bleed(bool full_mix,
                                                           bool named_drum_source,
                                                           bool vocal_source_hint,
                                                           float level)
{
    // A source explicitly identified as a vocal track is not a drum mix. Its
    // unlabelled drum-shaped energy is usually breath, consonant attack, or
    // room bleed; a named drum source remains eligible for kit detection.
    return full_mix && vocal_source_hint && !named_drum_source && level > 0.30f;
}

inline bool should_suppress_generic_high_confidence_vocal_drum_bleed(
	bool full_mix,
	bool named_drum_source,
    float vocal_confidence,
    bool drum_transient,
    float drum_transient_ratio,
    float level)
{
    // A generic full mix can report a confident vocal while the broad drum
    // probes follow its consonant or harmonic attack. Without an independent
    // transient, keep that energy out of the kit rows; transient-backed hits
    // and named drum sources retain the normal detector path.
	return full_mix && !named_drum_source && vocal_confidence >= 0.90f && !drum_transient &&
		drum_transient_ratio <= 1.10f && level > 0.30f;
}

inline bool should_suppress_generic_voiced_drum_bleed(
	bool full_mix,
	bool named_drum_source,
	bool voiced_profile,
	bool drum_transient,
	float drum_transient_ratio,
	float level)
{
	return full_mix && !named_drum_source && voiced_profile && !drum_transient &&
		drum_transient_ratio <= 1.25f && level > 0.30f;
}

inline bool should_suppress_generic_tonal_non_kick_drum_bleed(
    bool full_mix,
    bool named_drum_source,
    bool tonal_suppressed,
    bool drum_transient,
    bool drum_shape_supported,
    float level,
    float drum_transient_ratio = 0.0f)
{
    // A pitched generic mix can satisfy the broad Snare/Rim/cymbal score without
    // carrying a corroborated transient. Keep the low-end Kick path independent:
    // a soft kick can still be useful for BPM and downbeat detection. A shape
    // flag alone is not enough evidence: vocal harmonics can satisfy it too.
    // Preserve a supported shape when its crest is still in the soft-drum band;
    // only the lower-crest tonal tail is treated as harmonic bleed.
    const bool low_crest_tonal_bleed = !drum_shape_supported ||
        drum_transient_ratio <= 0.0f || drum_transient_ratio < 1.25f;
    return full_mix && !named_drum_source && tonal_suppressed && !drum_transient &&
        low_crest_tonal_bleed && level > 0.30f;
}

inline bool should_suppress_generic_pitched_empty_drum_band_bleed(
    bool full_mix,
    bool named_drum_source,
    bool pitched_content,
    bool shape_supported,
    float level,
    float band,
    float segment_band,
    float low_energy,
    float mid_energy,
    float high_energy)
{
    // A global onset can promote a class whose own analysis band is empty. In
    // pitched material this is a classifier bleed, not a weak drum hit; keep
    // the guard below the measured-band floor so genuine hits are unaffected.
    return full_mix && !named_drum_source && pitched_content && shape_supported &&
        level > 0.30f && band <= 0.03f && segment_band <= 0.35f && low_energy <= 0.35f &&
        mid_energy + high_energy >= 0.45f;
}

inline bool should_suppress_generic_monophonic_pitched_drum_bleed(
    bool full_mix,
    bool named_drum_source,
    int pitched_note_count,
    float strongest_note_level,
    float drum_transient_ratio,
    float onset,
    float low_energy,
    float mid_energy,
    float high_energy)
{
    // A single tuned source can satisfy the relaxed mixed-drum crest gate even
    // though its harmonic attack is not a real kit event. Keep this guard
    // narrow: named kits, polyphonic mixes, and sharper/larger transients stay
    // on the normal drum path.
    const bool mid_dominant_tone = mid_energy >= 0.45f && low_energy <= 0.25f &&
        high_energy <= 0.28f;
    const bool low_dominant_tone = low_energy >= 0.50f && mid_energy <= 0.42f &&
        high_energy <= 0.15f;
    return full_mix && !named_drum_source && pitched_note_count == 1 &&
        strongest_note_level >= 0.18f && drum_transient_ratio < 1.85f && onset <= 2.10f &&
        (mid_dominant_tone || low_dominant_tone);
}

inline float decayed_live_drum_level(float previous_level, float candidate_level)
{
	return std::max(candidate_level, previous_level * kLiveDrumHoldDecay);
}

} // namespace music_analyzer
