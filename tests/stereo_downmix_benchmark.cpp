#include "stereo_downmix.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {

constexpr std::size_t kFramesPerPacket = 480;
constexpr uint32_t kChannels = 6;
constexpr std::size_t kPacketsPerRun = 4000;
constexpr std::size_t kRuns = 7;

constexpr uint32_t kSurround51 = mao::kSpeakerFrontLeft | mao::kSpeakerFrontRight |
	mao::kSpeakerFrontCenter | mao::kSpeakerLowFrequency | mao::kSpeakerBackLeft |
	mao::kSpeakerBackRight;

using Clock = std::chrono::steady_clock;

template<typename Mix>
double measure(const std::vector<float> &input, std::vector<float> &mono, Mix mix,
	       double &checksum)
{
	mono.resize(kFramesPerPacket);
	checksum = 0.0;
	const auto start = Clock::now();
	for (std::size_t packet = 0; packet < kPacketsPerRun; ++packet) {
		mix(input.data(), mono);
		for (std::size_t frame = 0; frame < kFramesPerPacket; ++frame)
			checksum += mono[frame];
	}
	const auto elapsed = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
	return elapsed / kPacketsPerRun;
}

double median(std::array<double, kRuns> values)
{
	std::sort(values.begin(), values.end());
	return values[kRuns / 2];
}

} // namespace

int main()
{
	std::vector<float> input(kFramesPerPacket * kChannels);
	for (std::size_t i = 0; i < input.size(); ++i) {
		const int centered = static_cast<int>((i * 37u) % 101u) - 50;
		input[i] = static_cast<float>(centered) / 100.0f;
	}
	std::vector<float> mono;
	std::array<double, kRuns> average_us{};
	std::array<double, kRuns> fallback_us{};
	std::array<double, kRuns> layout_us{};
	double checksum = 0.0;
	volatile uint32_t active_channels = kChannels;
	std::array<float, kChannels> weights{};
	std::array<float, kChannels> average_weights{};
	if (!mao::fill_mono_downmix_weights(kChannels, kSurround51, weights.data(), weights.size())) {
		std::fprintf(stderr, "5.1 speaker weights could not be prepared\n");
		return 1;
	}
	if (mao::fill_mono_downmix_weights(kChannels, 0, average_weights.data(), average_weights.size())) {
		std::fprintf(stderr, "unknown layout unexpectedly produced speaker weights\n");
		return 1;
	}
	const auto average_mix = [&active_channels](const float *samples, std::vector<float> &output) {
		const uint32_t channels = active_channels;
		for (std::size_t frame = 0; frame < kFramesPerPacket; ++frame) {
			float sum = 0.0f;
			for (uint32_t channel = 0; channel < channels; ++channel)
				sum += mao::finite_audio_sample(samples[frame * channels + channel]) / channels;
			output[frame] = sum;
		}
	};
	const auto mix_with_weights = [&active_channels](const float *samples, std::vector<float> &output,
										 const float *mix_weights) {
		const uint32_t channels = active_channels;
		for (std::size_t frame = 0; frame < kFramesPerPacket; ++frame) {
			float sum = 0.0f;
			for (uint32_t channel = 0; channel < channels; ++channel)
				sum += mao::finite_audio_sample(samples[frame * channels + channel]) * mix_weights[channel];
			output[frame] = sum;
		}
	};
	const auto fallback_mix = [&mix_with_weights, &average_weights](const float *samples,
									       std::vector<float> &output) {
		mix_with_weights(samples, output, average_weights.data());
	};
	const auto layout_mix = [&mix_with_weights, &weights](const float *samples,
									      std::vector<float> &output) {
		mix_with_weights(samples, output, weights.data());
	};

	// Warm all paths before collecting paired, alternating measurements.
	measure(input, mono, average_mix, checksum);
	measure(input, mono, fallback_mix, checksum);
	measure(input, mono, layout_mix, checksum);
	for (std::size_t run = 0; run < kRuns; ++run) {
		if (run % 3 == 0) {
			average_us[run] = measure(input, mono, average_mix, checksum);
			fallback_us[run] = measure(input, mono, fallback_mix, checksum);
			layout_us[run] = measure(input, mono, layout_mix, checksum);
		} else if (run % 3 == 1) {
			fallback_us[run] = measure(input, mono, fallback_mix, checksum);
			layout_us[run] = measure(input, mono, layout_mix, checksum);
			average_us[run] = measure(input, mono, average_mix, checksum);
		} else {
			layout_us[run] = measure(input, mono, layout_mix, checksum);
			average_us[run] = measure(input, mono, average_mix, checksum);
			fallback_us[run] = measure(input, mono, fallback_mix, checksum);
		}
	}
	const double average = median(average_us);
	const double fallback = median(fallback_us);
	const double layout = median(layout_us);
	const double fallback_percent = average > 0.0 ? (fallback - average) * 100.0 / average : 0.0;
	const double layout_percent = average > 0.0 ? (layout - average) * 100.0 / average : 0.0;
	std::printf("stereo downmix 48 kHz 5.1 synthetic packets: frames=%zu packets/run=%zu runs=%zu "
		    "average_median=%.3f us/packet equal_weight_median=%.3f us/packet equal_delta=%+.2f%% "
		    "layout_median=%.3f us/packet layout_delta=%+.2f%% checksum=%.3f\n",
		    kFramesPerPacket, kPacketsPerRun, kRuns, average, fallback, fallback_percent,
		    layout, layout_percent, checksum);
	return 0;
}
