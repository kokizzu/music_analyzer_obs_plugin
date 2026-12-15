#pragma once

#include <cstdint>
#include <limits>

namespace mao {

constexpr uint32_t kSdlCaptureBacklogLimitMs = 250;

constexpr uint32_t sdl_capture_backlog_limit_bytes(uint32_t sample_rate, uint32_t channels)
{
	if (sample_rate == 0 || channels == 0)
		return 0;
	const uint64_t frames = static_cast<uint64_t>(sample_rate) * kSdlCaptureBacklogLimitMs / 1000;
	const uint64_t bytes = frames * channels * sizeof(float);
	return bytes > std::numeric_limits<uint32_t>::max() ? std::numeric_limits<uint32_t>::max() :
										  static_cast<uint32_t>(bytes);
}

constexpr bool sdl_capture_backlog_exceeded(uint32_t queued_bytes, uint32_t sample_rate, uint32_t channels)
{
	const uint32_t limit = sdl_capture_backlog_limit_bytes(sample_rate, channels);
	return limit != 0 && queued_bytes > limit;
}

} // namespace mao
