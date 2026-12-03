#pragma once

namespace mao::detection_policy {

// Keep the timing and acceptance policy in one small, testable module. The
// analyzer still owns source-specific heuristics; this header owns the shared
// temporal and tuning contract used by every source mode.
inline constexpr int kVersion = 1;

inline constexpr float kStrictTuningToleranceCents = 9.0f;
inline constexpr float kActiveTuningToleranceCents = 18.0f;

inline constexpr int kNoteAttackConfirmFrames = 2;
inline constexpr float kNoteReleaseSeconds = 0.65f;
inline constexpr float kNoteVisibleFloor = 0.015f;
inline constexpr float kNoteNewNoteFloor = 0.010f;
inline constexpr float kNoteImmediateConfirmFloor = 0.40f;
inline constexpr float kMixedNoteImmediateConfirmFloor = 0.24f;

inline constexpr float kAnalyticalChordNoteReleaseSeconds = 0.55f;
inline constexpr float kAnalyticalChordNoteVisibleFloor = 0.06f;
inline constexpr int kChordSwitchConfirmFrames = 2;
inline constexpr float kChordImmediateConfirmFloor = 0.92f;
inline constexpr float kChordHoldSeconds = 0.35f;
inline constexpr float kChordConfidenceFloor = 0.36f;
inline constexpr float kChordCandidateMarginFloor = 0.025f;
inline constexpr float kChordMarginConfidenceCeiling = 0.40f;
inline constexpr float kChordWeakExtensionMargin = 0.16f;
inline constexpr float kChordRawTransitionConfidenceFloor = 0.55f;
inline constexpr float kChordRawTransitionConfidenceRatio = 0.72f;

inline constexpr float kFullMixCandidateChromaFloor = 0.60f;

} // namespace mao::detection_policy
