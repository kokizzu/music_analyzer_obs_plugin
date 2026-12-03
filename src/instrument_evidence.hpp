#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace mao {

// Converts the raw per-row ownership scores into a bounded acceptance decision.
// The detector still owns the instrument-specific profile gates; this helper only
// prevents a high-quality pitch from being discarded because two timbres have a
// close score in a real mix.
struct InstrumentEvidenceCalibration {
	int best_index = -1;
	int second_index = -1;
	float best_probability = 0.0f;
	float second_probability = 0.0f;
	float margin = 0.0f;
	float quality = 0.0f;
	float probability_floor = 1.0f;
	float margin_floor = 1.0f;
	float confidence = 0.0f;
	bool accepted = false;
};

inline InstrumentEvidenceCalibration calibrate_instrument_evidence(
	const std::array<float, 4> &scores, float probability_floor, float margin_floor,
	float spectral_level, float pitch_confidence, float periodicity,
	float candidate_relative_strength, bool supported_profile = false)
{
	InstrumentEvidenceCalibration result;
	std::array<float, 4> clean_scores = {};
	float total = 0.0f;
	for (std::size_t i = 0; i < clean_scores.size(); ++i) {
		const float score = scores[i];
		clean_scores[i] = std::isfinite(score) ? std::max(score, 0.0f) : 0.0f;
		total += clean_scores[i];
	}
	if (total <= 1.0e-6f)
		return result;

	int best = 0;
	int second = 1;
	if (clean_scores[second] > clean_scores[best])
		std::swap(best, second);
	for (int i = 2; i < static_cast<int>(clean_scores.size()); ++i) {
		if (clean_scores[i] > clean_scores[best]) {
			second = best;
			best = i;
		} else if (clean_scores[i] > clean_scores[second]) {
			second = i;
		}
	}

	result.best_index = best;
	result.second_index = second;
	result.best_probability = clean_scores[best] / total;
	result.second_probability = clean_scores[second] / total;
	result.margin = result.best_probability - result.second_probability;
	const float spectral = std::clamp(std::isfinite(spectral_level) ? spectral_level : 0.0f,
							 0.0f, 1.0f);
	const float pitch = std::clamp(std::isfinite(pitch_confidence) ? pitch_confidence : 0.0f,
							 0.0f, 1.0f);
	const float periodic = std::clamp(std::isfinite(periodicity) ? periodicity : 0.0f,
							 0.0f, 1.0f);
	const float relative = std::clamp(std::isfinite(candidate_relative_strength) ?
								 candidate_relative_strength : 0.0f,
							 0.0f, 1.0f);
	result.quality = spectral * 0.35f + pitch * 0.40f + periodic * 0.15f + relative * 0.10f;
	result.probability_floor = std::clamp(probability_floor, 0.0f, 1.0f);
	result.margin_floor = std::clamp(margin_floor, 0.0f, 1.0f);

	// Strong pitch evidence is useful even when a distorted guitar, synth, or
	// piano shares partials with another row. Relax only the generic ambiguity
	// gate; named profile gates retain their measured thresholds.
	if (!supported_profile && result.quality >= 0.78f && relative >= 0.38f) {
		result.probability_floor = std::max(0.34f, result.probability_floor - 0.18f);
		result.margin_floor = std::max(0.035f, result.margin_floor - 0.12f);
	} else if (!supported_profile && result.quality >= 0.66f && relative >= 0.30f) {
		result.probability_floor = std::max(0.40f, result.probability_floor - 0.08f);
		result.margin_floor = std::max(0.050f, result.margin_floor - 0.07f);
	}

	const float separation = std::clamp(result.margin / std::max(result.best_probability, 1.0e-6f),
							 0.0f, 1.0f);
	result.confidence = std::clamp(result.best_probability * 0.55f + result.quality * 0.30f +
							 separation * 0.15f,
							 0.0f, 1.0f);
	result.accepted = result.best_probability >= result.probability_floor &&
			  result.margin >= result.margin_floor;
	return result;
}

} // namespace mao
