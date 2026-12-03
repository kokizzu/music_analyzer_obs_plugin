#pragma once
#include <string>

namespace mao {

struct AnalysisSnapshot;
struct VisualizerRenderer;

// Explicit title/time entry point for deterministic rendering and regressions.
void render_visualizer_with_audacious_title(VisualizerRenderer *visualizer, const AnalysisSnapshot &snapshot,
                                           float snapshot_age, const std::string &title, float scroll_seconds);

void render_visualizer_with_audacious(VisualizerRenderer *visualizer, const AnalysisSnapshot &snapshot,
                                      float snapshot_age);

} // namespace mao
