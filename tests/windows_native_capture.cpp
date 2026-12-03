#define NOMINMAX
#include <windows.h>
#include "windows_input_capture.hpp"

int main()
{
	WindowsInputCapture input;
	uint32_t rate = 48000;
	if (input.open("__nonexistent_capture_endpoint_for_test__", rate, false)) return 1;
	if (rate != 48000) return 6; // Failed native opens must preserve SDL fallback's requested rate.
	for (int attempt = 0; attempt < 2; ++attempt) {
		if (!input.open("", rate, false)) return 2;
		uint64_t frames = 0;
		std::vector<float> samples;
		for (int tick = 0; tick < 100; ++tick) {
			std::this_thread::sleep_for(std::chrono::milliseconds(20));
			input.drain(samples);
			for (float value : samples) if (!std::isfinite(value)) return 3;
			frames += samples.size();
			if (input.failed()) return 4;
		}
		input.close();
		std::printf("native capture attempt=%d rate=%u frames=%llu\n", attempt, rate, static_cast<unsigned long long>(frames));
		if (frames < rate) return 5;
	}
	return 0;
}
