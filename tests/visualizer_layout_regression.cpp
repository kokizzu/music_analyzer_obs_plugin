#include "visualizer_renderer.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {

void copy_text(char *destination, std::size_t size, const char *source)
{
	std::snprintf(destination, size, "%s", source);
}

mao::AnalysisSnapshot sample_snapshot()
{
	mao::AnalysisSnapshot snapshot;
	snapshot.audio_seen = true;
	snapshot.sequence = 7;
	snapshot.rms = 0.18f;
	snapshot.low_energy = 0.34f;
	snapshot.mid_energy = 0.48f;
	snapshot.high_energy = 0.28f;
	snapshot.estimated_bpm = 124.0f;
	snapshot.bpm_confidence = 0.84f;
	copy_text(snapshot.source, sizeof(snapshot.source), "OBS MIX");
	copy_text(snapshot.root_candidates, sizeof(snapshot.root_candidates), "C 71%");
	copy_text(snapshot.root.label, sizeof(snapshot.root.label), "C");
	copy_text(snapshot.global_chord.label, sizeof(snapshot.global_chord.label), "C");
	copy_text(snapshot.keyboard.label, sizeof(snapshot.keyboard.label), "C4 E4 G4");
	copy_text(snapshot.guitar.label, sizeof(snapshot.guitar.label), "C3 G3");
	copy_text(snapshot.bass.label, sizeof(snapshot.bass.label), "C2");
	copy_text(snapshot.other.label, sizeof(snapshot.other.label), "G4");
	for (auto &drum : snapshot.drums)
		copy_text(drum.label, sizeof(drum.label), "DRUM");
	snapshot.bass.confidence = 0.8f;
	snapshot.keyboard.confidence = 0.8f;
	snapshot.guitar.confidence = 0.7f;
	snapshot.other.confidence = 0.5f;
	snapshot.root.confidence = 0.71f;
	snapshot.global_chord.confidence = 0.84f;
	snapshot.drums[mao::Kick].level = 0.9f;
	snapshot.drums[mao::Kick].active = true;
	snapshot.drums[mao::Snare].level = 0.5f;
	snapshot.drums[mao::Snare].active = true;
	return snapshot;
}

bool render_case(mao::VisualizerLayoutMode mode, uint32_t width, uint32_t height)
{
	mao::VisualizerRenderer renderer;
	renderer.layout_mode = mode;
	mao::resize_visualizer(&renderer, width, height);
	if (renderer.width != width || renderer.height != height)
		return false;
	mao::render_visualizer(&renderer, sample_snapshot(), 0.0f);
	if (renderer.pixels.size() != static_cast<std::size_t>(width) * height * 4)
		return false;
	std::size_t bright_pixels = 0;
	for (std::size_t index = 0; index + 3 < renderer.pixels.size(); index += 4) {
		if (renderer.pixels[index] > 64 || renderer.pixels[index + 1] > 64 || renderer.pixels[index + 2] > 64)
			++bright_pixels;
	}
	return bright_pixels > 100;
}

} // namespace

int main()
{
	const struct Case {
		mao::VisualizerLayoutMode mode;
		uint32_t width;
		uint32_t height;
	} cases[] = {
		{mao::VisualizerLayoutMode::Complete, 840, 440},
		{mao::VisualizerLayoutMode::Complete, 1280, 720},
		{mao::VisualizerLayoutMode::Complete, 1920, 1080},
		{mao::VisualizerLayoutMode::BassGuitar, 960, 420},
		{mao::VisualizerLayoutMode::BassGuitar, 1280, 720},
		{mao::VisualizerLayoutMode::BassGuitar, 1920, 1080},
	};
	for (const auto &test : cases) {
		if (!render_case(test.mode, test.width, test.height)) {
			std::fprintf(stderr, "visualizer layout render failed: mode=%d size=%ux%u\n",
				     static_cast<int>(test.mode), test.width, test.height);
			return 1;
		}
	}
	std::printf("visualizer layout render: ok cases=%zu\n", sizeof(cases) / sizeof(cases[0]));
	return 0;
}
