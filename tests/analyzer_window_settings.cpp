#include "analyzer.hpp"

#include <cstdio>

int main()
{
	int checks = 0;
	int failures = 0;
	const auto expect = [&](bool condition, const char *message) {
		++checks;
		if (!condition) {
			++failures;
			std::fprintf(stderr, "analyzer window settings: %s\n", message);
		}
	};

	mao::AnalysisSettings settings;
	expect(mao::resolve_analysis_window_samples(settings) == 4800,
		"default window should be 100 ms at 48 kHz");
	settings.sample_rate = 44100;
	expect(mao::resolve_analysis_window_samples(settings) == 4410,
		"default window should scale with sample rate");
	settings.analysis_window_seconds = 0.05f;
	settings.sample_rate = 32000;
	expect(mao::resolve_analysis_window_samples(settings) == 1600,
		"seconds setting should determine the requested size");
	settings.analysis_window_samples = 1234;
	expect(mao::resolve_analysis_window_samples(settings) == 1234,
		"explicit sample count should take precedence");
	settings.analysis_window_samples = mao::kAnalysisWindow + 1;
	expect(mao::resolve_analysis_window_samples(settings) == mao::kAnalysisWindow,
		"explicit sample count should clamp to the analyzer capacity");
	settings.analysis_window_samples = 0;
	settings.analysis_window_seconds = 0.0f;
	settings.sample_rate = 0;
	expect(mao::resolve_analysis_window_samples(settings) == 4800,
		"invalid rate and duration should use the defaults");
	settings.analysis_window_seconds = 0.000001f;
	expect(mao::resolve_analysis_window_samples(settings) == 1,
		"subsample windows should clamp to one sample");

	if (failures != 0)
		return 1;
	std::printf("analyzer window settings: %d checks passed\n", checks);
	return 0;
}
