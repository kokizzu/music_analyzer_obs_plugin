#pragma once

#include <algorithm>
#include <cmath>

namespace mao {

// Keeps the UI BPM separate from the causal estimators.  A candidate must be
// repeated before a large jump is displayed, while nearby estimates are
// smoothed immediately.
struct BpmDisplayStability {
	float displayed_bpm = 0.0f;
	float displayed_confidence = 0.0f;
	float pending_bpm = 0.0f;
	float pending_seconds = 0.0f;
	float missing_seconds = 0.0f;
	static constexpr float kConfidenceSmoothingSeconds = 0.35f;

	void reset()
	{
		displayed_bpm = 0.0f;
		displayed_confidence = 0.0f;
		pending_bpm = 0.0f;
		pending_seconds = 0.0f;
		missing_seconds = 0.0f;
	}

	void smooth_displayed_confidence(float confidence, float interval, bool supports_displayed_bpm)
	{
		if (!supports_displayed_bpm)
			return;
		const float alpha = interval / (kConfidenceSmoothingSeconds + interval);
		displayed_confidence += alpha * (confidence - displayed_confidence);
	}

	void accept_displayed_candidate(float bpm, float confidence)
	{
		displayed_bpm = bpm;
		displayed_confidence = confidence;
	}

	float update(float candidate_bpm, float confidence, float interval_seconds, bool strong_candidate)
	{
		return update(candidate_bpm, confidence, interval_seconds, strong_candidate, confidence, 0.0f);
	}

	float update(float candidate_bpm, float confidence, float interval_seconds, bool strong_candidate,
		     float display_confidence)
	{
		return update(candidate_bpm, confidence, interval_seconds, strong_candidate, display_confidence, 0.0f);
	}

	float update(float candidate_bpm, float confidence, float interval_seconds, bool strong_candidate,
		     float display_confidence, float candidate_margin)
	{
		const float interval = std::clamp(interval_seconds, 0.01f, 1.0f);
		candidate_bpm = std::isfinite(candidate_bpm) ? candidate_bpm : 0.0f;
		confidence = std::clamp(std::isfinite(confidence) ? confidence : 0.0f, 0.0f, 1.0f);
		display_confidence =
			std::clamp(std::isfinite(display_confidence) ? display_confidence : 0.0f, 0.0f, 1.0f);
		candidate_margin =
			std::clamp(std::isfinite(candidate_margin) ? candidate_margin : 0.0f, 0.0f, 1.0f);
		if (candidate_bpm <= 0.0f) {
			pending_bpm = 0.0f;
			pending_seconds = 0.0f;
			missing_seconds += interval;
			smooth_displayed_confidence(display_confidence, interval, false);
			if (missing_seconds >= 0.25f) {
				displayed_bpm = 0.0f;
				displayed_confidence = 0.0f;
			}
			return displayed_bpm;
		}
		missing_seconds = 0.0f;

		if (displayed_bpm <= 0.0f) {
			if (pending_bpm <= 0.0f || std::abs(pending_bpm - candidate_bpm) > 3.0f) {
				pending_bpm = candidate_bpm;
				pending_seconds = 0.0f;
			}
			pending_seconds += interval;
			const float required = confidence >= 0.55f ? 0.20f : 0.30f;
			if (pending_seconds >= required) {
				accept_displayed_candidate(pending_bpm, display_confidence);
				pending_bpm = 0.0f;
				pending_seconds = 0.0f;
			}
			return displayed_bpm;
		}

		const float nearby_tolerance = std::max(2.5f, displayed_bpm * 0.015f);
		if (std::abs(candidate_bpm - displayed_bpm) <= nearby_tolerance) {
			displayed_bpm = displayed_bpm * 0.75f + candidate_bpm * 0.25f;
			smooth_displayed_confidence(display_confidence, interval, true);
			pending_bpm = 0.0f;
			pending_seconds = 0.0f;
			return displayed_bpm;
		}

		if (pending_bpm <= 0.0f || std::abs(pending_bpm - candidate_bpm) > 3.0f) {
			pending_bpm = candidate_bpm;
			pending_seconds = 0.0f;
		}
		pending_seconds += interval;
		const float required = candidate_margin >= 0.20f ? 0.10f :
			strong_candidate && confidence >= 0.70f ? 0.20f :
			strong_candidate && confidence >= 0.40f ? 0.10f : 0.30f;
		if (pending_seconds >= required) {
			accept_displayed_candidate(pending_bpm, display_confidence);
			pending_bpm = 0.0f;
			pending_seconds = 0.0f;
		}
		return displayed_bpm;
	}
};

} // namespace mao
