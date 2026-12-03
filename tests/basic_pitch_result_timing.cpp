#include "basic_pitch_result_timing.hpp"
#include <cstdio>

int main()
{
	int checks = 0, failures = 0;
	auto expect = [&](bool value) { ++checks; if (!value) ++failures; };
	mao::BasicPitchResultTiming timing;
	expect(!timing.age_ms(1, 32000, 16000, 1000));
	expect(timing.record(1, 32000, 1000));
	expect(timing.age_ms(1, 33600, 16000, 1050) == 100.0);
	expect(timing.age_ms(1, 40000, 16000, 1500) == 500.0);
	expect(!timing.age_ms(1, 40001, 16000, 1500));
	// Idle/stalled processing cannot keep an old result fresh on sample age alone.
	expect(!timing.age_ms(1, 32000, 16000, 1501));
	expect(!timing.age_ms(1, 31999, 16000, 1050));
	expect(!timing.age_ms(1, 33600, 16000, 999));
	expect(!timing.age_ms(1, 33600, 0, 1050));
	expect(!timing.record(1, 40000, 1100));
	expect(!timing.record(2, 31999, 1100));
	expect(!timing.record(2, 33600, 999));
	expect(timing.record(2, 33600, 1100));
	expect(timing.age_ms(2, 34400, 16000, 1150) == 50.0);
	for (uint64_t i = 3; i <= 17; ++i)
		expect(timing.record(i, 33600 + i * 1600, 1100 + i * 100));
	expect(!timing.age_ms(1, 60800, 16000, 2800));
	expect(timing.age_ms(17, 60800, 16000, 2800) == 0.0);
	timing.reset();
	expect(!timing.age_ms(17, 60800, 16000, 2800));
	// Worker sequences may continue increasing after context reset; clocks restart.
	expect(timing.record(18, 1600, 10));
	expect(timing.age_ms(18, 3200, 16000, 110) == 100.0);
	std::printf("basic_pitch_result_timing: %d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
