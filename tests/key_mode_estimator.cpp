#include "key_mode_estimator.hpp"

#include <array>
#include <cstdio>

namespace {

using mao::KeyMode;
using mao::KeyModeEstimate;
using mao::KeyModeTracker;

int failures = 0;
int checks = 0;

void expect(bool condition, const char *message)
{
	++checks;
	if (condition)
		return;
	++failures;
	std::fprintf(stderr, "key_mode_estimator: %s\n", message);
}

std::array<float, 12> chord_chroma(int root, std::array<int, 3> intervals)
{
	std::array<float, 12> chroma = {};
	for (int interval : intervals)
		chroma[static_cast<std::size_t>((root + interval) % 12)] = 1.0f;
	return chroma;
}

KeyModeEstimate estimate_progression(int root, KeyMode mode)
{
	const std::array<std::array<int, 3>, 4> major = {{{0, 4, 7}, {5, 9, 0}, {7, 11, 2}, {9, 0, 4}}};
	const std::array<std::array<int, 3>, 4> minor = {{{0, 3, 7}, {5, 8, 0}, {7, 11, 2}, {8, 0, 3}}};
	const auto &progression = mode == KeyMode::Major ? major : minor;
	KeyModeTracker tracker;
	KeyModeEstimate estimate = {};
	for (int cycle = 0; cycle < 6; ++cycle) {
		for (std::size_t chord = 0; chord < progression.size(); ++chord) {
			const auto chroma = chord_chroma(root, progression[chord]);
			const int repeats = chord == 0 ? 3 : 1;
			for (int repeat = 0; repeat < repeats; ++repeat)
				estimate = tracker.update(chroma, 0.25f);
		}
	}
	return estimate;
}

void test_all_transpositions()
{
	for (int root = 0; root < 12; ++root) {
		for (KeyMode mode : {KeyMode::Major, KeyMode::Minor}) {
			const KeyModeEstimate estimate = estimate_progression(root, mode);
			char message[160] = {};
			std::snprintf(message, sizeof(message), "root %d mode %s: expected a confident estimate, got key %d mode %d confidence %.3f margin %.3f",
				      root, mode == KeyMode::Major ? "major" : "minor", estimate.tonic_pitch_class,
				      static_cast<int>(estimate.mode), estimate.confidence, estimate.score_margin);
			expect(estimate.available && !estimate.ambiguous && estimate.tonic_pitch_class == root &&
			       estimate.mode == mode && estimate.confidence >= 0.20f,
			       message);
		}
	}
}

void test_ambiguous_and_insufficient_evidence()
{
	KeyModeTracker tracker;
	std::array<float, 12> c_major_scale = {};
	for (int interval : {0, 2, 4, 5, 7, 9, 11})
		c_major_scale[static_cast<std::size_t>(interval)] = 1.0f;
	KeyModeEstimate estimate = {};
	for (int i = 0; i < 32; ++i)
		estimate = tracker.update(c_major_scale, 0.25f);
	expect(!estimate.available || estimate.ambiguous,
	       "relative C major/A minor evidence must not produce a confident single-key answer");
	if (estimate.available && estimate.ambiguous) {
		const bool relative_pair =
			(estimate.tonic_pitch_class == 0 && estimate.mode == KeyMode::Major &&
			 estimate.alternate_tonic_pitch_class == 9 && estimate.alternate_mode == KeyMode::Minor) ||
			(estimate.tonic_pitch_class == 9 && estimate.mode == KeyMode::Minor &&
			 estimate.alternate_tonic_pitch_class == 0 && estimate.alternate_mode == KeyMode::Major);
		expect(relative_pair, "ambiguous C scale evidence must identify the relative C major/A minor pair");
	}

	tracker.reset();
	std::array<float, 12> single_pitch = {};
	single_pitch[0] = 1.0f;
	for (int i = 0; i < 80; ++i)
		estimate = tracker.update(single_pitch, 0.05f);
	expect(!estimate.available, "one pitch class cannot identify a key");

	tracker.reset();
	std::array<float, 12> chromatic = {};
	chromatic.fill(1.0f);
	for (int i = 0; i < 80; ++i)
		estimate = tracker.update(chromatic, 0.05f);
	expect(!estimate.available, "uniform chromatic evidence cannot identify a key");
}

void test_reset_clears_history()
{
	KeyModeTracker tracker;
	std::array<float, 12> c_major_scale = {};
	for (int interval : {0, 2, 4, 5, 7, 9, 11})
		c_major_scale[static_cast<std::size_t>(interval)] = 1.0f;
	KeyModeEstimate estimate = {};
	for (int i = 0; i < 80; ++i)
		estimate = tracker.update(c_major_scale, 0.05f);
	expect(estimate.available, "reset fixture must have accumulated enough key evidence before reset");
	tracker.reset();
	estimate = tracker.update(chord_chroma(0, {0, 4, 7}), 0.05f);
	expect(!estimate.available, "reset must discard old and current insufficient history");
}

} // namespace

int main()
{
	test_all_transpositions();
	test_ambiguous_and_insufficient_evidence();
	test_reset_clears_history();
	if (failures != 0) {
		std::fprintf(stderr, "key_mode_estimator: %d/%d checks failed\n", failures, checks);
		return 1;
	}
	std::printf("key_mode_estimator: %d checks passed\n", checks);
	return 0;
}
