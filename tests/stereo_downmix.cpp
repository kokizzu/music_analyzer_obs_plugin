#include "stereo_downmix.hpp"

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

	std::printf("stereo downmix: mono, in-phase, anti-phase, and isolated-channel checks passed\n");
	return 0;
}
