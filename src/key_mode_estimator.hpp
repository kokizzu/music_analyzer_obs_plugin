#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace mao {

enum class KeyMode {
	Unknown,
	Major,
	Minor,
};

struct KeyModeEstimate {
	int tonic_pitch_class = -1;
	KeyMode mode = KeyMode::Unknown;
	int alternate_tonic_pitch_class = -1;
	KeyMode alternate_mode = KeyMode::Unknown;
	float confidence = 0.0f;
	float fit_score = 0.0f;
	float score_margin = 0.0f;
	// True when enough tonal evidence exists to present the best candidate(s).
	// Callers must inspect ambiguous before presenting the top candidate as final.
	bool available = false;
	bool ambiguous = false;
};

// A bounded-memory, causal key/mode estimate. Confidence describes profile fit
// and separation from alternatives; it is not a calibrated probability.
class KeyModeTracker {
public:
	void reset() noexcept
	{
		evidence_.fill(0.0f);
		evidence_weight_ = 0.0f;
	}

	KeyModeEstimate update(const std::array<float, 12> &chroma, float interval_seconds) noexcept
	{
		if (!std::isfinite(interval_seconds) || interval_seconds <= 0.0f)
			return estimate();
		const float interval = std::clamp(interval_seconds, 0.0f, 0.5f);
		const float decay = std::exp(-interval / kHistoryTimeConstantSeconds);
		for (float &value : evidence_)
			value *= decay;
		evidence_weight_ *= decay;

		std::array<float, 12> normalized = {};
		float total = 0.0f;
		for (std::size_t pitch_class = 0; pitch_class < chroma.size(); ++pitch_class) {
			const float value = std::isfinite(chroma[pitch_class]) ? std::max(0.0f, chroma[pitch_class]) : 0.0f;
			normalized[pitch_class] = value;
			total += value;
		}
		if (total > kMinimumInputChroma) {
			for (std::size_t pitch_class = 0; pitch_class < normalized.size(); ++pitch_class)
				evidence_[pitch_class] += normalized[pitch_class] / total * interval;
			evidence_weight_ += interval;
		}
		return estimate();
	}

