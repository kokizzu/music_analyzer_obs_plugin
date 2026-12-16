#include "visualizer_renderer.hpp"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {

std::vector<uint8_t> render_keyboard_note(float level, uint32_t width = 840, uint32_t height = 480)
{
	mao::VisualizerRenderer visualizer;
	mao::AnalysisSnapshot snapshot;
	mao::NoteCell cell;
	cell.active = true;
	cell.midi = 60;
	cell.level = level;
	cell.visual_level = level;
	snapshot.keyboard_notes.cells[0] = cell;
	for (auto &row : snapshot.keyboard_notes.rows)
		row[0] = cell;
	mao::resize_visualizer(&visualizer, width, height);
	mao::render_visualizer(&visualizer, snapshot, 0.0f);
	return visualizer.pixels;
}

std::vector<uint8_t> render_guitar_note(float level, uint32_t width = 840, uint32_t height = 480)
{
	mao::VisualizerRenderer visualizer;
	mao::AnalysisSnapshot snapshot;
	mao::NoteCell cell;
	cell.active = true;
	cell.midi = 60;
	cell.level = level;
	cell.visual_level = level;
	snapshot.guitar_notes.cells[0] = cell;
	for (auto &row : snapshot.guitar_notes.rows)
		row[0] = cell;
	mao::resize_visualizer(&visualizer, width, height);
	mao::render_visualizer(&visualizer, snapshot, 0.0f);
	return visualizer.pixels;
}

std::vector<uint8_t> render_vocal_note(bool show_vocal_row)
{
	mao::VisualizerRenderer visualizer;
	visualizer.show_vocal_row = show_vocal_row;
	mao::AnalysisSnapshot snapshot;
	mao::NoteCell cell;
	cell.active = true;
	cell.midi = 69;
	cell.level = 0.25f;
	cell.visual_level = 0.25f;
	snapshot.vocal_notes.cells[0] = cell;
	for (auto &row : snapshot.vocal_notes.rows)
		row[0] = cell;
	mao::resize_visualizer(&visualizer, 840, 480);
	mao::render_visualizer(&visualizer, snapshot, 0.0f);
	return visualizer.pixels;
}

std::vector<uint8_t> render_key_mode_label(bool available, bool ambiguous)
{
	mao::VisualizerRenderer visualizer;
	mao::AnalysisSnapshot snapshot;
	snapshot.root_candidates[0] = '\0';
	snapshot.key_mode.available = available;
	snapshot.key_mode.ambiguous = ambiguous;
	snapshot.key_mode.tonic_pitch_class = 0;
	snapshot.key_mode.mode = mao::KeyMode::Major;
	snapshot.key_mode.alternate_tonic_pitch_class = 9;
	snapshot.key_mode.alternate_mode = mao::KeyMode::Minor;
	snapshot.key_mode.confidence = ambiguous ? 0.08f : 0.82f;
	mao::resize_visualizer(&visualizer, 840, 480);
	mao::render_visualizer(&visualizer, snapshot, 0.0f);
	return visualizer.pixels;
}

int pixel_delta(const std::vector<uint8_t> &a, const std::vector<uint8_t> &b, std::size_t offset)
{
	return std::abs(static_cast<int>(a[offset]) - static_cast<int>(b[offset])) +
		std::abs(static_cast<int>(a[offset + 1]) - static_cast<int>(b[offset + 1])) +
		std::abs(static_cast<int>(a[offset + 2]) - static_cast<int>(b[offset + 2]));
}

std::size_t count_changed_pixels(const std::vector<uint8_t> &a, const std::vector<uint8_t> &b)
{
	assert(a.size() == b.size());
	std::size_t changed = 0;
	for (std::size_t offset = 0; offset + 3 < a.size(); offset += 4)
		changed += pixel_delta(a, b, offset) != 0 ? 1 : 0;
	return changed;
}

} // namespace

