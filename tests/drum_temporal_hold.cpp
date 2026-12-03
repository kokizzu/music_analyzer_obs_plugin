#include "drum_tracking.hpp"

#include <cmath>
#include <iostream>

namespace {

bool near(float actual, float expected)
{
    return std::fabs(actual - expected) < 1.0e-5f;
}

void require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

} // namespace

int main()
{
    const float threshold = 10.0f;
    require(!music_analyzer::should_hold_live_drum_level(
                 true, 0.8f, 9.5f, threshold, true, true, true),
             "one-shot candidates must not use live hold");
    require(!music_analyzer::should_hold_live_drum_level(
                 false, 0.33f, 9.5f, threshold, true, true, true),
             "weak previous level must not use live hold");
    require(!music_analyzer::should_hold_live_drum_level(
                 false, 0.8f, 8.9f, threshold, true, true, true),
             "far-below-threshold evidence must not use live hold");
    require(!music_analyzer::should_hold_live_drum_level(
                 false, 0.8f, 9.5f, threshold, false, true, true),
             "unsupported shape must not use live hold");
    require(music_analyzer::should_hold_live_drum_level(
                false, 0.8f, 9.5f, threshold, true, true, true),
            "near-threshold live candidate should use hold");
    require(near(music_analyzer::decayed_live_drum_level(0.8f, 0.1f), 0.8f * 0.84f),
            "held drum level should decay independently");
    require(near(music_analyzer::decayed_live_drum_level(0.8f, 0.75f), 0.75f),
            "stronger candidate should win over decay");
    std::cout << "drum-temporal-hold: 7 checks passed\n";
    return 0;
}
