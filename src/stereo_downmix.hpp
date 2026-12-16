#pragma once

#include <array>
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
	LayoutWeighted,
};

// Windows speaker-position bit values. Keeping them here lets the portable
// downmix tests cover the same channel masks returned by WAVEFORMATEXTENSIBLE.
constexpr uint32_t kSpeakerFrontLeft = 0x00000001u;
constexpr uint32_t kSpeakerFrontRight = 0x00000002u;
constexpr uint32_t kSpeakerFrontCenter = 0x00000004u;
constexpr uint32_t kSpeakerLowFrequency = 0x00000008u;
constexpr uint32_t kSpeakerBackLeft = 0x00000010u;
constexpr uint32_t kSpeakerBackRight = 0x00000020u;
constexpr uint32_t kSpeakerFrontLeftOfCenter = 0x00000040u;
constexpr uint32_t kSpeakerFrontRightOfCenter = 0x00000080u;
constexpr uint32_t kSpeakerBackCenter = 0x00000100u;
constexpr uint32_t kSpeakerSideLeft = 0x00000200u;
constexpr uint32_t kSpeakerSideRight = 0x00000400u;
constexpr uint32_t kSpeakerTopCenter = 0x00000800u;
constexpr uint32_t kSpeakerTopFrontLeft = 0x00001000u;
constexpr uint32_t kSpeakerTopFrontCenter = 0x00002000u;
constexpr uint32_t kSpeakerTopFrontRight = 0x00004000u;
constexpr uint32_t kSpeakerTopBackLeft = 0x00008000u;
constexpr uint32_t kSpeakerTopBackCenter = 0x00010000u;
constexpr uint32_t kSpeakerTopBackRight = 0x00020000u;

constexpr std::size_t kSpeakerLayoutMaxChannels = 32;

inline bool speaker_mono_weight(uint32_t speaker, float &weight)
{
	switch (speaker) {
	case kSpeakerFrontLeft:
	case kSpeakerFrontRight: weight = 1.0f; return true;
	case kSpeakerFrontCenter: weight = 1.41421356237f; return true;
	case kSpeakerLowFrequency: weight = 0.0f; return true;
	case kSpeakerFrontLeftOfCenter:
	case kSpeakerFrontRightOfCenter:
	case kSpeakerBackLeft:
	case kSpeakerBackRight:
	case kSpeakerBackCenter:
	case kSpeakerSideLeft:
	case kSpeakerSideRight:
	case kSpeakerTopCenter:
	case kSpeakerTopFrontLeft:
	case kSpeakerTopFrontCenter:
	case kSpeakerTopFrontRight:
	case kSpeakerTopBackLeft:
	case kSpeakerTopBackCenter:
	case kSpeakerTopBackRight: weight = 0.70710678118f; return true;
	default: return false;
	}
}

// Builds peak-safe mono coefficients in Windows speaker-mask order. Unknown
// or invalid masks get the equal-channel fallback in the provided storage.
inline bool fill_mono_downmix_weights(uint32_t channels, uint32_t speaker_mask, float *weights,
				      std::size_t weight_capacity)
{
	if (!weights || weight_capacity == 0)
		return false;
	for (std::size_t i = 0; i < weight_capacity; ++i)
		weights[i] = 0.0f;
	if (channels == 0 || channels > weight_capacity)
		return false;

	const auto equal_fallback = [&]() {
		const float weight = 1.0f / static_cast<float>(channels);
		for (uint32_t i = 0; i < channels; ++i)
			weights[i] = weight;
		return false;
	};
	if (speaker_mask == 0)
		return equal_fallback();

	uint32_t mask_channels = 0;
	for (uint32_t bits = speaker_mask; bits != 0; bits &= bits - 1)
		++mask_channels;
	if (mask_channels != channels)
		return equal_fallback();

	float total_weight = 0.0f;
	uint32_t channel = 0;
	for (uint32_t speaker = 1; speaker != 0; speaker <<= 1) {
		if ((speaker_mask & speaker) == 0)
			continue;
		float weight = 0.0f;
		if (!speaker_mono_weight(speaker, weight))
			return equal_fallback();
		weights[channel++] = weight;
		total_weight += weight;
	}
	if (channel != channels)
		return equal_fallback();
	if (total_weight > 0.0f) {
		for (uint32_t i = 0; i < channels; ++i)
			weights[i] /= total_weight;
	}
	return true;
}

inline float finite_audio_sample(float sample)
{
	return std::isfinite(sample) ? sample : 0.0f;
}

inline StereoDownmixMode downmix_interleaved_f32(const float *interleaved, std::size_t frame_count,
								 uint32_t channels, std::vector<float> &mono,
								 uint32_t speaker_mask = 0)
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
		std::array<float, kSpeakerLayoutMaxChannels> weights{};
		const bool layout_weighted = fill_mono_downmix_weights(channels, speaker_mask,
			weights.data(), weights.size());
		if (layout_weighted) {
			for (std::size_t frame = 0; frame < frame_count; ++frame) {
				double sum = 0.0;
				for (uint32_t channel = 0; channel < channels; ++channel)
					sum += finite_audio_sample(interleaved[frame * channels + channel]) * weights[channel];
				mono[frame] = static_cast<float>(sum);
			}
			return StereoDownmixMode::LayoutWeighted;
		}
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
