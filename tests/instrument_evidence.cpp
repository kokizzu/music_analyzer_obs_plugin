#include "instrument_evidence.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

namespace {

void test_rejects_weak_ambiguous_scores()
{
	const mao::InstrumentEvidenceCalibration result = mao::calibrate_instrument_evidence(
		{1.0f, 0.98f, 0.10f, 0.05f}, 0.65f, 0.20f, 0.35f, 0.30f, 0.30f, 0.25f);
	assert(!result.accepted);
	assert(result.best_index == 0);
	assert(result.second_index == 1);
}

void test_accepts_strong_close_timbre()
{
	const mao::InstrumentEvidenceCalibration result = mao::calibrate_instrument_evidence(
		{1.00f, 0.82f, 0.18f, 0.12f}, 0.65f, 0.20f, 0.95f, 0.94f, 0.90f, 0.86f);
	assert(result.accepted);
	assert(result.probability_floor < 0.65f);
	assert(result.margin_floor < 0.20f);
	assert(result.confidence > 0.50f);
}

void test_supported_profiles_keep_their_gate()
{
	const mao::InstrumentEvidenceCalibration result = mao::calibrate_instrument_evidence(
		{1.00f, 0.82f, 0.18f, 0.12f}, 0.38f, 0.08f, 0.95f, 0.94f, 0.90f, 0.86f, true);
	assert(result.accepted);
	assert(std::abs(result.probability_floor - 0.38f) < 1.0e-6f);
	assert(std::abs(result.margin_floor - 0.08f) < 1.0e-6f);
}

void test_non_finite_scores_are_safe()
{
	const float nan = std::numeric_limits<float>::quiet_NaN();
	const mao::InstrumentEvidenceCalibration result = mao::calibrate_instrument_evidence(
		{nan, 1.0f, -2.0f, std::numeric_limits<float>::infinity()}, 0.50f, 0.05f,
		0.80f, 0.80f, 0.80f, 0.80f);
	assert(result.best_index == 1);
	assert(std::isfinite(result.confidence));
	assert(result.accepted);
}

} // namespace

int main()
{
	test_rejects_weak_ambiguous_scores();
	test_accepts_strong_close_timbre();
	test_supported_profiles_keep_their_gate();
	test_non_finite_scores_are_safe();
	std::cout << "instrument evidence calibration: ok\n";
	return 0;
}