int main()
{
	const auto baseline = render_keyboard_note(0.0f);
	const auto dim = render_keyboard_note(0.10f);
	const auto full = render_keyboard_note(0.25f);
	assert(baseline.size() == dim.size());
	assert(dim.size() == full.size());

	std::size_t probe = 0;
	int strongest_delta = 0;
	for (std::size_t offset = 0; offset + 3 < full.size(); offset += 4) {
		const int delta = pixel_delta(full, baseline, offset);
		if (delta > strongest_delta) {
			strongest_delta = delta;
			probe = offset;
		}
	}
	assert(strongest_delta > 20);
	assert(pixel_delta(full, baseline, probe) > pixel_delta(dim, baseline, probe));
	std::cout << "visualizer_renderer: 25% keyboard highlight reaches full normalized intensity\n";

	const auto key_hidden = render_key_mode_label(false, false);
	const auto key_confident = render_key_mode_label(true, false);
	const auto key_ambiguous = render_key_mode_label(true, true);
	assert(count_changed_pixels(key_hidden, key_confident) > 0);
	assert(count_changed_pixels(key_hidden, key_ambiguous) > 0);
	assert(count_changed_pixels(key_confident, key_ambiguous) > 0);
	std::cout << "visualizer_renderer: confident and ambiguous key estimates are visible and distinct\n";

	const auto guitar_baseline = render_guitar_note(0.0f);
	const auto guitar_dim = render_guitar_note(0.10f);
	const auto guitar_full = render_guitar_note(0.25f);
	assert(guitar_baseline.size() == guitar_dim.size());
	assert(guitar_dim.size() == guitar_full.size());
	std::size_t guitar_probe = 0;
	int guitar_strongest_delta = 0;
	for (std::size_t offset = 0; offset + 3 < guitar_full.size(); offset += 4) {
		const int delta = pixel_delta(guitar_full, guitar_baseline, offset);
		if (delta > guitar_strongest_delta) {
			guitar_strongest_delta = delta;
			guitar_probe = offset;
		}
	}
	assert(guitar_strongest_delta > 20);
	assert(pixel_delta(guitar_full, guitar_baseline, guitar_probe) >
	       pixel_delta(guitar_dim, guitar_baseline, guitar_probe));
	std::cout << "visualizer_renderer: 25% guitar highlight reaches full normalized intensity\n";

	mao::VisualizerRenderer default_visualizer;
	assert(!default_visualizer.show_vocal_row);
	assert(mao::kDefaultVisualizerHeight == 440);
	assert(mao::kVisualizerHeightWithVocalRow == 480);
	mao::AnalysisSettings default_settings;
	assert(!default_settings.enable_vocal_detection);
	assert(!default_settings.enable_other_detection);
	const auto compact = render_keyboard_note(0.25f, mao::kDefaultVisualizerWidth,
						  mao::kDefaultVisualizerHeight);
	assert(compact.size() == static_cast<std::size_t>(mao::kDefaultVisualizerWidth) *
					 static_cast<std::size_t>(mao::kDefaultVisualizerHeight) * 4);
	std::size_t compact_pixels = 0;
	for (std::size_t offset = 0; offset + 3 < compact.size(); offset += 4)
		if (compact[offset] != 9 || compact[offset + 1] != 13 || compact[offset + 2] != 19)
			++compact_pixels;
	assert(compact_pixels > 100);
	const auto vocal_hidden = render_vocal_note(false);
	const auto vocal_visible = render_vocal_note(true);
	assert(vocal_hidden.size() == vocal_visible.size());
	std::size_t changed_pixels = 0;
	for (std::size_t offset = 0; offset + 3 < vocal_hidden.size(); offset += 4) {
		if (pixel_delta(vocal_hidden, vocal_visible, offset) > 0)
			++changed_pixels;
	}
	assert(changed_pixels > 100);
	std::cout << "visualizer_renderer: vocal matrix is opt-in and hidden by default\n";

	mao::VisualizerRenderer dirty_visualizer;
	mao::AnalysisSnapshot dirty_snapshot;
	dirty_snapshot.sequence = 1;
	dirty_snapshot.audio_seen = true;
	dirty_snapshot.rms = 0.10f;
	mao::resize_visualizer(&dirty_visualizer, 840, 480);
	mao::render_visualizer(&dirty_visualizer, dirty_snapshot, 0.0f);
	assert(dirty_visualizer.render_count == 1);
	mao::render_visualizer(&dirty_visualizer, dirty_snapshot, 0.04f);
	assert(dirty_visualizer.render_count == 1);
	mao::render_visualizer(&dirty_visualizer, dirty_snapshot, 0.12f);
	assert(dirty_visualizer.render_count == 2);
	dirty_snapshot.sequence = 2;
	mao::render_visualizer(&dirty_visualizer, dirty_snapshot, 0.12f);
	assert(dirty_visualizer.render_count == 3);
	std::cout << "visualizer_renderer: unchanged snapshots skip redundant pixel redraws\n";
}
