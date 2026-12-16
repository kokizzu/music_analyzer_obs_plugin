#define NOMINMAX
#include <windows.h>
#include "windows_input_capture.hpp"
#include <cmath>
#include <cstdint>

int main()
{
	WindowsInputCapture input;
	uint32_t rate = 48000;
	if (input.open("__nonexistent_capture_endpoint_for_test__", rate, false)) return 1;
	if (rate != 48000) return 6; // Failed native opens must preserve SDL fallback's requested rate.
	uint64_t first_attempt_dropped_frames = 0;
	for (int attempt = 0; attempt < 2; ++attempt) {
		if (!input.open("", rate, false)) return 2;
		uint64_t frames = 0;
		std::vector<float> samples;
		for (int tick = 0; tick < 100; ++tick) {
			std::this_thread::sleep_for(std::chrono::milliseconds(20));
			if (attempt == 0 && tick < 25)
				continue; // Simulate a 500 ms stalled consumer against the 250 ms queue.
			input.drain(samples);
			for (float value : samples) if (!std::isfinite(value)) return 3;
			frames += samples.size();
			if (input.failed()) return 4;
		}
		const uint64_t dropped_frames = input.dropped_samples();
		const double dropped_ms = input.dropped_duration_microseconds() / 1000.0;
		const uint64_t reconnects = input.reconnects();
		if (attempt == 0) {
			first_attempt_dropped_frames = dropped_frames;
			if (dropped_frames == 0 || std::fabs(dropped_ms - 1000.0 * dropped_frames / rate) > 1.0)
				return 7;
		} else if (dropped_frames < first_attempt_dropped_frames || reconnects != 0) {
			return 8;
		}
		input.close();
		std::printf("native capture attempt=%d rate=%u frames=%llu dropped_frames=%llu dropped_ms=%.3f reconnects=%llu\n",
			    attempt, rate, static_cast<unsigned long long>(frames),
			    static_cast<unsigned long long>(dropped_frames), dropped_ms,
			    static_cast<unsigned long long>(reconnects));
		if (frames < rate) return 5;
	}
	return 0;
}
