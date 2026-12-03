#include "detection_policy.hpp"

#include <cmath>
#include <cstdio>

namespace {

bool check(bool condition, const char *message)
{
	if (condition)
		return true;
	std::fprintf(stderr, "detection policy: %s\n", message);
	return false;
}

} // namespace

int main()
{
	using namespace mao::detection_policy;
	bool ok = true;
	ok &= check(kVersion == 1, "policy version changed unexpectedly");
	ok &= check(kStrictTuningToleranceCents > 0.0f && kStrictTuningToleranceCents <= 9.0f,
		    "strict tuning tolerance is outside the chromatic contract");
	ok &= check(kActiveTuningToleranceCents > kStrictTuningToleranceCents,
		    "active-note tuning hysteresis is not wider than strict tuning");
	ok &= check(kNoteAttackConfirmFrames >= 2 && kNoteAttackConfirmFrames <= 3,
		    "note attack confirmation is outside the real-time target");
	ok &= check(kNoteReleaseSeconds >= 0.4f && kNoteReleaseSeconds <= 0.8f,
		    "note release is outside the practical hold window");
	ok &= check(kChordSwitchConfirmFrames >= 2 && kChordSwitchConfirmFrames <= 3,
		    "chord confirmation is outside the real-time target");
	ok &= check(kChordHoldSeconds >= 0.2f && kChordHoldSeconds <= 0.4f,
		    "chord hold is outside the practical hold window");
	ok &= check(std::isfinite(kFullMixCandidateChromaFloor) && kFullMixCandidateChromaFloor > 0.0f,
		    "full-mix candidate floor is invalid");
	if (!ok)
		return 1;
	std::printf("detection policy: ok version=%d attack=%d release=%.2f chord_confirm=%d chord_hold=%.2f\n",
		    kVersion, kNoteAttackConfirmFrames, kNoteReleaseSeconds, kChordSwitchConfirmFrames,
		    kChordHoldSeconds);
	return 0;
}
