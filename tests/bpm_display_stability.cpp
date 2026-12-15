#include "bpm_display_stability.hpp"

#include <cassert>
#include <cmath>

int main()
{
	mao::BpmDisplayStability state;
	assert(state.update(100.0f, 0.40f, 0.10f, false) == 0.0f);
	assert(state.update(100.0f, 0.60f, 0.10f, false) > 99.0f);
	assert(state.update(200.0f, 0.80f, 0.10f, true) < 150.0f);
	assert(state.update(200.0f, 0.80f, 0.10f, true) > 190.0f);
	assert(state.update(203.0f, 0.60f, 0.10f, false) > 190.0f);
	assert(state.update(0.0f, 0.60f, 0.10f, false) > 0.0f);
	assert(state.update(0.0f, 0.60f, 0.10f, false) > 0.0f);
	assert(state.update(0.0f, 0.60f, 0.10f, false) == 0.0f);
	assert(state.displayed_confidence == 0.0f);
	assert(std::isfinite(state.displayed_bpm));

	mao::BpmDisplayStability corroborated;
	assert(corroborated.update(63.0f, 0.80f, 0.10f, false) == 0.0f);
	assert(corroborated.update(63.0f, 0.80f, 0.10f, false) > 62.0f);
	assert(corroborated.update(128.0f, 0.40f, 0.05f, true) < 100.0f);
	assert(corroborated.update(128.0f, 0.40f, 0.05f, true) > 120.0f);

	mao::BpmDisplayStability confidence_hysteresis;
	assert(confidence_hysteresis.update(100.0f, 0.80f, 0.10f, false) == 0.0f);
	assert(confidence_hysteresis.update(100.0f, 0.80f, 0.10f, false) > 99.0f);
	assert(confidence_hysteresis.displayed_confidence >= 0.60f);
	assert(confidence_hysteresis.update(0.0f, 0.0f, 0.10f, false) > 0.0f);
	assert(confidence_hysteresis.displayed_confidence >= 0.60f);
	assert(confidence_hysteresis.update(100.0f, 0.45f, 0.10f, false) > 99.0f);
	assert(confidence_hysteresis.displayed_confidence >= 0.60f);
	assert(confidence_hysteresis.update(100.0f, 0.45f, 0.10f, false) > 99.0f);
	assert(confidence_hysteresis.displayed_confidence >= 0.60f);
	assert(confidence_hysteresis.update(100.0f, 0.45f, 0.10f, false) > 99.0f);
	assert(confidence_hysteresis.displayed_confidence >= 0.60f);
	assert(confidence_hysteresis.update(100.0f, 0.45f, 0.10f, false) > 99.0f);
	assert(confidence_hysteresis.displayed_confidence < 0.60f);

	mao::BpmDisplayStability pending_tempo_change;
	assert(pending_tempo_change.update(100.0f, 0.80f, 0.10f, false) == 0.0f);
	assert(pending_tempo_change.update(100.0f, 0.80f, 0.10f, false) > 99.0f);
	assert(pending_tempo_change.update(120.0f, 0.40f, 0.10f, false) < 110.0f);
	assert(pending_tempo_change.displayed_confidence >= 0.60f);
	assert(pending_tempo_change.update(120.0f, 0.40f, 0.10f, false) < 110.0f);
	assert(pending_tempo_change.displayed_confidence >= 0.60f);
	assert(pending_tempo_change.update(120.0f, 0.40f, 0.10f, false) > 110.0f);
	assert(pending_tempo_change.displayed_confidence < 0.60f);

	mao::BpmDisplayStability separate_display_confidence;
	assert(separate_display_confidence.update(100.0f, 0.80f, 0.10f, false, 0.80f) == 0.0f);
	assert(separate_display_confidence.update(100.0f, 0.80f, 0.10f, false, 0.80f) > 99.0f);
	assert(separate_display_confidence.displayed_confidence >= 0.60f);
	for (int frame = 0; frame < 3; ++frame) {
		assert(separate_display_confidence.update(100.0f, 0.80f, 0.10f, false, 0.45f) > 99.0f);
		assert(separate_display_confidence.displayed_confidence >= 0.60f);
	}
	assert(separate_display_confidence.update(100.0f, 0.80f, 0.10f, false, 0.45f) > 99.0f);
	assert(separate_display_confidence.displayed_confidence < 0.60f);

	mao::BpmDisplayStability margin_confirmed_tempo_change;
	for (int frame = 0; frame < 4; ++frame)
		margin_confirmed_tempo_change.update(100.0f, 0.80f, 0.05f, false, 0.60f);
	assert(margin_confirmed_tempo_change.displayed_bpm > 99.0f);
	assert(margin_confirmed_tempo_change.displayed_confidence >= 0.60f);
	assert(margin_confirmed_tempo_change.update(140.0f, 0.80f, 0.05f, true, 0.60f, 0.19f) < 110.0f);
	assert(margin_confirmed_tempo_change.update(140.0f, 0.80f, 0.05f, true, 0.60f, 0.20f) > 130.0f);
	assert(margin_confirmed_tempo_change.displayed_confidence >= 0.60f);
	return 0;
}
