#include "../src/visualizer_renderer.cpp"

#include <cmath>
#include <cstdio>

namespace mao {
namespace {

bool near(float actual, float expected)
{
	return std::fabs(actual - expected) <= 0.001f;
}

void set_note_cell(NoteCell &cell, int midi, float level, float visual_level)
{
	cell = {};
	std::snprintf(cell.label, sizeof(cell.label), "4");
	cell.midi = midi;
	cell.level = level;
	cell.visual_level = visual_level;
	cell.active = true;
}

void expect_true(bool condition, const char *message, int *checks, int *failures)
{
	++*checks;
	if (!condition) {
		std::fprintf(stderr, "visualizer_renderer_tests: %s\n", message);
		++*failures;
	}
}

int run_visualizer_renderer_tests()
{
	int checks = 0;
	int failures = 0;
	expect_true(kDefaultVisualizerWidth == 840 && kDefaultVisualizerHeight == 440,
		    "the Complete visualizer defaults should use the compact canvas", &checks, &failures);
	expect_true(VisualizerRenderer{}.background_opacity == 112,
		    "the visualizer background default should be 20 percent lower than the prior alpha", &checks, &failures);
	expect_true(kVisualizerHeightWithVocalRow == 480,
		    "the complete layout should retain the optional vocal-row height", &checks, &failures);
	VisualizerRenderer compact_layout_renderer;
	resize_visualizer(&compact_layout_renderer, kDefaultVisualizerWidth, kDefaultVisualizerHeight);
	const VisualLayout compact_layout = visual_layout(&compact_layout_renderer);
	expect_true(compact_layout.label_x == 14 &&
			    compact_layout.stable_x + compact_layout.stable_w == kDefaultVisualizerWidth - 14,
		    "Complete layout should use a matching 14-pixel left/right content margin", &checks, &failures);

	char band[8] = {};
	format_band_percentage(band, sizeof(band), 0.0f);
	expect_true(std::strcmp(band, " 0%") == 0, "zero band percentage should use fixed width", &checks,
		    &failures);
	format_band_percentage(band, sizeof(band), 0.09f);
	expect_true(std::strcmp(band, " 9%") == 0, "single-digit band percentage should space-pad", &checks,
		    &failures);
	format_band_percentage(band, sizeof(band), 0.10f);
	expect_true(std::strcmp(band, "10%") == 0, "double-digit band percentage should not zero-pad",
		    &checks, &failures);
	format_band_percentage(band, sizeof(band), 1.0f);
	expect_true(std::strcmp(band, "MAX") == 0, "full band percentage should render as MAX", &checks,
		    &failures);

	AnalysisSnapshot tempo_snapshot;
	tempo_snapshot.tempo_debug_candidate_count = 3;
	tempo_snapshot.tempo_debug_candidates[0].bpm = 126;
	tempo_snapshot.tempo_debug_candidates[0].score = 8.0f;
	tempo_snapshot.tempo_debug_candidates[1].bpm = 63;
	tempo_snapshot.tempo_debug_candidates[1].score = 6.0f;
	tempo_snapshot.tempo_debug_candidates[2].bpm = 189;
	tempo_snapshot.tempo_debug_candidates[2].score = 4.0f;
	char bpm_candidates[64] = {};
	format_bpm_candidate_list(bpm_candidates, sizeof(bpm_candidates), tempo_snapshot);
	expect_true(std::strcmp(bpm_candidates, "CAND 126:100 63:75 189:50") == 0,
		    "BPM candidate formatter should show relative scores", &checks, &failures);
	tempo_snapshot.estimated_bpm = 126.0f;
	tempo_snapshot.bpm_confidence = kBpmDisplayConfidenceThreshold - 0.01f;
	expect_true(!has_displayable_bpm(tempo_snapshot),
		    "BPM display should hide estimates below the confidence threshold", &checks, &failures);
	tempo_snapshot.bpm_confidence = kBpmDisplayConfidenceThreshold;
	expect_true(has_displayable_bpm(tempo_snapshot),
		    "BPM display should show estimates at the confidence threshold", &checks, &failures);
	char bpm_value[16] = {};
	format_bpm_value(bpm_value, sizeof(bpm_value), tempo_snapshot);
	expect_true(std::strcmp(bpm_value, "126") == 0,
		    "BPM formatter should show a calibrated numeric estimate", &checks, &failures);
	tempo_snapshot.bpm_confidence = kBpmDisplayConfidenceThreshold - 0.01f;
	format_bpm_value(bpm_value, sizeof(bpm_value), tempo_snapshot);
	expect_true(std::strcmp(bpm_value, "--") == 0,
		    "BPM formatter should keep a withheld estimate visually unavailable", &checks, &failures);
	tempo_snapshot = {};
	format_bpm_value(bpm_value, sizeof(bpm_value), tempo_snapshot);
	expect_true(std::strcmp(bpm_value, "--") == 0,
		    "BPM formatter should show unavailable state before tempo evidence", &checks, &failures);

	expect_true(near(display_highlight_level(0.0f), 0.0f), "zero level should not highlight", &checks,
		    &failures);
	expect_true(near(display_highlight_level(0.01f), 0.04f),
		    "weak note levels should fade linearly below the full-highlight threshold", &checks, &failures);
	expect_true(near(display_highlight_level(0.125f), 0.5f),
		    "half-threshold note levels should render as half highlight", &checks, &failures);
	expect_true(near(display_highlight_level(0.25f), 1.0f),
		    "25 percent note level should render as full highlight", &checks, &failures);
	expect_true(near(display_highlight_level(1.0f), 1.0f),
		    "levels above the full-highlight threshold should clamp to full highlight", &checks, &failures);

	NoteGrid grid;
	set_note_cell(grid.rows[0][0], 40, 0.90f, 0.90f);
	set_note_cell(grid.rows[0][1], 52, 0.80f, 0.80f);
	char current_note[8] = {};
	expect_true(current_note_label(grid, current_note, sizeof(current_note)) &&
			    std::strcmp(current_note, "E") == 0,
		    "bass and vocal chord fields should use the strongest current note label", &checks, &failures);
	expect_true(near(guitar_note_grid_midi_level(grid, 52), 0.80f * kGuitarUpperPitchClassShadowScale),
		    "guitar upper same-pitch marker should be softened but still visible", &checks, &failures);
	expect_true(display_highlight_level(guitar_note_grid_midi_level(grid, 52)) >= 1.0f,
		    "strong guitar upper same-pitch marker should still render at full brightness", &checks,
		    &failures);

	NoteGrid malformed_grid;
	NoteCell &malformed_cell = malformed_grid.rows[0][0];
	std::memset(malformed_cell.label, 'X', sizeof(malformed_cell.label));
	malformed_cell.midi = 60;
	malformed_cell.level = 1.0f;
	malformed_cell.visual_level = 1.0f;
	malformed_cell.active = true;
	set_note_cell(malformed_grid.rows[0][1], 62, 0.70f, 0.70f);
	current_note[0] = '\0';
	expect_true(current_note_label(malformed_grid, current_note, sizeof(current_note)) &&
			    std::strcmp(current_note, "D") == 0,
		    "unterminated note-cell labels must not be selected or read past their fixed buffer", &checks,
		    &failures);

	NoteCell stray_label_cell = {};
	std::snprintf(stray_label_cell.label, sizeof(stray_label_cell.label), "SNARE");
	stray_label_cell.midi = 71;
	stray_label_cell.active = true;
	char octave_label[2] = {};
	expect_true(note_cell_octave_label(stray_label_cell, octave_label, sizeof(octave_label)) &&
			    std::strcmp(octave_label, "4") == 0,
		    "note cells should render their MIDI octave instead of stray text", &checks, &failures);

	DrumState bass_drum = {};
	std::snprintf(bass_drum.label, sizeof(bass_drum.label), "BASS DRUM");
	expect_true(std::strcmp(drum_display_label(bass_drum), "BASS") == 0,
		    "the kick drum display label should be shortened to BASS", &checks, &failures);

	InstrumentState crowded_chord = {};
	std::snprintf(crowded_chord.label, sizeof(crowded_chord.label), "Cmaj7=C6=Cadd9=unwanted-long-alias");
	char compact_chord[7] = {};
	compact_instrument_chord_label(compact_chord, sizeof(compact_chord), crowded_chord.label,
				       sizeof(crowded_chord.label));
	expect_true(std::strcmp(compact_chord, "Cmaj7") == 0,
		    "instrument chord display must show only its first six-character candidate", &checks, &failures);
	crowded_chord.confidence = kInstrumentChordDisplayConfidenceThreshold - 0.01f;
	expect_true(!has_displayable_instrument_chord(crowded_chord),
		    "low-confidence keyboard and guitar chords must not replace the primary display", &checks,
		    &failures);
	crowded_chord.confidence = kInstrumentChordDisplayConfidenceThreshold;
	expect_true(has_displayable_instrument_chord(crowded_chord),
		    "primary chord display should retain candidates at the confidence floor", &checks, &failures);
	VisualizerRenderer uncertainty_renderer;
	resize_visualizer(&uncertainty_renderer, 960, 540);
	fill_rect(&uncertainty_renderer, 0, 0, static_cast<int>(uncertainty_renderer.width),
		  static_cast<int>(uncertainty_renderer.height),
		  Color{0, 0, 0, 255});
	crowded_chord.uncertain = true;
	draw_instrument_chord_text(&uncertainty_renderer, 100, 100, crowded_chord, 2, kWhiteTextColor);
	bool uncertainty_marker_visible = false;
	for (int y = 100; y < 114; ++y) {
		for (int x = 172; x < 182; ++x) {
			const std::size_t pixel = (static_cast<std::size_t>(y) * uncertainty_renderer.width +
						   static_cast<std::size_t>(x)) * 4;
			if (uncertainty_renderer.pixels[pixel] == kChordUncertaintyColor.r &&
			    uncertainty_renderer.pixels[pixel + 1] == kChordUncertaintyColor.g &&
			    uncertainty_renderer.pixels[pixel + 2] == kChordUncertaintyColor.b)
				uncertainty_marker_visible = true;
		}
	}
	expect_true(uncertainty_marker_visible,
		    "retained chord labels should render a yellow uncertainty marker in the chord column", &checks,
		    &failures);
	AnalysisSnapshot uncertain_heading_snapshot;
	uncertain_heading_snapshot.global_chord.uncertain = true;
	expect_true(std::strcmp(global_chord_heading(uncertain_heading_snapshot), "CHORD?") == 0,
		    "global chord evidence uncertainty should mark the chord heading", &checks, &failures);
	uncertain_heading_snapshot.global_chord.uncertain = false;
	expect_true(std::strcmp(global_chord_heading(uncertain_heading_snapshot), "CHORD") == 0,
		    "resolved global chord evidence should keep the plain chord heading", &checks, &failures);
	VisualizerRenderer global_uncertainty_renderer;
	global_uncertainty_renderer.layout_mode = VisualizerLayoutMode::Complete;
	resize_visualizer(&global_uncertainty_renderer, 960, 540);
	AnalysisSnapshot global_uncertainty_snapshot;
	global_uncertainty_snapshot.audio_seen = true;
	global_uncertainty_snapshot.sequence = 1;
	std::snprintf(global_uncertainty_snapshot.global_chord.label,
		      sizeof(global_uncertainty_snapshot.global_chord.label), "C");
	global_uncertainty_snapshot.global_chord.confidence = 0.80f;
	global_uncertainty_snapshot.global_chord.uncertain = true;
	render_visualizer(&global_uncertainty_renderer, global_uncertainty_snapshot, 0.0f);
	const VisualLayout uncertainty_layout = visual_layout(&global_uncertainty_renderer);
	const int uncertainty_heading_y = 164 + kCompleteContentShiftY + 22;
	bool global_heading_marker_visible = false;
	for (int y = uncertainty_heading_y; y < uncertainty_heading_y + 14; ++y) {
		for (int x = uncertainty_layout.chord_x + 60; x < uncertainty_layout.chord_x + 70; ++x) {
			const std::size_t pixel = (static_cast<std::size_t>(y) * global_uncertainty_renderer.width +
						   static_cast<std::size_t>(x)) * 4;
			if (global_uncertainty_renderer.pixels[pixel] == kChordUncertaintyColor.r &&
			    global_uncertainty_renderer.pixels[pixel + 1] == kChordUncertaintyColor.g &&
			    global_uncertainty_renderer.pixels[pixel + 2] == kChordUncertaintyColor.b)
				global_heading_marker_visible = true;
		}
	}
	expect_true(global_heading_marker_visible,
		    "Complete layout should render the global chord uncertainty question mark", &checks,
		    &failures);
	crowded_chord.uncertain = false;
	std::memset(crowded_chord.label, 'X', sizeof(crowded_chord.label));
	compact_instrument_chord_label(compact_chord, sizeof(compact_chord), crowded_chord.label,
				       sizeof(crowded_chord.label));
	expect_true(compact_chord[0] == '\0',
		    "unterminated instrument chord labels must not be rendered or read past their fixed buffer", &checks,
		    &failures);

	NoteGrid piano_grid;
	set_note_cell(piano_grid.rows[0][0], 60, 0.90f, 0.90f);
	set_note_cell(piano_grid.rows[0][1], 72, 0.80f, 0.80f);
	expect_true(near(piano_key_level(piano_grid, 72), 0.80f * kPianoUpperPitchClassShadowScale),
		    "piano upper same-pitch marker should be softened but still visible", &checks, &failures);
	expect_true(display_highlight_level(piano_key_level(piano_grid, 72)) >= 1.0f,
		    "strong piano upper same-pitch marker should still render at full brightness", &checks,
		    &failures);

	VisualizerRenderer renderer;
	expect_true(!renderer.show_vocal_row,
		    "the Vocal row should be opt-in in the compact default layout", &checks, &failures);
	renderer.show_vocal_row = true;
	renderer.layout_mode = VisualizerLayoutMode::Complete;
	expect_true(!kEnableOtherRendering,
		    "OTHERS must remain disabled by the global renderer gate", &checks, &failures);
	resize_visualizer(&renderer, 960, 540);
	AnalysisSnapshot snapshot;
	snapshot.audio_seen = true;
	snapshot.rms = 0.10f;
	snapshot.sequence = 1;
	set_note_cell(snapshot.keyboard_notes.rows[0][0], 60, 0.95f, 0.10f);
	render_visualizer(&renderer, snapshot, 0.0f);
	expect_true(renderer.stable_labels[StableKeyboard].label[0] == '\0',
		    "visually suppressed note should not populate sustain", &checks, &failures);

	snapshot.sequence = 2;
	set_note_cell(snapshot.keyboard_notes.rows[0][4], 64, 0.62f, 0.62f);
	render_visualizer(&renderer, snapshot, 0.0f);
	expect_true(std::strcmp(renderer.stable_labels[StableKeyboard].label, "E") == 0,
		    "sustain should prefer rendered confidence over raw level", &checks, &failures);

	snapshot.sequence = 3;
	snapshot.keyboard_notes = {};
	render_visualizer(&renderer, snapshot, 0.0f);
	expect_true(std::strcmp(renderer.stable_labels[StableKeyboard].label, "E") == 0,
		    "the key display should retain its last confirmed value between detections", &checks, &failures);

	snapshot.sequence = 4;
	snapshot.keyboard_notes = {};
	set_note_cell(snapshot.bass_notes.rows[0][0], 40, 0.62f, 0.62f);
	set_note_cell(snapshot.vocal_notes.rows[0][0], 57, 0.62f, 0.62f);
	render_visualizer(&renderer, snapshot, 0.0f);
	expect_true(std::strcmp(renderer.stable_labels[StableBass].label, "E") == 0,
		    "the bass KEY display should capture its current note", &checks, &failures);
	expect_true(std::strcmp(renderer.stable_labels[StableVocal].label, "A") == 0,
		    "the vocal KEY display should capture its current note", &checks, &failures);

	snapshot.sequence = 5;
	snapshot.bass_notes = {};
	snapshot.vocal_notes = {};
	render_visualizer(&renderer, snapshot, 0.0f);
	expect_true(std::strcmp(renderer.stable_labels[StableBass].label, "E") == 0,
		    "the bass KEY display should retain its last confirmed value between detections", &checks,
		    &failures);
	expect_true(std::strcmp(renderer.stable_labels[StableVocal].label, "A") == 0,
		    "the vocal KEY display should retain its last confirmed value between detections", &checks,
		    &failures);

	snapshot.sequence = 6;
	snapshot.rms = 0.0f;
	render_visualizer(&renderer, snapshot, 0.0f);
	expect_true(renderer.stable_labels[StableKeyboard].label[0] == '\0',
		    "silence should clear the retained key display", &checks, &failures);
	expect_true(renderer.stable_labels[StableBass].label[0] == '\0' &&
			    renderer.stable_labels[StableVocal].label[0] == '\0',
		    "silence should clear retained bass and vocal KEY displays", &checks, &failures);

	VisualizerRenderer drum_renderer;
	AnalysisSnapshot drum_snapshot;
	drum_snapshot.sequence = 1;
	drum_snapshot.drums[0].level = 0.70f;
	append_visualizer_drum_hits(&drum_renderer, drum_snapshot);
	expect_true(!drum_renderer.drum_history[0].back().is_peak,
		    "a rising drum bar must wait for a confirmed crest before turning white", &checks, &failures);
	drum_snapshot.sequence = 2;
	append_visualizer_drum_hits(&drum_renderer, drum_snapshot);
	expect_true(!drum_renderer.drum_history[0].back().is_peak,
		    "an equal-height subsequent drum frame must remain orange", &checks, &failures);
	drum_snapshot.sequence = 3;
	drum_snapshot.drums[0].level = 0.66f;
	append_visualizer_drum_hits(&drum_renderer, drum_snapshot);
	expect_true(drum_renderer.drum_history[0].front().is_peak,
		    "the first lower drum bar must colour the preceding highest bar white", &checks, &failures);
	expect_true(!drum_renderer.drum_history[0].back().is_peak,
		    "the first lower drum bar must remain orange while the trough is tracked", &checks, &failures);
	drum_snapshot.sequence = 4;
	drum_snapshot.drums[0].level = 0.50f;
	append_visualizer_drum_hits(&drum_renderer, drum_snapshot);
	expect_true(!drum_renderer.drum_history[0].back().is_peak,
		    "the lower follow-up drum bar must remain orange", &checks, &failures);
	drum_snapshot.sequence = 5;
	drum_snapshot.drums[0].level = 0.72f;
	append_visualizer_drum_hits(&drum_renderer, drum_snapshot);
	drum_snapshot.sequence = 6;
	drum_snapshot.drums[0].level = 0.58f;
	append_visualizer_drum_hits(&drum_renderer, drum_snapshot);
	expect_true(drum_renderer.drum_history[0][4].is_peak,
		    "a later rise followed by a fall must colour that new crest white", &checks, &failures);

	if (failures != 0)
		return 1;

	std::printf("visualizer_renderer_tests: %d checks passed\n", checks);
	return 0;
}

} // namespace
} // namespace mao

int main()
{
	return mao::run_visualizer_renderer_tests();
}
