#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mao {

enum class StereoDownmixMode {
	Empty,
	Mono,
	Average,
	SelectLeft,
	SelectRight,
};

inline float finite_audio_sample(float sample)
{
	return std::isfinite(sample) ? sample : 0.0f;
}

inline StereoDownmixMode downmix_interleaved_f32(const float *interleaved, std::size_t frame_count,
							 uint32_t channels, std::vector<float> &mono)
{
	if (!interleaved || frame_count == 0 || channels == 0) {
		mono.clear();
		return StereoDownmixMode::Empty;
	}
	mono.resize(frame_count);
	if (channels == 1) {
		for (std::size_t frame = 0; frame < frame_count; ++frame)
			mono[frame] = finite_audio_sample(interleaved[frame]);
		return StereoDownmixMode::Mono;
	}
	if (channels != 2) {
		for (std::size_t frame = 0; frame < frame_count; ++frame) {
			double sum = 0.0;
			for (uint32_t channel = 0; channel < channels; ++channel)
				sum += finite_audio_sample(interleaved[frame * channels + channel]);
			mono[frame] = static_cast<float>(sum / channels);
		}
		return StereoDownmixMode::Average;
	}

	double left_energy = 0.0;
	double right_energy = 0.0;
	double cross_energy = 0.0;
	for (std::size_t frame = 0; frame < frame_count; ++frame) {
		const double left = finite_audio_sample(interleaved[frame * 2]);
		const double right = finite_audio_sample(interleaved[frame * 2 + 1]);
		left_energy += left * left;
		right_energy += right * right;
		cross_energy += left * right;
	}
	left_energy /= frame_count;
	right_energy /= frame_count;
	cross_energy /= frame_count;

	StereoDownmixMode mode = StereoDownmixMode::Average;
	const double strongest_energy = left_energy >= right_energy ? left_energy : right_energy;
	const double weakest_energy = left_energy <= right_energy ? left_energy : right_energy;
	if (strongest_energy > 1.0e-12 && weakest_energy <= strongest_energy * 1.0e-4) {
		mode = left_energy >= right_energy ? StereoDownmixMode::SelectLeft : StereoDownmixMode::SelectRight;
	} else if (strongest_energy > 1.0e-12 && cross_energy < 0.0) {
		const double correlation = cross_energy / std::sqrt(left_energy * right_energy);
		const double average_energy = 0.25 * (left_energy + right_energy + 2.0 * cross_energy);
		if (correlation <= -0.75 && average_energy < strongest_energy * 0.25)
			mode = left_energy >= right_energy ? StereoDownmixMode::SelectLeft : StereoDownmixMode::SelectRight;
	}

	for (std::size_t frame = 0; frame < frame_count; ++frame) {
		const float left = finite_audio_sample(interleaved[frame * 2]);
		const float right = finite_audio_sample(interleaved[frame * 2 + 1]);
		switch (mode) {
		case StereoDownmixMode::SelectLeft: mono[frame] = left; break;
		case StereoDownmixMode::SelectRight: mono[frame] = right; break;
		default: mono[frame] = 0.5f * (left + right); break;
		}
	}
	return mode;
}

} // namespace mao
