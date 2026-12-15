#include "standalone_latency.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <limits>

static bool near(double left, double right)
{
	return std::fabs(left - right) <= 1.0e-9;
}

int main()
{
	mao::BoundedLatencySummary window;
	if (window.summarize().total_samples != 0) {
		std::fprintf(stderr, "empty latency window reported samples\n");
		return 1;
	}
	for (double sample : std::array<double, 3>{0.1, 0.2, 0.3})
		window.record(sample);
	auto summary = window.summarize();
	if (summary.total_samples != 3 || summary.retained_samples != 3 ||
	    !near(summary.p50_ms, 0.2) || !near(summary.p95_ms, 0.3) ||
	    !near(summary.p99_ms, 0.3) || !near(summary.max_ms, 0.3)) {
		std::fprintf(stderr, "latency percentiles are incorrect for a short window\n");
		return 1;
	}
	window.reset();
	for (int sample = 0; sample < 100; ++sample)
		window.record(sample);
	summary = window.summarize();
	if (summary.total_samples != 100 || summary.retained_samples != mao::BoundedLatencySummary::kCapacity ||
	    !near(summary.p50_ms, 67.0) || !near(summary.p95_ms, 96.0) ||
	    !near(summary.p99_ms, 99.0) || !near(summary.max_ms, 99.0)) {
		std::fprintf(stderr, "latency window was not bounded to its newest samples\n");
		return 1;
	}
	window.record(-1.0);
	window.record(std::numeric_limits<double>::quiet_NaN());
	if (window.summarize().total_samples != 100) {
		std::fprintf(stderr, "invalid latency samples were accepted\n");
		return 1;
	}
	window.reset();
	if (window.summarize().total_samples != 0) {
		std::fprintf(stderr, "latency reset retained previous samples\n");
		return 1;
	}
	std::printf("standalone latency: bounded rolling percentiles passed\n");
	return 0;
}
