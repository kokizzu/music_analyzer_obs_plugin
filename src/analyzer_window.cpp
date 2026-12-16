#include "analyzer.hpp"

#include <algorithm>
#include <cmath>

namespace mao {
namespace {

constexpr float kWindowPi = 3.14159265358979323846f;

} // namespace

std::size_t resolve_analysis_window_samples(const AnalysisSettings &settings)
{
	const uint32_t sample_rate = settings.sample_rate ? settings.sample_rate : 48000;
	std::size_t requested = 0;
	if (settings.analysis_window_samples > 0) {
		requested = settings.analysis_window_samples;
	} else {
		const float seconds = settings.analysis_window_seconds > 0.0f ?
			settings.analysis_window_seconds : static_cast<float>(kDefaultAnalysisWindowMs) / 1000.0f;
		requested = static_cast<std::size_t>(
			std::lround(static_cast<double>(sample_rate) * static_cast<double>(seconds)));
	}
	return std::clamp<std::size_t>(requested, 1, kAnalysisWindow);
}

void AnalysisEngine::rebuild_window(std::size_t window_samples)
{
	window_samples = std::clamp<std::size_t>(window_samples, 1, kAnalysisWindow);
	if (window_samples == analysis_window_samples_)
		return;

	analysis_window_samples_ = window_samples;
	window_.fill(0.0f);
	if (window_samples == 1) {
		window_[0] = 1.0f;
		return;
	}

	for (std::size_t i = 0; i < window_samples; ++i) {
		const float phase = 2.0f * kWindowPi * static_cast<float>(i) / static_cast<float>(window_samples - 1);
		window_[i] = 0.5f - 0.5f * std::cos(phase);
	}
}

} // namespace mao
