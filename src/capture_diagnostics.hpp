#pragma once

#include <cstdint>
#include <limits>

namespace mao {

inline uint64_t capture_frames_from_pcm_bytes(uint64_t bytes, uint32_t channels)
{
	const uint64_t frame_bytes = static_cast<uint64_t>(channels) * sizeof(float);
	return frame_bytes == 0 ? 0 : bytes / frame_bytes;
}

class CaptureDiagnostics {
public:
	void record_dropped_frames(uint64_t frames, uint32_t sample_rate) noexcept
	{
		const uint64_t duration_us = sample_rate == 0 ? 0 : frames * 1000000u / sample_rate;
		record_dropped_duration(frames, duration_us);
	}

	void record_dropped_duration(uint64_t frames, uint64_t duration_us) noexcept
	{
		dropped_frames_ = saturated_add(dropped_frames_, frames);
		dropped_duration_us_ = saturated_add(dropped_duration_us_, duration_us);
	}

	void record_reconnects(uint64_t count = 1) noexcept
	{
		reconnects_ = saturated_add(reconnects_, count);
	}

	uint64_t dropped_frames() const noexcept { return dropped_frames_; }
	double dropped_milliseconds() const noexcept { return dropped_duration_us_ / 1000.0; }
	uint64_t reconnects() const noexcept { return reconnects_; }

private:
	static uint64_t saturated_add(uint64_t left, uint64_t right) noexcept
	{
		const uint64_t max_value = std::numeric_limits<uint64_t>::max();
		return right > max_value - left ? max_value : left + right;
	}

	uint64_t dropped_frames_ = 0;
	uint64_t dropped_duration_us_ = 0;
	uint64_t reconnects_ = 0;
};

} // namespace mao
