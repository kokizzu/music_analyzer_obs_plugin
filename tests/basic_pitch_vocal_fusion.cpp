#include "basic_pitch_vocal_fusion.hpp"
#include "basic_pitch_low_guitar_fusion.hpp"

#include <cstdio>
#include <limits>

int main()
{
	int failures = 0;
	int octave_checks = 0;
	int low_guitar_checks = 0;
	mao::FullMixDebugCandidate low;
	low.midi = 43;
	low.owner = mao::InstrumentKind::Other;
	low.ownership_confidence = .865501f;
	low.guitar_score = .1345f;
	low.spectral_level = .12594f;
	low.pitch_confidence = .0410668f;
	low.periodicity = .360672f;
	low.harmonic_fit_error = 1.46372f;
	auto low_guitar = [&](const mao::FullMixDebugCandidate &c, bool expected,
		float confidence = .85f, double age = 100, bool confirmed = true, float level = .101466f) {
		++low_guitar_checks;
		if (mao::basic_pitch_low_guitar_mirror_supported(c, confidence, age, confirmed, level) != expected) {
			std::fprintf(stderr, "low Guitar mirror gate failed case %d\n", low_guitar_checks);
			++failures;
		}
	};
	low_guitar(low, true);
	low_guitar(low, true, .85f, 500);
	low_guitar(low, false, .8499f);
	low_guitar(low, false, .85f, 501);
	low_guitar(low, false, .85f, -1);
	low_guitar(low, false, .85f, 100, false);
	low_guitar(low, true, .85f, 100, true, .015f);
	low_guitar(low, false, .85f, 100, true, .0149f);
	low_guitar(low, false, std::numeric_limits<float>::quiet_NaN());
	low_guitar(low, false, .85f, std::numeric_limits<double>::quiet_NaN());
	low_guitar(low, false, .85f, 100, true, std::numeric_limits<float>::quiet_NaN());
	low_guitar(low, false, std::numeric_limits<float>::infinity());
	low_guitar(low, false, 1.01f);
	low_guitar(low, false, .85f, 100, true, std::numeric_limits<float>::infinity());
	low_guitar(low, true, 1.0f, 0);
	auto hidden_other = low;
	hidden_other.owner = mao::InstrumentKind::Ambiguous;
	hidden_other.other_score = .864513f;
	low_guitar(hidden_other, false);
	++low_guitar_checks;
	if (!mao::basic_pitch_low_guitar_mirror_supported(hidden_other, .9f, 100, true, .1f, true)) ++failures;
	hidden_other.other_score = .799f;
	++low_guitar_checks;
	if (mao::basic_pitch_low_guitar_mirror_supported(hidden_other, .9f, 100, true, .1f, true)) ++failures;
	for (int field = 0; field < 12; ++field) {
		auto changed = low;
		switch (field) {
		case 0: changed.midi = 39; break;
		case 1: changed.midi = 47; break;
		case 2: changed.owner = mao::InstrumentKind::Keyboard; break;
		case 3: changed.guitar_score = .049f; break;
		case 4: changed.guitar_score = .241f; break;
		case 5: changed.keyboard_score = .081f; break;
		case 6: changed.vocal_score = .081f; break;
		case 7: changed.spectral_level = .201f; break;
		case 8: changed.pitch_confidence = .071f; break;
		case 9: changed.periodicity = .44f; break;
		case 10: changed.harmonic_fit_error = 1.299f; break;
		case 11: changed.harmonic_fit_error = 2.901f; break;
		}
		low_guitar(changed, false);
	}
	mao::FullMixDebugCandidate parent;
	parent.midi = 63;
	parent.vocal_tone_profile_supported = true;
	parent.vocal_score = .70f;
	parent.pitch_confidence = .80f;
	parent.periodicity = .70f;
	parent.harmonic_fit_error = .12f;
	parent.lower_subharmonic_product_ratio = 1.2f;
	auto octave = [&](const mao::FullMixDebugCandidate &p, float lower, float upper,
			  double age, bool expected) {
		++octave_checks;
		if (mao::basic_pitch_vocal_lower_octave_supported(p, lower, upper, age) != expected) {
			std::fprintf(stderr, "lower Vocal octave gate failed case %d\n", octave_checks);
			++failures;
		}
	};
	octave(parent, .80f, .50f, 500, true);
	octave(parent, .80f, .50f, 501, false);
	octave(parent, .80f, .50f, -1, false);
	octave(parent, .799f, .50f, 100, false);
	octave(parent, .80f, .501f, 100, false);
	for (int field = 0; field < 8; ++field) {
		auto changed = parent;
		switch (field) {
		case 0: changed.vocal_tone_profile_supported = false; break;
		case 1: changed.vocal_rejected_for_polyphony = true; break;
		case 2: changed.vocal_score = .699f; break;
		case 3: changed.pitch_confidence = .799f; break;
		case 4: changed.periodicity = .699f; break;
		case 5: changed.harmonic_fit_error = .121f; break;
		case 6: changed.lower_subharmonic_product_ratio = 1.199f; break;
		case 7: changed.midi = 61; break;
		}
		octave(changed, .80f, .50f, 100, false);
	}
	parent.midi = 96;
	octave(parent, .80f, .50f, 100, true);
	parent.midi = 97;
	octave(parent, .80f, .50f, 100, false);
	parent.midi = 63;
	octave(parent, std::numeric_limits<float>::quiet_NaN(), .50f, 100, false);
	octave(parent, .80f, std::numeric_limits<float>::quiet_NaN(), 100, false);
	octave(parent, .80f, .50f, std::numeric_limits<double>::quiet_NaN(), false);
	int confirmed_checks = 0;
	auto confirmed = [&](bool prior_confirmation, float visible_level, double age, bool expected) {
		++confirmed_checks;
		if (mao::basic_pitch_confirmed_vocal_lower_octave_supported(
			parent, .865671f, 0.0f, age, prior_confirmation, visible_level) != expected) {
			std::fprintf(stderr, "confirmed lower Vocal gate failed case %d\n", confirmed_checks);
			++failures;
		}
	};
	// Confirmed D#3 dropout has an analytical visible level of 0.461538 * 0.3.
	confirmed(true, .461538f * .3f, 100, true);
	confirmed(false, .461538f * .3f, 100, false);
	confirmed(true, 0.0f, 100, false);
	confirmed(true, .015f, 100, true);
	confirmed(true, .0149f, 100, false);
	confirmed(true, .461538f * .3f, 501, false);
	confirmed(true, std::numeric_limits<float>::quiet_NaN(), 100, false);
	mao::FullMixDebugCandidate candidate;
	candidate.owner = mao::InstrumentKind::Guitar;
	candidate.keyboard_score = mao::kBasicPitchVocalFusionMinKeyboardScore;
	if (mao::basic_pitch_vocal_fusion_supported(candidate,
					 mao::kBasicPitchVocalFusionMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: accepted instrumental guitar pitch\n");
		++failures;
	}
	candidate.vocal_tone_profile_supported = true;
	candidate.midi = 62;
	candidate.spectral_level = 1.0f;
	candidate.pitch_confidence = 0.93f;
	candidate.periodicity = 0.88f;
	candidate.harmonic_fit_error = 0.05f;
	candidate.spectral_centroid = 0.16f;
	candidate.local_noise_level = 0.07f;
	candidate.harmonic_ratios = {1.0f, 0.50f, 0.18f, 0.06f, 0.012f};
	if (!mao::basic_pitch_vocal_fusion_supported(candidate,
						 mao::kBasicPitchVocalFusionMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: rejected audited boundary\n");
		++failures;
	}
	candidate.keyboard_score = mao::kBasicPitchVocalFusionMinKeyboardScore - 0.0001f;
	if (mao::basic_pitch_vocal_fusion_supported(candidate,
						mao::kBasicPitchVocalFusionMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: accepted below keyboard boundary\n");
		++failures;
	}
	candidate.keyboard_score = mao::kBasicPitchVocalFusionMinKeyboardScore;
	if (mao::basic_pitch_vocal_fusion_supported(
			candidate, mao::kBasicPitchVocalFusionMinConfidence - 0.001f)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: accepted below ONNX boundary\n");
		++failures;
	}
	candidate.owner = mao::InstrumentKind::Keyboard;
	if (mao::basic_pitch_vocal_fusion_supported(candidate,
						mao::kBasicPitchVocalFusionMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: accepted Keyboard without Guitar evidence\n");
		++failures;
	}
	candidate.guitar_score = mao::kBasicPitchVocalFusionMinGuitarScore;
	if (!mao::basic_pitch_vocal_fusion_supported(candidate,
						 mao::kBasicPitchVocalFusionMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: rejected audited reciprocal boundary\n");
		++failures;
	}
	candidate.guitar_score = mao::kBasicPitchVocalFusionMinGuitarScore - 0.0001f;
	if (mao::basic_pitch_vocal_fusion_supported(candidate,
						mao::kBasicPitchVocalFusionMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: accepted below reciprocal boundary\n");
		++failures;
	}
	candidate.owner = mao::InstrumentKind::Other;
	candidate.guitar_score = 1.0f;
	if (mao::basic_pitch_vocal_fusion_supported(candidate,
						mao::kBasicPitchVocalFusionMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: accepted unsupported owner\n");
		++failures;
	}
	candidate.guitar_score = 0.0f;
	candidate.other_score = mao::kBasicPitchVocalFusionOtherMinScore;
	if (mao::basic_pitch_vocal_fusion_supported(
			candidate, mao::kBasicPitchVocalFusionOtherMinConfidence - 0.001f)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: accepted Other below ONNX boundary\n");
		++failures;
	}
	if (!mao::basic_pitch_vocal_fusion_supported(
			candidate, mao::kBasicPitchVocalFusionOtherMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: rejected audited Other boundary\n");
		++failures;
	}
	candidate.other_score = mao::kBasicPitchVocalFusionOtherMinScore - 0.0001f;
	if (mao::basic_pitch_vocal_fusion_supported(
			candidate, mao::kBasicPitchVocalFusionOtherMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: accepted Other below score boundary\n");
		++failures;
	}

	// A real electronic-piano A3 mirror has a valid native vocal profile flag,
	// but its owner and measured body are still clearly guitar-like. Basic Pitch
	// must not turn that native upper partial into a Vocal display note.
	candidate = {};
	candidate.owner = mao::InstrumentKind::Guitar;
	candidate.midi = 57;
	candidate.vocal_tone_profile_supported = true;
	candidate.keyboard_score = 0.2835f;
	candidate.guitar_score = 0.7165f;
	candidate.spectral_level = 0.7355f;
	candidate.pitch_confidence = 0.6615f;
	candidate.periodicity = 0.7904f;
	candidate.harmonic_fit_error = 0.0302f;
	candidate.spectral_centroid = 0.1633f;
	candidate.spectral_slope = 0.0962f;
	candidate.local_noise_level = 0.1337f;
	candidate.harmonic_ratios = {1.0f, 0.3400f, 0.0967f, 0.0256f, 0.0066f};
	if (mao::basic_pitch_vocal_fusion_supported(candidate,
								mao::kBasicPitchVocalFusionMinConfidence)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: accepted electronic-piano A3 mirror\n");
		++failures;
	}
	if (failures)
		return 1;
	if (mao::basic_pitch_submit_interval_samples(48000) != 12000 ||
	    !mao::basic_pitch_submit_due(12000, 48000) ||
	    mao::basic_pitch_submit_due(11999, 48000) ||
	    !mao::basic_pitch_submit_due(24000, 48000)) {
		std::fprintf(stderr, "basic_pitch_vocal_fusion: cadence checks failed\n");
		return 1;
	}
	std::printf("basic_pitch_vocal_fusion: 15 existing, %d octave, %d confirmation and %d low Guitar checks passed\n",
		    octave_checks, confirmed_checks, low_guitar_checks);
	return 0;
}
