#include "stereo_downmix.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <vector>

static bool equals(const std::vector<float> &actual, const std::vector<float> &expected)
{
	if (actual.size() != expected.size())
		return false;
	for (std::size_t i = 0; i < actual.size(); ++i) {
		if (std::fabs(actual[i] - expected[i]) > 1.0e-6f)
			return false;
	}
	return true;
}

int main()
{
	std::vector<float> mono;
	const float mono_input[] = {-0.5f, 0.25f};
	if (mao::downmix_interleaved_f32(mono_input, 2, 1, mono) != mao::StereoDownmixMode::Mono ||
	    !equals(mono, {-0.5f, 0.25f})) {
		std::fprintf(stderr, "mono input changed during normalization\n");
		return 1;
	}

	const float in_phase[] = {0.5f, 0.5f, -0.25f, -0.25f};
	if (mao::downmix_interleaved_f32(in_phase, 2, 2, mono) != mao::StereoDownmixMode::Average ||
	    !equals(mono, {0.5f, -0.25f})) {
		std::fprintf(stderr, "in-phase stereo was not averaged without level loss\n");
		return 1;
	}

	const float anti_phase[] = {0.5f, -0.5f, -0.25f, 0.25f};
	if (mao::downmix_interleaved_f32(anti_phase, 2, 2, mono) != mao::StereoDownmixMode::SelectLeft ||
	    !equals(mono, {0.5f, -0.25f})) {
		std::fprintf(stderr, "anti-phase stereo canceled the captured signal\n");
		return 1;
	}

	const float left_only[] = {0.5f, 0.0f, -0.25f, 0.0f};
	if (mao::downmix_interleaved_f32(left_only, 2, 2, mono) != mao::StereoDownmixMode::SelectLeft ||
	    !equals(mono, {0.5f, -0.25f})) {
		std::fprintf(stderr, "left-only capture lost level\n");
		return 1;
	}

	const float right_only[] = {0.0f, 0.5f, 0.0f, -0.25f};
	if (mao::downmix_interleaved_f32(right_only, 2, 2, mono) != mao::StereoDownmixMode::SelectRight ||
	    !equals(mono, {0.5f, -0.25f})) {
		std::fprintf(stderr, "right-only capture lost level\n");
		return 1;
	}

	constexpr uint32_t surround_5_1 = mao::kSpeakerFrontLeft | mao::kSpeakerFrontRight |
		mao::kSpeakerFrontCenter | mao::kSpeakerLowFrequency | mao::kSpeakerBackLeft |
		mao::kSpeakerBackRight;
	std::array<float, 6> weights{};
	if (!mao::fill_mono_downmix_weights(6, surround_5_1, weights.data(), weights.size())) {
		std::fprintf(stderr, "recognized 5.1 speaker layout was rejected\n");
		return 1;
	}
	float weight_sum = 0.0f;
	for (float weight : weights)
		weight_sum += weight;
	if (std::fabs(weight_sum - 1.0f) > 1.0e-6f || weights[3] != 0.0f ||
	    !(weights[2] > weights[0] && weights[0] > weights[4])) {
		std::fprintf(stderr, "5.1 downmix weights did not prioritize center and omit LFE\n");
		return 1;
	}

	const float center_only[] = {0.0f, 0.0f, 0.8f, 0.0f, 0.0f, 0.0f};
	if (mao::downmix_interleaved_f32(center_only, 1, 6, mono, surround_5_1) !=
			mao::StereoDownmixMode::LayoutWeighted ||
	    !equals(mono, {0.8f * weights[2]})) {
		std::fprintf(stderr, "5.1 center channel was not kept in the layout-aware mix\n");
		return 1;
	}
	const float lfe_only[] = {0.0f, 0.0f, 0.0f, 0.9f, 0.0f, 0.0f};
	if (mao::downmix_interleaved_f32(lfe_only, 1, 6, mono, surround_5_1) !=
			mao::StereoDownmixMode::LayoutWeighted || !equals(mono, {0.0f})) {
		std::fprintf(stderr, "5.1 LFE channel contaminated the analyzer feed\n");
		return 1;
	}

	const float unknown_layout[] = {0.6f, -0.3f, 0.9f};
	if (mao::downmix_interleaved_f32(unknown_layout, 1, 3, mono) != mao::StereoDownmixMode::Average ||
	    !equals(mono, {0.4f})) {
		std::fprintf(stderr, "unknown speaker layout did not retain the safe average fallback\n");
		return 1;
	}
	if (!mao::fill_mono_downmix_weights(5, surround_5_1, weights.data(), weights.size())) {
		if (std::fabs(weights[0] - 0.2f) > 1.0e-6f || weights[3] != 0.2f) {
			std::fprintf(stderr, "mismatched layout did not build equal fallback weights\n");
			return 1;
		}
	} else {
		std::fprintf(stderr, "speaker layout with mismatched channel count was accepted\n");
		return 1;
	}
	constexpr uint32_t unsupported_3ch = 0x40000003u;
	if (mao::fill_mono_downmix_weights(3, unsupported_3ch, weights.data(), weights.size()) ||
	    std::fabs(weights[0] - 1.0f / 3.0f) > 1.0e-6f ||
	    std::fabs(weights[2] - 1.0f / 3.0f) > 1.0e-6f ||
	    mao::downmix_interleaved_f32(unknown_layout, 1, 3, mono, unsupported_3ch) !=
		mao::StereoDownmixMode::Average || !equals(mono, {0.4f})) {
		std::fprintf(stderr, "unsupported speaker position did not build equal fallback weights\n");
		return 1;
	}

	std::printf("stereo downmix: mono/stereo, anti-phase, isolated-channel, and speaker-layout checks passed\n");
	return 0;
}