	KeyModeEstimate estimate() const noexcept
	{
		KeyModeEstimate result;
		if (evidence_weight_ < kMinimumEvidenceSeconds)
			return result;

		std::array<float, 12> distribution = {};
		int covered_pitch_classes = 0;
		for (std::size_t pitch_class = 0; pitch_class < distribution.size(); ++pitch_class) {
			distribution[pitch_class] = evidence_[pitch_class] / evidence_weight_;
			if (distribution[pitch_class] >= kMinimumPitchClassShare)
				++covered_pitch_classes;
		}
		if (covered_pitch_classes < kMinimumPitchClassCoverage)
			return result;

		float best_score = -2.0f;
		float second_score = -2.0f;
		int best_root = -1;
		int second_root = -1;
		KeyMode best_mode = KeyMode::Unknown;
		KeyMode second_mode = KeyMode::Unknown;
		for (int root = 0; root < 12; ++root) {
			for (KeyMode mode : {KeyMode::Major, KeyMode::Minor}) {
				const float score = profile_correlation(distribution, root, mode);
				if (score > best_score) {
					second_score = best_score;
					second_root = best_root;
					second_mode = best_mode;
					best_score = score;
					best_root = root;
					best_mode = mode;
				} else if (score > second_score) {
					second_score = score;
					second_root = root;
					second_mode = mode;
				}
			}
		}
		if (best_root < 0 || best_score < kMinimumProfileFit)
			return result;

		const int relative_tonic = (best_root + (best_mode == KeyMode::Major ? 9 : 3)) % 12;
		const float tonic_share = distribution[static_cast<std::size_t>(best_root)];
		const float relative_share = distribution[static_cast<std::size_t>(relative_tonic)];
		const float larger_tonic_share = std::max(tonic_share, relative_share);
		const float relative_tonic_separation = larger_tonic_share > kMinimumInputChroma
			? std::abs(tonic_share - relative_share) / larger_tonic_share
			: 0.0f;
		const float margin = std::max(0.0f, best_score - second_score);
		const bool close_profile_candidates = margin < kAmbiguousMargin;
		const bool unclear_relative_tonic = relative_tonic_separation < kMinimumRelativeTonicSeparation;

		result.tonic_pitch_class = best_root;
		result.mode = best_mode;
		result.alternate_tonic_pitch_class = second_root;
		result.alternate_mode = second_mode;
		if (unclear_relative_tonic) {
			result.alternate_tonic_pitch_class = relative_tonic;
			result.alternate_mode = best_mode == KeyMode::Major ? KeyMode::Minor : KeyMode::Major;
		}
		result.fit_score = best_score;
		result.score_margin = margin;
		result.ambiguous = close_profile_candidates || unclear_relative_tonic;
		const float fit_confidence = std::clamp((best_score - 0.10f) / 0.50f, 0.0f, 1.0f);
		const float margin_confidence = std::clamp(margin / 0.20f, 0.0f, 1.0f);
		const float relative_confidence = std::clamp(relative_tonic_separation / 0.30f, 0.0f, 1.0f);
		result.confidence = std::clamp(fit_confidence * margin_confidence * relative_confidence, 0.0f, 1.0f);
		result.available = result.ambiguous || result.confidence >= kMinimumConfidence;
		return result;
	}

private:
	static constexpr float kHistoryTimeConstantSeconds = 4.0f;
	static constexpr float kMinimumEvidenceSeconds = 1.50f;
	static constexpr float kMinimumInputChroma = 1.0e-5f;
	static constexpr float kMinimumPitchClassShare = 0.035f;
	static constexpr float kMinimumProfileFit = 0.18f;
	static constexpr float kAmbiguousMargin = 0.055f;
	static constexpr float kMinimumRelativeTonicSeparation = 0.16f;
	static constexpr float kMinimumConfidence = 0.15f;
	static constexpr int kMinimumPitchClassCoverage = 4;

	static float profile_correlation(const std::array<float, 12> &distribution, int root,
					 KeyMode mode) noexcept
	{
		// Krumhansl-style pitch-class profiles provide a simple, transposition
		// invariant baseline. Temporal weighting and relative-tonic ambiguity
		// gating below keep a static profile from claiming unsupported certainty.
		static constexpr std::array<float, 12> kMajorProfile = {
			6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f,
			2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f,
		};
		static constexpr std::array<float, 12> kMinorProfile = {
			6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f,
			2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f,
		};
		const auto &profile = mode == KeyMode::Major ? kMajorProfile : kMinorProfile;
		float distribution_mean = 0.0f;
		float profile_mean = 0.0f;
		for (std::size_t i = 0; i < distribution.size(); ++i) {
			distribution_mean += distribution[i];
			profile_mean += profile[i];
		}
		distribution_mean /= static_cast<float>(distribution.size());
		profile_mean /= static_cast<float>(profile.size());

		float covariance = 0.0f;
		float distribution_energy = 0.0f;
		float profile_energy = 0.0f;
		for (int pitch_class = 0; pitch_class < 12; ++pitch_class) {
			const int profile_index = (pitch_class - root + 12) % 12;
			const float distribution_value = distribution[static_cast<std::size_t>(pitch_class)] - distribution_mean;
			const float profile_value = profile[static_cast<std::size_t>(profile_index)] - profile_mean;
			covariance += distribution_value * profile_value;
			distribution_energy += distribution_value * distribution_value;
			profile_energy += profile_value * profile_value;
		}
		const float denominator = std::sqrt(distribution_energy * profile_energy);
		return denominator > 1.0e-8f ? covariance / denominator : 0.0f;
	}

	std::array<float, 12> evidence_ = {};
	float evidence_weight_ = 0.0f;
};

} // namespace mao
