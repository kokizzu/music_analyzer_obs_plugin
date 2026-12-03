#include "audacious_overlay.hpp"
#include "visualizer_renderer.hpp"
#include <cassert>
#include <iostream>

int main()
{
	mao::AnalysisSnapshot snapshot{};
	snapshot.sequence = 1;
	snapshot.audio_seen = true;
	mao::VisualizerRenderer reused, fresh;
	mao::render_visualizer_with_audacious_title(&reused, snapshot, 0.0f, "OLD WIDE TITLE TO BE CLEARED", 0.0f);
	mao::render_visualizer_with_audacious_title(&reused, snapshot, 0.0f, "New", 0.0f);
	mao::render_visualizer_with_audacious_title(&fresh, snapshot, 0.0f, "New", 0.0f);
	assert(reused.pixels == fresh.pixels && "Old title pixels survive cached analyzer redraw");
	const auto once = fresh.pixels;
	mao::render_visualizer_with_audacious_title(&fresh, snapshot, 0.0f, "New", 0.0f);
	assert(fresh.pixels == once && "Repeated title alpha blending changes pixels");
	const std::string long_title = "A long scrolling title with 日本語 and enough characters to cross the title area multiple times";
	for (int frame = 0; frame < 30; ++frame) {
		mao::VisualizerRenderer reference;
		const float time = frame * 0.1f;
		mao::render_visualizer_with_audacious_title(&reused, snapshot, 0.0f, long_title, time);
		mao::render_visualizer_with_audacious_title(&reference, snapshot, 0.0f, long_title, time);
		assert(reused.pixels == reference.pixels && "Scrolling title leaves trails");
	}
	std::cout << "Audacious cached redraw/title-change/scroll pixel tests passed\n";
}
