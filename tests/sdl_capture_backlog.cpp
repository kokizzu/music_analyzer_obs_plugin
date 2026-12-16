#include "sdl_capture_backlog.hpp"
#include "capture_diagnostics.hpp"

#include <cstdint>
#include <cstdio>

int main()
{
	if (mao::sdl_capture_backlog_limit_bytes(48000, 1) != 48000 ||
	    mao::sdl_capture_backlog_limit_bytes(44100, 1) != 44100 ||
	    mao::sdl_capture_backlog_limit_bytes(48000, 2) != 96000) {
		std::fprintf(stderr, "SDL backlog budget is not 250 ms of float PCM\n");
		return 1;
	}
	if (mao::sdl_capture_backlog_exceeded(48000, 48000, 1) ||
	    mao::sdl_capture_backlog_exceeded(47996, 48000, 1) ||
	    !mao::sdl_capture_backlog_exceeded(48004, 48000, 1) ||
	    mao::sdl_capture_backlog_exceeded(0, 0, 1) ||
	    mao::sdl_capture_backlog_limit_bytes(UINT32_MAX, UINT32_MAX) != UINT32_MAX) {
		std::fprintf(stderr, "SDL backlog threshold boundary is invalid\n");
		return 1;
	}

	constexpr uint32_t sample_rate = 48000;
	constexpr uint32_t hop_ms = 50;
	constexpr uint32_t bytes_per_hop = sample_rate * hop_ms / 1000 * sizeof(float);
	uint64_t queued_bytes = 0;
	uint64_t discarded_bytes = 0;
	uint32_t clears = 0;
	mao::CaptureDiagnostics diagnostics;
	for (int hop = 0; hop < 8; ++hop) {
		queued_bytes += bytes_per_hop;
		if (mao::sdl_capture_backlog_exceeded(static_cast<uint32_t>(queued_bytes), sample_rate, 1)) {
			discarded_bytes += queued_bytes;
			diagnostics.record_dropped_frames(mao::capture_frames_from_pcm_bytes(queued_bytes, 1), sample_rate);
			queued_bytes = 0;
			++clears;
		}
	}
	if (clears != 1 || discarded_bytes != 6u * bytes_per_hop || queued_bytes != 2u * bytes_per_hop ||
	    diagnostics.dropped_frames() != 6u * sample_rate * hop_ms / 1000u ||
	    diagnostics.dropped_milliseconds() != 300.0) {
		std::fprintf(stderr, "slow-consumer simulation did not clear one stale backlog\n");
		return 1;
	}

	std::printf("SDL capture backlog: 250 ms cap, one simulated stall dropped %llu frames (%.0f ms)\n",
		     static_cast<unsigned long long>(diagnostics.dropped_frames()),
		     diagnostics.dropped_milliseconds());
	return 0;
}
