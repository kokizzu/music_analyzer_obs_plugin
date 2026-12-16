#pragma once

#include "analyzer.hpp"

namespace mao {

bool contains_case_insensitive(const char *text, const char *needle);
AnalysisInputMode infer_input_mode_from_source(const char *source_name);
AnalysisInputMode single_family_hint_from_source(const char *source_name);
AnalysisInputMode resolve_input_mode(const AnalysisSettings &settings, const char *source_name);
bool is_monophonic_other_track_source(const char *source_name);

} // namespace mao
