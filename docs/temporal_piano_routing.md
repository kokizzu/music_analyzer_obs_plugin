# Temporal piano routing and pedal-duration study

## Decision

No production change was promoted. The two-hop identity-routing prototype improved three development replays, but failed its calibration and held-out gates. The four-row note-grid experiment was rejected after it changed unrelated rows, dropped existing Keyboard notes, and added MIDI-unsupported output. Both remain test-only. Existing production routing settings are unchanged.

The test-only identity policy requires two consecutive corroborated frames. After confirmation, a pitch remains eligible only while current analyzer output still shows it in Guitar or Voice, and either the spectral continuation or a fresh Basic Pitch result supports the pitch. The neural note threshold is 0.3, the simulated maximum result age is 150 ms, and the availability replay assumes 5 ms preparation time. No unconditional note tail is added.

## Replays

The source used for native analyzer replays was verified primary `master` at `2dc2912c7753cd02c43dc609de56d8e63a586fa3`, source tree `933bd72f6e3acf6471f5b59e4d9da3c2148caab0`, with primary replay binary SHA-256 `14abda532d450f5edb509fc14d859ea0e35aa60b4b1f0f6faeb8b5a102ef4498`. The candidate only moves currently visible same-pitch cells between the native grids. Full-grid refusals preserve both source and target state.

On development recordings 1–3, native replay moved 27 cells and safely refused 58 because the Keyboard slot was full. It recovered 1.031 seconds of key-held MIDI duration and removed 1.35 seconds of Guitar/Voice display over three 60-second clips. Aggregate note coverage, matched attacks, unsupported time, unrelated snapshot bytes, and visible surviving cells did not regress. The refreshed transfer replay measured 6.06–7.40 μs p99 per frame, with a 15.17 μs maximum. This is an offline projection measurement, not a live-worker latency qualification.

The fixed policy then ran on internal recordings `training-4` and `heldout-1` through `heldout-4`. These labels do not correspond to official MAPS splits: all five are MAPS `test` recordings. In addition, `heldout-1` and `heldout-2` share the source MIDI family `MIDI-Unprocessed_SMF_05_R1_2004_01_ORIG_MID`; this set was not fully source-family-disjoint. Treat those results as exploratory, not held-out qualification. All five audio-only admission masks were stored before MIDI scoring. Basic Pitch produced 1,161 causal snapshots per recording; every requested evaluation completed. Single-core p99 inference times were 32.6–34.8 ms.

| Recording | Cells moved / refused | Key-held seconds recovered | Foreign-row seconds removed | Isolated additions |
| --- | ---: | ---: | ---: | ---: |
| Calibration 4 | 6 / 23 | 0.100 | 0.300 | 1 |
| Held-out 1 | 7 / 20 | 0.000 | 0.350 | 1 |
| Held-out 2 | 0 / 0 | 0.000 | 0.000 | 0 |
| Held-out 3 | 0 / 0 | 0.000 | 0.000 | 0 |
| Held-out 4 | 2 / 0 | 0.000 | 0.100 | 0 |

All held-out replays preserved any-row note coverage and matched attacks. The candidate still fails: calibration and held-out 1 each produced an isolated Keyboard addition, and no held-out recording recovered key-held duration. Calibration early-release time worsened by 0.220 seconds.

The original `maestro_real_samples` folder name misidentified the held-out corpus. The matching CSV rows identify all four as composer `MAPS`, split `test`, under `maps/other`. The exact manifest hash and file hashes are recorded in `temporal-piano-routing-qualification-provenance-correction` in `build/detection_validation.sqlite3`.

## Sustain-pedal scoring

`pedal_note_duration_score.py` measures the MIDI-supported interval from key release through sustain-pedal release separately from key-held time. It does not claim that the entire interval is acoustically audible. On the four held-out clips, routing recovered 0.947 seconds across 1,923.517 seconds of pedal-supported MIDI intervals: 0.847 seconds on recording 1, zero on recordings 2 and 3, and 0.100 seconds on recording 4. This small score change does not override the isolated-cell failure or establish a production duration improvement.

## Rejected capacity variant

A temporary primary-source copy increased `kNoteRowCount` from three to four. It removed most capacity refusals but changed normal analyzer selections. On development recording 1 it added 127 Keyboard pitches, lost 8 existing Keyboard pitches, changed 22 Other-row frames, lost two matched attacks, and added 3.400 seconds of MIDI-unsupported output. Recordings 2 and 3 also showed Keyboard losses and unrelated note-row changes. The variant is canceled and no source header was changed.

## Evidence and remaining work

Reproducible inputs and compressed captures are in `build/detection_validation.sqlite3` under `temporal-piano-routing-*`. The existing command targets live in `make/temporal_piano_routing.mk`.

The routing candidate is not ready for the 1,154-case non-piano control suite or production integration. A future candidate must be fixed on calibration data first, then evaluated on a new recording set because these four held-out MAPS clips have now been examined. The active goal also still needs a duration-focused analyzer change that improves onset, key-release, and pedal-supported timing without extra isolated notes, plus live-worker latency and audio-drop checks.

The follow-up duration candidate screen and its source-family-disjoint reserved set are documented in [temporal duration experiment results](temporal_duration_experiment_results.md). No duration behavior was promoted.
