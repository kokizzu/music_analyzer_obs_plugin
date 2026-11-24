# Temporal duration experiment results

## Decision

No duration candidate passed the development gates. Production analyzer behavior
was not changed. The routing candidate from the earlier study also remains
canceled. No held-out candidate replay was run because no candidate qualified on
the development recordings.

## Provenance correction

The recordings labeled `training-1` through `training-4` in the earlier report
are MAPS `test` recordings, not MAPS training-split recordings. The first four
recordings labeled `heldout-1` through `heldout-4` are also MAPS `test`; the
first two share the source MIDI family
`MIDI-Unprocessed_SMF_05_R1_2004_01_ORIG_MID`, so that set was not fully
recording-family-disjoint. Treat the earlier routing screen as exploratory
evidence, not a source-disjoint held-out qualification.

The current fresh held-out plan reserves four additional MAPS `test` recordings
with distinct source MIDI families, audio hashes, and MIDI hashes, disjoint
from the earlier recordings:

| Recording | Source MIDI family |
| --- | --- |
| heldout-1 | `MIDI-Unprocessed_SMF_02_R1_2004_01-05_ORIG_MID` |
| heldout-2 | `MIDI-Unprocessed_SMF_12_01_2004_01-05_ORIG_MID` |
| heldout-3 | `MIDI-Unprocessed_SMF_13_01_2004_01-05_ORIG_MID` |
| heldout-4 | `MIDI-Unprocessed_SMF_16_R1_2004_01-08_ORIG_MID` |

These are source-family-disjoint MAPS test recordings, not an official training
versus test split. They remain reserved: no analyzer outputs were produced for
them in this experiment.

## Duration candidate screen

The variants patched only keyboard smoother attack confirmation or release
duration in temporary builds. Each was replayed on the same three development
recordings with the actual primary analyzer. Per-row and all-row scores were
compared; changes to non-keyboard output also count against a candidate.

| Variant | Useful movement | Regressions | Decision |
| --- | --- | --- | --- |
| One-frame attack confirmation | Missed attacks fell by 22–26 and keyboard missing-note time fell by 2.71–3.21 s per recording. | Unsupported keyboard time rose by 5.62–11.67 s; early releases rose by 0.42–2.35 s; 19–29 non-keyboard frames changed. | Canceled |
| 0.45 s release | Unsupported keyboard time fell by 13.55–29.99 s and missed attacks fell by 3–15. | Missing-note time rose by 2.64–5.41 s; early releases rose by 0.97–2.38 s; 19–29 non-keyboard frames changed. | Canceled |
| 0.85 s release | Keyboard missing-note time fell by 0.65–2.49 s. | Unsupported keyboard time rose by 10.31–21.96 s; attacks and early releases were mixed; 17–31 non-keyboard frames changed. | Canceled |

The primary baseline was replayed again during the same standalone session;
its note fields matched the frozen baseline exactly. Baseline p99 CPU across
the three recordings was 21.59–25.53 ms, and candidate p99 CPU was 21.63–24.96
ms. Timing stayed within the per-recording limit for at least some variants,
but every variant still failed the note-quality and/or unchanged-other-row
gates before held-out evaluation.

## Remaining limits

- The score uses MIDI CC64 to distinguish key-held and pedal-supported
  duration, but those labels alone cannot tell whether audio energy after
  note-off is expected piano decay or a lingering analyzer note.
- One-frame attack confirmation recovers labeled attacks but also admits
  unsupported keyboard activity.
- Faster release trims unsupported activity but truncates labeled note tails;
  slower release preserves some tails while extending unsupported activity.
- There is no qualified candidate to measure on the reserved source-disjoint
  recordings. No behavior is enabled by a feature flag or promoted to
  production.
