#include "analyzer_input_mode.hpp"

#include <cctype>
#include <cstring>

namespace mao {

bool contains_case_insensitive(const char *text, const char *needle)
{
	if (!text || !needle || !*needle)
		return false;

	const std::size_t needle_len = std::strlen(needle);
	for (const char *cursor = text; *cursor; ++cursor) {
		std::size_t matched = 0;
		while (matched < needle_len && cursor[matched]) {
			const unsigned char lhs = static_cast<unsigned char>(cursor[matched]);
			const unsigned char rhs = static_cast<unsigned char>(needle[matched]);
			if (std::tolower(lhs) != std::tolower(rhs))
				break;
			++matched;
		}
		if (matched == needle_len)
			return true;
	}
	return false;
}

AnalysisInputMode infer_input_mode_from_source(const char *source_name)
{
	// Check specific non-bass instrument families before the generic "bass"
	// token. Names such as Bass Clarinet and Bass Trombone are Other sources,
	// not bass guitar/contrabass inputs.
	if (contains_case_insensitive(source_name, "synth") || contains_case_insensitive(source_name, "brass") ||
	    contains_case_insensitive(source_name, "horn") || contains_case_insensitive(source_name, "trumpet") ||
	    contains_case_insensitive(source_name, "trombone") || contains_case_insensitive(source_name, "tuba") ||
	    contains_case_insensitive(source_name, "flute") || contains_case_insensitive(source_name, "clarinet") ||
	    contains_case_insensitive(source_name, "oboe") || contains_case_insensitive(source_name, "bassoon") ||
	    contains_case_insensitive(source_name, "sax") || contains_case_insensitive(source_name, "violin") ||
	    contains_case_insensitive(source_name, "viola") || contains_case_insensitive(source_name, "cello") ||
	    contains_case_insensitive(source_name, "string") || contains_case_insensitive(source_name, "wind") ||
	    contains_case_insensitive(source_name, "woodwind") || contains_case_insensitive(source_name, "marimba") ||
	    contains_case_insensitive(source_name, "xylophone") || contains_case_insensitive(source_name, "vibraphone") ||
	    contains_case_insensitive(source_name, "bells") || contains_case_insensitive(source_name, "crotale"))
		return AnalysisInputMode::IsolatedOther;
	if (contains_case_insensitive(source_name, "bass"))
		return AnalysisInputMode::IsolatedBass;
	if (contains_case_insensitive(source_name, "key") || contains_case_insensitive(source_name, "piano") ||
	    contains_case_insensitive(source_name, "organ"))
		return AnalysisInputMode::IsolatedKeyboard;
	if (contains_case_insensitive(source_name, "guitar"))
		return AnalysisInputMode::IsolatedGuitar;
	if (contains_case_insensitive(source_name, "vocal") || contains_case_insensitive(source_name, "voice") ||
	    contains_case_insensitive(source_name, "sing"))
		return AnalysisInputMode::IsolatedVocal;
	if (contains_case_insensitive(source_name, "other"))
		return AnalysisInputMode::IsolatedOther;
	return AnalysisInputMode::FullMix;
}

AnalysisInputMode single_family_hint_from_source(const char *source_name)
{
	// Keep the mixed-source hint vocabulary aligned with the Auto input-mode
	// inference. In particular, bassoon and bass tuba must remain Other rather
	// than being mistaken for bass guitar sources.
	const bool other_hint =
		contains_case_insensitive(source_name, "synth") || contains_case_insensitive(source_name, "brass") ||
		contains_case_insensitive(source_name, "horn") || contains_case_insensitive(source_name, "trumpet") ||
		contains_case_insensitive(source_name, "trombone") || contains_case_insensitive(source_name, "tuba") ||
		contains_case_insensitive(source_name, "flute") || contains_case_insensitive(source_name, "clarinet") ||
		contains_case_insensitive(source_name, "oboe") || contains_case_insensitive(source_name, "bassoon") ||
		contains_case_insensitive(source_name, "sax") || contains_case_insensitive(source_name, "violin") ||
		contains_case_insensitive(source_name, "viola") || contains_case_insensitive(source_name, "cello") ||
		contains_case_insensitive(source_name, "string") || contains_case_insensitive(source_name, "wind") ||
		contains_case_insensitive(source_name, "woodwind") || contains_case_insensitive(source_name, "marimba") ||
		contains_case_insensitive(source_name, "xylophone") || contains_case_insensitive(source_name, "vibraphone") ||
		contains_case_insensitive(source_name, "bells") || contains_case_insensitive(source_name, "crotale") ||
		contains_case_insensitive(source_name, "other");
	const bool bass_hint = contains_case_insensitive(source_name, "bass") && !other_hint;
	const bool keyboard_hint =
		contains_case_insensitive(source_name, "key") || contains_case_insensitive(source_name, "piano") ||
		contains_case_insensitive(source_name, "organ");
	const bool guitar_hint = contains_case_insensitive(source_name, "guitar");
	const bool vocal_hint =
		contains_case_insensitive(source_name, "vocal") || contains_case_insensitive(source_name, "voice") ||
		contains_case_insensitive(source_name, "sing");

	const int hint_count = static_cast<int>(bass_hint) + static_cast<int>(other_hint) +
			       static_cast<int>(keyboard_hint) + static_cast<int>(guitar_hint) +
			       static_cast<int>(vocal_hint);
	if (hint_count != 1)
		return AnalysisInputMode::FullMix;
	if (bass_hint)
		return AnalysisInputMode::IsolatedBass;
	if (other_hint)
		return AnalysisInputMode::IsolatedOther;
	if (keyboard_hint)
		return AnalysisInputMode::IsolatedKeyboard;
	if (guitar_hint)
		return AnalysisInputMode::IsolatedGuitar;
	return AnalysisInputMode::IsolatedVocal;
}

AnalysisInputMode resolve_input_mode(const AnalysisSettings &settings, const char *source_name)
{
	if (settings.input_mode != AnalysisInputMode::Auto)
		return settings.input_mode;
	return infer_input_mode_from_source(source_name);
}

bool is_monophonic_other_track_source(const char *source_name)
{
	if (!source_name ||
	    (!contains_case_insensitive(source_name, "track") &&
	     !contains_case_insensitive(source_name, "stem")))
		return false;
	return contains_case_insensitive(source_name, "string") || contains_case_insensitive(source_name, "brass") ||
	       contains_case_insensitive(source_name, "horn") || contains_case_insensitive(source_name, "violin") ||
	       contains_case_insensitive(source_name, "viola") || contains_case_insensitive(source_name, "cello") ||
	       contains_case_insensitive(source_name, "sax") || contains_case_insensitive(source_name, "clarinet") ||
	       contains_case_insensitive(source_name, "flute") || contains_case_insensitive(source_name, "oboe") ||
	       contains_case_insensitive(source_name, "bassoon") || contains_case_insensitive(source_name, "wind") ||
	       contains_case_insensitive(source_name, "woodwind");
}

} // namespace mao
