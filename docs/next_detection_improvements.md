# Next detection improvements

The benchmark tooling and exact tempo-scoring optimization are implemented.
Native spectral Voice verification is experimental, disabled locally by default
and not integrated into the published primary analyzer.
The BPM and chord accuracy proposals have not passed their improvement gates.
A narrow weak-Rim rule passed same-source MDB, STAR and BabySlakh replays with
no annotated-hit loss; cached-data screens alone remain exploratory.

| Area | Work and current evidence | Remaining work |
| --- | --- | --- |
| Three-second BPM | Phase/octave and backbeat trials rejected. Exact arithmetic caching preserves 3,000 scorer cases, including the 64/65-peak cache boundary. A necessary-condition early veto matches 250,000 generated selector cases and is integrated locally. | Additional accuracy gain remains unproven. |
| BPM lock and recovery | Deterministic same-engine replay measures cold lock, live tempo change, silence clear and relock in 50 ms hops. The 100→140 BPM transition now displays 139.9 BPM at nine seconds and stays above the display floor for 30/30 following hops. | The sustained transition regression is resolved. Three-second annotated real-audio accuracy remains poor; the 2026-12-17 current-source replay found no passing group. |
| Native timbre | Pure native 100 ms cepstral extractor and two-stage bounded forest; native inference matches 2,940 capture cases. Local integrated replay removes 81 wrong Voice cells; full single-note audit removes 1,107 with no correct Voice losses. | Clean primary replay has no held-out gain, so integration is not promoted. |
| Optional source separation | DeFormer offers 12 instrument-family stems, but its published cSDR is not downstream note/row accuracy. The prior Demucs timbre probe exceeded the live cutoff and returned no useful hint. | Keep DeFormer as an offline research candidate until a paired labeled replay proves analyzer gains, license terms are acceptable, and runtime cost is measured. |
| Chord ambiguity | Defining-tone/chroma reranking introduces three wrong labels; rejected. Strict source-agreement alternative produces no gains; rejected. | No new chord rule is promoted. Existing progression scores use MIDI-derived chord hypotheses; obtain human chord-symbol labels paired with audio before tuning. |
| Key/mode | Optional causal 24-candidate profile estimate, with confidence margin, relative-major/minor ambiguity, and source/silence resets. All 24 synthetic profile transpositions pass; integrated C/G major progressions pass, while A minor is withheld as ambiguous against C major. | No human-labeled key spans have been evaluated. Confidence is a heuristic ranking signal, not a probability; do not treat synthetic coverage as real-song accuracy. |
| Drum discrimination | Current full-mix baseline: MDB 144/192 events (75.00% recall, 56.03% precision), 72.83% false-positive windows; STAR 38/56 events (67.86% recall, 80.85% precision), 31.25% false-positive windows. A weak low-band Rim rule now improves precision and F1 across MDB, STAR and BabySlakh without losing labeled hits. | MDB remains above the 70% false-positive-window cap. The earlier soft Kick / Tom-body rule remains rejected because it lost two BabySlakh Kick hits. |
| Sustained playback | Complete throughput and paced replay with 100 ms windows / 50 ms hops, timing, CPU, RSS, deadlines, transitions and reversals. MIDI-supported duration scoring measured on MAPS. | Broader labelled duration coverage remains useful. |

## DeFormer source-separation candidate

Do not connect DeFormer to the normal live analyzer based on its separation
scores alone. The [official release](https://github.com/facebookresearch/DeFormer)
separates a stereo mixture into 12 instrument-family stems. Its smallest
released checkpoint has 46 million parameters; inference uses 44.1 kHz stereo
audio in four-second windows with overlap-add, and the published evaluation
uses an NVIDIA H100. The [code and weights are CC-BY-NC 4.0](https://huggingface.co/facebook/DeFormer).
These constraints do not fit the current bounded 50 ms path, and the license
must be acceptable before bundling or distributing either code or weights.

The [paper](https://arxiv.org/abs/2612.27220) reports source-separation cSDR,
not note detection, instrument row assignment, or chord accuracy. A future
experiment should run only as an opt-in offline/sidecar path and must:

- compare the current mixture result, DeFormer-separated stems, and clean stem
  references on the same representative saved recordings with aligned note
  labels;
- report per-row note precision/recall/F1, cross-row false cells, octave errors,
  and chord metrics where reference labels exist; do not promote on cSDR alone;
- measure end-to-end latency, throughput, peak memory, and the four-second
  window delay on the intended machine; apply the 150 ms cutoff to any live
  feature, and keep slower runs in an explicitly delayed offline workflow;
- preserve all current correct detections and pass the existing held-out
  controls before proposing any feature flag or default-path change.

Until that evidence exists, keep the current native fallback and live path
unchanged. This is a distinct candidate from the rejected Demucs timbre probe;
re-evaluate it only with the paired accuracy data and measured runtime above.

## DeFormer-S local runtime probe (2026-12-23)

The official DeFormer repository at commit
`479901744958475bca09d0c1e52ae088752fb056` and its 184,163,829-byte
`deformer_s.pt` checkpoint were used. The checkpoint matched the publisher's
SHA-256 `b29e871046261030f0d8a589d7d5f6db57b5779897cd9c0c4ede0c9f18dd2718`
and is stored under `$(INSTRUMENT_SAMPLE_STORE)/DeFormer/`. No user audio was
needed: the measurement script creates a deterministic stereo four-second
input. The project environment is Python 3.12.3 with Torch 2.2.2+ROCm 5.6,
while DeFormer declares Torch 2.6 or newer.

No completed inference latency was obtained. The automatic ROCm run exited
with status 139 after 4.4 seconds, preceded by `amdgpu.ids: No such file or
directory`. An explicit CPU run loaded the model and was still inside
`scaled_dot_product_attention` on the first four-second window after 2:26
wall time (16 Torch threads); it was stopped there. The run provides only a
lower bound of more than 146 seconds for that CPU window. It has no completed
cold-window, p50, p95, or memory result. Do not treat it as an exact latency
measurement or retry the same CPU/ROCm setup; rerun only after the supported
Torch/accelerator runtime is available and functioning. The incomplete CPU
result is already far outside the sequential 50 ms hop budget.

A 50 ms hop means 20 complete four-second windows per second, or 80 seconds of
audio context processed per second. Sequential batch-size-one inference needs
an average window time at or under 50 ms; batching could change individual
call latency but must still sustain 20 windows per second and adds output
delay. The released model has a fixed four-second architectural window. Its
whole-song separator defaults to 50% overlap (a two-second hop); a 50 ms hop
would require 98.75% overlap. The model has no incremental streaming forward
path, so a larger context cannot be enabled by simply increasing the input
window. These results leave DeFormer as an offline candidate on this machine.

The reproducible probe is `make measure-separator-deformer-window
DEFORMER_SOURCE=/path/to/DeFormer`; it bounds the run to 180 seconds by
default. Run `make check-separator-deformer-script` for a no-model CLI syntax
check. It refuses Torch versions below 2.6 before probing the accelerator, so
the unsupported environment above is not retried. `make
prepare-separator-deformer-checkpoint` promotes a staged file only after
verifying the expected SHA-256. The plan/apply scratch-cleanup targets remove
only a reviewed private tree whose inventory fingerprint still matches. These
targets also include a plan/apply cleanup for a project-root core dump with a
matching file-identity fingerprint. They do not change the live analyzer or
install Python packages.

Commands:

```sh
make test-next-detection
make test-tempo-candidate-gate
make test-sustained-analyzer
make screen-next-bpm
make screen-next-chord
make screen-next-timbre
make screen-next-drums
make screen-next-timbre-forest
make screen-next-drums-forest
make measure-sustained-analyzer
make measure-sustained-analyzer-paced
make test-sustained-piano
make measure-sustained-piano
make test-pcm-tempo-score-cache
make test-backbeat-tempo
make test-analyzer-bpm-dynamics
make screen-backbeat-tempo
make screen-chord-source-agreement
make test-drum-attack-shapes
make evaluate-drum-attack-shapes
make evaluate-drum-spectral-shapes
make test-native-timbre-features
make test-native-timbre-reference
make test-native-mfcc-voice
make prepare-native-voice-primary
make measure-native-voice-primary
```

The screens use existing local cached TSVs. NumPy classifiers use the existing
`.separator-venv`; these targets do not install dependencies or fetch audio.
Their reports in `build/next_detection/` pin the inputs and script. Historical
captures are screening evidence only. Native-owner classification is not the
same as integrated note-grid accuracy.

The sustained driver selects the first recording in each existing Ballroom,
FiloBass and GTZAN fixture manifest, without consulting analyzer results. It
never loops short clips. Source, headers, executable and audio are fingerprinted;
per-mode reports are checkpointed and cached frames must match their hashes.
The direct engine does not assign product-host sequence numbers, so independent
hop indices and exact source-sample endpoints verify coverage. Half-sample hops
use the same round-half-up rule as C++, including 22.05 kHz. Missing correction
support in older primary-branch headers is explicitly reported as native-only.

Throughput runs may overlap compilation or classifier work and do not establish
isolated hardware latency. Label transitions and A-B-A reversals are stability
signals, not automatically errors. This native benchmark does not measure model
freshness, physical capture queues or ground-truth false-note duration.

Fingerprint-capture `build/sustained_analyzer/f5c86bd58fec/report.json` completes
602 Ballroom, 6,748 FiloBass and 599 GTZAN windows in each mode. Peak-RSS growth
is zero for these runs. Under concurrent machine load, corrected-mode deadline
misses are 0, 79 and 2 respectively; native misses are 0, 1 and 5. These timings
do not demonstrate an isolated speedup from the early veto.

Paced capture `build/sustained_analyzer/026281d2bcc0/report.json` also completes
all three recordings. Native/corrected deadline misses are 2/2, 1/92 and 23/3
respectively. These runs share machine load and do not establish isolated latency.

The exact scorer cache reuses peak square roots and pair weights without changing
candidate or summation order. One 19-peak microbenchmark measures 0.2112 ms for
the frozen reference and 0.1327 ms for cached scoring (about 37% less time).
This is a scorer measurement, not a whole-analyzer latency claim. Native/Python
PCM-energy parity remains valid at fingerprint `native-pcm-parity-d1189877f12e`.

The spectral extractor uses three Hann spectra from the current audio window,
26 mel bands and 12 non-constant cepstral coefficients plus their temporal
differences. It retains rate-dependent geometry, not audio history. Independent
NumPy/native parity covers 18 rate/signal cases. Warm 48 kHz extraction averages
0.2398 ms in its first microbenchmark. A later warm/cold comparison measures
0.2621/0.2983 ms at 48 kHz. The integrated hook constructs geometry only when a
proposal exists, once per window, and retains no audio history. A rate-change
regression verifies that previous extractor geometry/audio cannot affect output.

The first Keyboard/Voice forest is a proposal model only: its standalone
integrated audit lost eight correct Voice cells across three protected NSynth
notes. A local-triad guard removed every measured benefit. Neither is enabled
alone. The second-stage spectral verifier blocks those losses and a separate
held-out mixture loss. It uses the frozen parent hash and conservative threshold
rounding in both Python and C++. Canonical models under `models/` preserve
training/input hashes; regeneration does not retrain them.

Expanded paired replay `build/next_detection/integrated-voice-8f6659cc9eaf/report.json`
covers 7,435 windows across piano, singer-disjoint human voices, protected notes,
instrument controls and recording-held-out mixtures. It removes 20 training
piano, one held-out piano, 48 training Voice, three Guitar, five Bass, two Other
and two training mixture wrong Voice cells. Correct Voice losses, unscored
removals, any-row pitch losses and unrelated-output changes are all zero. The
independent gain is only one 50 ms cell; broad timbre accuracy is not established.
Incomplete mixture pitch labels are never counted as wrong-note benefits.

The four complete single-note shards (`7e60b84bac2a`, `8aab17c83b5a`,
`49ea5c7201bc`, `23e0287208bb` under `build/next_detection/integrated-voice-*`)
cover all 2,212 clips and 176,960 windows. They remove 1,107 wrong Voice cells:
579 Piano, 351 Guitar, 58 Bass, 93 Other and 26 wrong pitches in vocal clips.
Correct Voice losses, unscored removals, any-row pitch losses, surviving Voice
cell modifications and unrelated-output changes are zero in all four shards.
These are regression results, not a new unseen-instrument generalization claim.
The default audio-independent model test includes all eight previously failing
correct Voice cases as frozen negative vectors.

`make test-analyzer-internal` passes all 1,029 existing checks with the native
feature disabled, as configured by default. Programmatic experiments set
`AnalysisSettings::experimental_keyboard_voice_suppression = true`; existing
local product hosts retain their defaults. The published primary settings do
not contain this flag. The local flag changes Voice display routing
only when the same pitch remains visible in Keyboard. It does not claim to
identify every instrument's timbre, and source separation is not involved.

`build/sustained_piano/7db7c29c6cde/report.json` scores the first 30 seconds of
an aligned MAPS solo-piano recording: 98.70 held-note-seconds, 13.45 missing in
every row and 50.10 missing from Keyboard. Guitar and Voice are active for
28.45 and 28.40 seconds with diagnostic rows enabled. These row-duration
measurements expose routing confusion hidden by any-frame recall. Unsupported
pitch duration uses MIDI pedal plus 300 ms grace; it is not an acoustic
false-note claim because MIDI cannot establish actual decay audibility.

The clean primary replay (`build/next_detection/integrated-voice-d5693aa017da/report.json`,
primary source export `build/primary_voice_trial/45b669562701`) compiles the
same hook on commit `dc63d31e08ce951b91eea9a2d4723c47c291954f` without the
older dirty analyzer work. It completes all 7,435 windows, removes two training
wrong Voice cells, preserves correct notes and unrelated outputs, but produces
zero held-out gains. It therefore fails promotion. The larger local gains must
not be attributed to the published analyzer. This is a concrete dependency on
the older unpublished detection behavior, not permission to commit that work.

Publication stages explicit measurement/library paths. The research hook is
stored as `src/experimental_keyboard_voice_hook.inc`, excluded from production.
The primary trial script injects it only into a plain temporary source export;
it never edits the working analyzer or creates a branch/worktree. It links the
primary branch's existing Basic Pitch objects against one already installed
SDK header and downloads no dependencies. A paired primary replay is expected
to fail its improvement gate until a useful change is demonstrated.

The early PCM veto still depends on older unpublished correction work and
remains local; the independent exact scorer optimization is published. Capture
targets that require the older unpublished corpus harness remain local. Public
unit tests need no audio corpus; research screens require the corresponding
existing local data and NumPy environment. Chord/drum/timbre promotion remains
unfinished; this report does not claim five successful detection improvements.

# Real audio BPM baseline (2026-12-03)

`make measure-bpm-audio-fixtures` runs the offline MAESTRO harness on the local Ballroom and GTZAN-Rhythm tempo fixtures. It bounds the scan to the first 20 sorted recordings, measures up to five labeled tempo recordings per fixture, uses a three-second window, and keeps the production display confidence floor.

The baseline was 0/5 within 8 BPM for Ballroom and 0/5 for GTZAN-Rhythm; all ten estimates were suppressed as low confidence. A diagnostic run at a 0% confidence floor yielded 0/5 and 1/5 respectively, with mean absolute errors of 73.28 and 44.20 BPM. Lowering the display confidence floor alone is rejected and should not be retried without new evidence or a scoring change. That setting was reverted.

There is not yet a defensible pass-rate floor for an accuracy regression gate. Treat the fixture command as a measurement report until the detector improves and a representative passing baseline is established.

The MAESTRO harness also referenced `source_tempo_diagnostics.hpp`, which is absent from this checkout. Its optional capture call was removed so the labeled-audio harness can build. Do not rely on `MUSIC_ANALYZER_SOURCE_BPM_CAPTURE_TSV` in the current tree.

The native smoke and internal analyzer suites now build in `build/analyzer-offline` without ONNX runtime objects or the Basic Pitch download probe. The smoke passed, and the internal suite passed all 1,029 checks.

# Matched-window BPM audit (2026-12-04)

`make measure-bpm-audio-fixtures` now plans the eligible recordings using the
longest requested window, selects a deterministic slow/medium/fast set, and
reuses those exact recording IDs at 3, 6 and 10 seconds. It searches prepared
fixtures in `build/` and the configured Candombe, FiloBass and Kraisler fixture
locations without downloading data. The usable 10-second labeled fixtures in
this checkout were Ballroom and GTZAN-Rhythm; Kraisler had no eligible
10-second tempo labels.

The matched sweep measured 0/5 recordings within 8 BPM for every fixture and
window. Ballroom suppressed all 15 estimates. GTZAN-Rhythm suppressed 14 of
15; its one displayed 10-second estimate missed by 8.59 BPM. Thus a longer
window alone did not correct the missing BPM behavior. The current run is
diagnostic: it does not establish a pass-rate gate or change the display
confidence threshold.

The runner cross-checks no-estimate records against the analyzer summary, so
suppressed estimates count in the hit-rate denominator. It also writes
machine-readable per-frame candidates and display-gate reasons to
`build/bpm-frame-diagnostics/`. Among the leading frame candidates, Ballroom
clusters around 161/162 and 108 BPM, while GTZAN-Rhythm repeatedly favors 161/162
and 185 BPM. The next detector experiment should explain these candidate/label
mismatches or improve candidate confidence on held-out tracks; repeating a
longer-window-only trial or lowering the confidence floor has no supporting
evidence.

# Paired offline/live BPM cadence and candidate audit (2026-12-07)

`make measure-bpm-audio-fixtures` now evaluates the same five stratified labeled
recordings per usable fixture at 3, 6 and 10 seconds in both offline and live
cadence. Offline planning chooses the IDs once from the longest requested
window, and every mode/window run must return that same set. The live replay
uses the analyzer's 50 ms hop and 100 ms input window. Frame diagnostics name
their cadence, and the harness no longer inserts the ground-truth tempo as a
debug candidate; candidates are explicitly marked `label_probe: false`.

The matched run covered Ballroom, GTZAN-Rhythm, Candombe and FiloBass: 20
recordings, three windows and two cadences (120 recording/window evaluations).
Kraisler was skipped because no recording qualified for the requested 10-second
window. Every fixture reported 0/5 within 8 BPM for every cadence and window,
so every combined group was 0/20. Offline GTZAN at 10 seconds had one displayed
estimate, missing by 8.59 BPM; Candombe offline at 6 seconds had one displayed
estimate, missing by 31.38 BPM. The other recording-level estimates were
suppressed. Live cadence therefore does not fix the missing-BPM behavior.

The following counts classify each selected recording's most frequent leading
detector candidate over the 10-second frames, within 8 BPM of the labeled tempo.
This candidate-only audit excludes injected label probes and is not a displayed
estimate or a successful hit.

| Fixture | Offline candidate/label relationship | Live candidate/label relationship |
| --- | --- | --- |
| Ballroom | same 2, other 3 | same 4, 2/3 1 |
| GTZAN-Rhythm | same 1, 2x 1, 4/3 1, other 2 | same 1, 3/2 2, other 2 |
| Candombe | same 2, other 3 | same 4, other 1 |
| FiloBass | same 1, 3/2 1, 4/3 2, other 1 | same 1, 2/3 1, other 3 |
| Total | same 6, 2x 1, 3/2 1, 4/3 3, other 9 | same 10, 2/3 2, 3/2 2, other 6 |

Live 10-second candidates match the label more often (10/20 versus 6/20), but
the final estimates remain 0/20 within tolerance. This is not sufficient
evidence to change ranking, alias resolution or the display confidence floor;
the disabled alias-sensitive paths and prior rejected confidence-floor trial
should stay disabled. The JSONL evidence is in
`build/bpm-cadence-comparison/`.

# Repeated BPM candidate-to-display audit (2026-12-14)

Re-ran `make test-bpm-regression` and `make measure-bpm-audio-fixtures` on the
same matched four-fixture cohort. The deterministic checks pass: 250,000 paired
candidate-selector cases, 3,000 cached/reference scoring cases, and the BPM
display-stability suite. The audio sweep again covers 20 recordings at 3/6/10
seconds in offline and live cadence (120 recording/window evaluations); every
fixture/cadence/window group is 0/5 within 8 BPM. Only the GTZAN-Rhythm offline
10-second pass and Candombe offline 6-second pass displayed an estimate; they
miss by 8.59 and 31.38 BPM respectively. All other recording estimates are
suppressed. Kraisler remains ineligible at 10 seconds.

The per-frame reports separate absent candidates, below-confidence rejection,
accepted display estimates, and candidate/label aliases. This confirms that a
lower display confidence threshold cannot recover the wrong leading candidates
and would repeat the previously rejected change. No BPM ranking, alias or
threshold behavior is changed. Keep this as a failing accuracy baseline until
a new feature demonstrates held-out gains without wrong-tempo regressions. The
run's local JSONL diagnostics are under `build/bpm-cadence-comparison/`.

# BPM lock and recovery (2026-12-14)

`make test-analyzer-bpm-dynamics` replays 100 BPM, changes to 140 BPM without
resetting the engine, feeds silence, then relocks at 90 BPM. Display-lock and
silence measurements use the product's displayed BPM and confidence at a 50 ms
hop; a lock requires two consecutive in-tolerance estimates. The phase estimate
is reported separately as a comparator. The measured cold display lock is 35
hops (1.75 s), first stable displayed 140 BPM is 91 hops (4.55 s), silence
clears the display in 39 hops (1.95 s), and the display relocks after silence at
90 BPM in 45 hops (2.25 s). The final live-change display is 71 BPM while the
phase estimator is 140 BPM after nine seconds at the new tempo. Thus the phase
tracker follows the change, but the user-facing immediate estimate later falls
to half tempo. This is a measured unresolved accuracy issue; no production
tempo selection or confidence behavior was changed.

The focused target passed 11 checks. `MUSIC_ANALYZER_CASE_GROUP=bpm make
test-analyzer-cases` passed 141 existing engine checks in 348.36 seconds, and
`make test-bpm-regression` passed its selector, cache, display-stability and
corpus-gate checks. The tempo-dynamics target exists so subsequent work can
repeat this smaller sequence without rerunning the full BPM group. Do not treat
the first transient displayed lock as sustained accuracy; preserve the
71-versus-140 result as the baseline until a display change passes labelled
live and held-out audio evaluation.

## Candidate-margin support for sustained BPM display (2026-12-15)

The failing 140 BPM live-change case is now covered at the normal analyzer
entry point. At nine seconds, the short source estimators still favor about
70 BPM, but the phase candidate remains near 140 BPM and its score and phase
score both lead the octave alternative. The display may correct a weak
half/double-time source only while the displayed tempo is not already aligned
with the phase estimate. After that correction, margin support can maintain an
already selected, phase-aligned tempo with retained confidence of at least
0.55. The phase estimate must have at least 0.50 confidence before lock and
0.35 while the displayed tempo remains aligned. The phase candidate score
must lead the harmonic alternative by at least 12%, and the phase-score margin
must be at least 20% and large enough to clear the existing display-confidence
floor.

That margin is passed into display hysteresis as corroboration; it can shorten
the confirmed tempo switch to 100 ms and supports confidence at the existing
0.60 display floor. The renderer threshold is unchanged. The new test first
reproduced the old final 71 BPM display, then passed the same 100→140 BPM
sequence: the 0.60-visible lock occurs at 129 hops (6.45 seconds), the
nine-second final display is 140 BPM, and the following three seconds remain
above the floor for 30/30 final hops. The focused dynamics test passed 17
checks, including silence clearing and 90 BPM relock. The confidence floor
remains 0.60; a candidate margin that cannot supply enough evidence to reach
that floor is ignored.

`make test-bpm-regression` passed its six selector, scoring, cache and
diagnostic checks; frontend parity passed 13,130 checks. The renderer target
initially failed to link because its Make rule omitted `visualizer_renderer.o`;
after adding that dependency, `make test-visualizer-renderer` passed 48 checks.
The same 141-case BPM analyzer group ran four times: 336.62 s and 352.36 s
failed the near-tie confidence guard at 0.506723 and 0.506701; 349.56 s failed
at 0.426538; the corrected gate passed all 141 checks in 340.87 s. That is
comparable to the 348.36-second recorded baseline and shows no broad runtime
regression in this workload. This improvement addresses the measured
synthetic live-change regression; it does not replace the separate
labelled-corpus accuracy gates.

The separate current-source `make -s measure-bpm-audio-fixtures` sweep on
2026-12-17 selected five recordings from each of Ballroom, GTZAN-Rhythm,
Candombe, and FiloBass. It compared 3, 6, and 10 second windows in offline and
live cadence (120 recording/window/cadence evaluations); every five-recording
group scored 0/5 within 8 BPM. No production BPM change was made from this
negative replay. See `docs/improvement_audit.md` before proposing another
short-window selector.

# Chord state through annotated piano progressions (2026-12-14)

`make measure-maps-piano-chord-progression-cached` and
`make measure-maestro-real-chord-progression-cached` select up to eight
annotation-derived eight-second spans containing at least two changes among
the existing common-chord hypotheses. Each selected span is replayed through
one `AnalysisEngine` at 50 ms hops. The script summarizes expected-label hits,
no-label and wrong-label frames, same-state transient losses, and how quickly
the displayed chord matches a changed expected state. These hypotheses are
derived from simultaneously active MIDI pitches; neither corpus supplies
human-verified chord symbols for these excerpts, so this is not symbolic-chord
ground truth.

The 16 sequences contain 2,576 frames, of which 1,312 have an eligible
annotation-derived chord hypothesis. The analyzer matches 336/1,312 (25.6%):
MAPS 236/715 (33.0%) and MAESTRO 100/597 (16.8%). It produces no chord label
on 157 eligible frames and a nonmatching label on 819. Same-expected-state
correct-loss-recovery flickers are 0. Only 56/350 (16.0%) expected label
changes are matched within 200 ms. In total, 69/350 changes match before the
next expected state; the mean delay among those matches is 138 ms for MAPS
(43/207, with 37 within 200 ms) and 165 ms for MAESTRO (26/143, with 19 within
200 ms). The expected MIDI-derived label changes frequently, so the transition
count includes note-level harmony changes as well as longer musical changes.

This confirms that zero flicker on stable chord windows does not imply reliable
chord labels while the notes change. No detector rule passed a gain gate, so
the product chord behavior remains unchanged. The original 2026-12-14 replay
TSVs remain as a baseline; current replay outputs are
`build/maps_piano_chord_progression_audit.tsv` and
`build/maestro_real_chord_progression_audit.tsv`. Repeat the summarizer checks
with `make test-summarize-piano-chord-progression-audit` and
`make analyze-independent-piano-chord-progression-cached`.

# Offline chord-candidate evidence and replay inputs (2026-12-15)

The cached MAPS and MAESTRO progression targets now record each frame's center
sample, displayed/raw/smoothed chord and confidence, strict/recovered/smoothed
template winner and strongest incompatible alternative, uncertainty/margin,
debug reasons, and the MIDI pitches and levels used by the chord paths. Candidate
tracing is an opt-in `AnalysisSettings` diagnostic and remains disabled in the
OBS and standalone runtime defaults. A focused analyzer case confirms that
enabling it preserves the displayed/raw/smoothed labels, confidence and
uncertainty.

Each replay also writes an inputs TSV containing the exact recording and
sequence IDs, start sample, sample rate, source frame count, replay duration,
hop, analysis window, input mode, and audio/MIDI paths. The companion JSON
manifest records hashes for the analyzer binary, input and trace TSVs, and
every selected audio/MIDI file. It validates sequence identity, frame order,
sample timing, file presence, and replay bounds. The manifest includes the
Make target, sample root, and sequence limit for repeating the corpus replay; the
`package-*-chord-candidate-evidence-cached` targets can revalidate and package
existing outputs without rescanning audio.

Both normal replay targets passed: eight sequences and 1,288 traced frames per
corpus. The two-corpus progression summarizer retained the earlier results
exactly
(combined 336/1,312 eligible-frame matches, 157 no-label frames, 819 wrong-label
frames, and no same-state transient losses). Replay stages took 48.46 s for
MAPS and 35.20 s for MAESTRO; the full two-corpus run, including packaging,
took 124 s. `make test-chord-candidate-evidence` passed three manifest checks,
and the focused trace analyzer case passed nine checks. These are MIDI-derived
hypotheses rather than human-verified chord symbols, so the evidence does not
justify a ranking change or establish human chord accuracy.

# Analyzer, PCM, and worker sanitizer audit (2026-12-15)

The focused C++ checks were rebuilt in a private temporary build directory with
GCC 11, AddressSanitizer, and UndefinedBehaviorSanitizer; the repository's
default `g++` points to GCC 13. Direct input safety passed all nine cases, the
PCM spectral cache passed 258 checks, tempo-engine context passed 13 lifecycle
checks, and the Basic Pitch decoder, PCM history, Vocal fusion (70 checks), and
ONNX worker targets all exited successfully without sanitizer reports. The
installed ONNX runtime and model were reused. Leak detection was disabled for
the ONNX process, so this run does not establish leak freedom.

Building the much larger `tests/analyzer_cases.cpp` with GCC 11, both
sanitizers, and debug information kept `cc1plus` at full CPU for over 11
minutes. That compile was canceled before the test binary existed; it was a
cost issue, not a sanitizer finding. The smaller analyzer input-safety target
then reused the already built instrumented analyzer object and passed in the
focused suite, which completed in about 46 seconds. The chord-candidate trace
group had separately passed nine checks in the normal GCC 13 build. Avoid
repeating the full GCC 11 `-g` case-suite build; use focused targets or omit
debug symbols if a broader sanitizer run becomes necessary.

# Human-grounded chord progression data (2026-12-15; updated 2026-12-16)

The local `build/` filename inventory and the mounted
`/media/kyz/sshflashtor/InstrumentSamples/` corpus inventory found no RWC,
Isophonics, Billboard, or equivalent human chord-symbol collection. MAPS and
MAESTRO progression hypotheses used above are generated from annotated MIDI
pitch sets; they are useful for note-derived stability and timing checks, but
they do not validate whether a chord symbol matches what a listener hears.

At the 2026-12-15 review, RWC-MDB Popular was the best next candidate: the AIST
resource index identifies manually annotated chord names contributed by Taemin
Cho and Juan P. Bello, with start/end/chord rows at 10 ms resolution. The 2026
RWC 2.0 release now publishes the audio under CC BY-NC 4.0 and the public
annotation repository includes RWC-P chord labels. RWC-P remains a broader
full-mix follow-up; no RWC assets were downloaded for this checkpoint. See the
[RWC 2.0 audio release](https://zenodo.org/records/18656623),
[RWC 2.0 annotations](https://github.com/rwc-music/rwc-annotations), and
[chord row format](https://github.com/rwc-music/rwc-annotations/blob/main/01_annotations_preprocessed/chords/README.md).
The [Isophonics Beatles references](https://isophonics.net/content/reference-annotations-beatles)
are an independent alternative; their documentation describes annotation
syntax, transcription/verification, and confidence information.

GuitarSet's cached microphone audio and JAMS annotations provide a bounded
human-instructed chord reference. The importer separates the instructed
lead-sheet stream from the performed stream, which is semi-automatically
derived from note annotations. `make evaluate-guitarset-instructed-chords`
analyzes 20 excerpts and scores each candidate-window center against the
instructed stream; chord audio and annotations remain on the mounted sample
volume. The latest run evaluated 70 windows across 20 excerpts: the first
listed chord matched 15/70 labels (21.43%), any displayed alias matched 52/70
(74.29%), and the first-listed root matched 26/70 (37.14%). The evaluator maps
the corpus's half-diminished symbol to the analyzer's `m7b5` spelling, so all
70 reference qualities are covered.
These are distinct diagnostics because the analyzer exposes aliases joined
with `=`; the any-alias score is an upper bound, not a single-choice prediction.
This is single-guitar performance data, not full-mix pop-chord accuracy, and no
detector change was made from this sample.

RWC-P, Isophonics, and Billboard remain useful for full-song or full-mix chord
evaluation. RWC 2.0 now releases audio under CC BY-NC 4.0 and its annotation
repository includes RWC-P chord labels at 10 ms resolution; that release was
not downloaded or evaluated here. Verify the selected release terms before
future use and keep corpus assets outside Git. The 16-sequence MIDI-derived
progression report remains a separate stability diagnostic.

# Full-mix drum discrimination refresh (2026-12-14)

`make summarize-cached-full-mix-drums MDB_DRUMS_WINDOW_LOG=build/mdb_drums_windows_2026-12-14.log STAR_DRUMS_MISS_LOG=build/star_drums_misses_2026-12-14.log`
replays the already-prepared MDB full-mix corpus and STAR Drums preview through
the current `analyzer_egmd`, records every window, and evaluates the archived
recovery rules. It deliberately skips preparation: the cached STAR extraction
was made from the same verified archive under an older source path, and a
prepare step would treat that path difference as a cache miss and reset the
prepared directory. `make verify-star-drums-archive` separately verified the
source archive.

| Corpus | Recordings | Windows | Hits | Precision | Recall | F1 | False-positive windows |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| MDB full mix | 23 | 92 | 144/192 | 56.03% | 75.00% | 64.14% | 67/92 (72.83%) |
| STAR preview | 4 | 16 | 38/56 | 80.85% | 67.86% | 73.79% | 5/16 (31.25%) |

MDB category recall is Kick 55/55, Snare 37/47, HiHat 50/59, Crash 2/13,
Tom 0/5, Ride 0/12, and Rim 0/1. STAR category recall is Kick 12/12, Snare
10/13, HiHat 12/16, Crash 0/0, Tom 4/6, Ride 0/4, and Rim 0/5. The current
`make test-mdb-drums-samples-serial` gate reproduces one failure: MDB's
false-positive windows are 72.83%, above the 70% limit. Its recall and
precision thresholds pass. STAR's measured recall, precision, and window false
positive rate meet its configured thresholds.

The cached recovery-rule audit found no newly recovered true-positive hit in
either mix. On MDB, the embedded-crash rule has one gain against 24 false
promotions; embedded ride adds three false promotions and embedded HiHat adds
two. STAR's embedded-crash rule adds six false promotions. The full-mix logs
and summaries are `build/mdb_drums_windows_2026-12-14.log` and
`build/star_drums_misses_2026-12-14.log.windows` (each summary is the adjacent
`.summary` file). No classifier or runtime threshold change passed an accuracy
gate, so analyzer behavior remains unchanged. The replay target exists to make
the current-source evaluation repeatable without invalidating prepared data.

## 2026-12-15 soft Kick / Tom-body trial (rejected)

The cached audit targets `audit-cached-drum-source-scoped-contexts` and
`audit-cached-drum-false-positive-contexts` now allow feature-context screens
against existing logs without replaying or preparing corpora. The source screen
found 804 contexts across 108 annotated events. Its two-feature MDB/STAR screen
found 361 candidates; the strongest was a predicted Kick with `body_shape=Tom`
(enum value 4) and `level <= 0.64`. The initial protected-row screen used the
fresh 2026-12-15 full-sample rows plus older September HF/IDMT rows, so it was
treated as diagnostic only.

I temporarily tested a mixed-source suppression for that Kick shape and ran
the same current cached inputs with the rule enabled and disabled. MDB stayed
at 144/192 annotated hits while false predictions fell from 113 to 98, F1 rose
from 64.14% to 66.36%, and false-positive windows fell from 67/92 (72.83%) to
64/92 (69.57%). STAR stayed at 38/56 hits, false predictions fell from 9 to 6,
and false-positive windows fell from 5/16 (31.25%) to 4/16 (25.00%).

The independent BabySlakh replay failed the acceptance gate: its current
baseline was 171/259 hits and 68 false predictions (F1 68.67%); the trial was
169/259 and 67 (F1 68.28%). In particular, it removed one false Kick but also
lost two annotated Kick hits (65/65 to 63/65). The trial code was reverted.
Do not retry this exact `Kick level <= 0.64 && body_shape == Tom` suppression
unless new held-out evidence directly addresses those lost BabySlakh hits.

The current full one-shot gate was also refreshed on 2026-12-15: 18,758 usable
rows, two skipped, and the configured gate passed. The temporary rule excluded
one-shot sources; the full one-shot corpus was not replayed with the rejected
trial. The current HF/IDMT protected attribute files remain stale and cannot
serve as current safety evidence.

## 2026-12-15 weak low-band Rim suppression (retained)

The fresh MDB/STAR context screen found 361 cross-real two-feature candidates.
The top Kick/Tom-body candidate is the previously rejected rule above and was
not retried. The selected separate Rim rule caps a full-mix Rim level when
`0.30 < level <= 0.72` and `Rim band <= 30.28`. Its current full one-shot
screen is available through `make audit-cached-drum-false-positive-contexts-one-shot`,
which uses only the fresh full-gate attributes rather than mixing in stale
HF/IDMT rows. It found 35/361 contexts with no lost correct one-shot primary;
the selected Rim rule suppresses six false activations across MDB (five) and
STAR (one). The full attribute export has all 504 expected Rim samples, and
none matches the rule. Of 18,328 exported rows, 54 match the rule; all 54 have
a different expected primary class, so the rule removes false Rim actives
without changing a labeled Rim hit.

The runtime rule was A/B tested with the standard E-GMD source names held
constant. MDB retained 144/192 hits while false predictions fell from 113 to
110 (precision 56.03% to 56.69%, F1 64.14% to 64.57%); its 67/92 false-positive
windows are unchanged and still exceed the 70% cap. STAR retained 38/56 hits,
with false predictions 9 to 8, precision 80.85% to 82.61%, F1 73.79% to 74.51%,
and false-positive windows unchanged at 5/16. BabySlakh retained 171/259 hits,
with false predictions 68 to 62, precision 71.55% to 73.39%, F1 68.67% to
69.51%, and false-positive windows 51/80 to 50/80. The selected change is
retained because all three held-out mix replays preserved annotated hits and
improved precision/F1.

`make -s test-analyzer-internal` passed 1,040 checks. The real-mix replay
passed 99 MDB and 23 STAR checks, and the BabySlakh replay passed 87 checks.
The full one-shot runtime gate was not repeated: its current 18,758-usable-row
result (two skipped) and fresh per-sample attributes were reused; every
expected Rim sample is represented in that export and none matches the cap.

Do not compare these rules by changing the evaluator's source name to
`Generic mix`: that changes other source-dependent detector paths (MDB fell
from 144 to 74 hits and STAR from 38 to 17 without the Rim rule). Keep the
standard source name the same in both sides of future rule A/B runs.

## Chord uncertainty in snapshots and renderer (2026-12-15)

Chord tracking now carries an `uncertain` bit into the selected chord's
`InstrumentState`. When audible current evidence is marked uncertain, the
tracker retains its existing label and confidence but exposes that state in
the snapshot. Resolved evidence clears the bit; silence/reset clears it with the
chord. Candidate selection, score ranking, confidence, and switch timing are
unchanged. The standalone PCM snapshot comparison and frontend parity helper
include the new field.

Keyboard and guitar chord labels show a small yellow `?` marker when retained
under uncertain evidence. The global chord section heading becomes `CHORD?`;
the marker fits in the existing chord column and does not truncate its label.
The internal regression injected a competing candidate at confidence 0.38 and
margin 0.01, confirmed that the snapshot kept C and its original confidence,
showed uncertainty, then cleared the marker after evidence resolved. A normal
full-mix C-major snapshot remains unmarked. Synthesized multi-chord and
weak-third sequences were also checked, but the current detector resolved
those cases confidently; they were not used as evidence that a marker should
appear.

`make test-analyzer-internal` passed 1,034 checks, renderer tests passed 52
checks plus six layout renders, frontend parity passed 13,234 comparisons, and
the focused ambiguous-chord analyzer group passed. `make standalone
test-standalone-isolation test-standalone-self-test-complete` passed, including
bounded PCM parity and the normal SDL dummy-device self-test. The new metadata
does not change chord ranking or the analyzer's existing ambiguity gates.

## Generated parser and PCM boundary coverage (2026-12-15)

Added fixed-seed generated regression cases without changing runtime behavior.
The INI suite checks all accepted boolean spellings, rejected spellings without
mutating the output value, 128 generated section/key/value entries, ten
malformed rows, quoted comment characters, and a 64 KiB value. The standalone
CLI suite exercises the normal executable entry point with generated values
inside and outside every numeric option range, malformed/overflow values,
boolean aliases, repeated options, conflicting input modes, and an isolated
INI file where invalid values must retain defaults. Seeds are printed by the
tests so any generated case can be reproduced.

The PCM decoder suite checks 128 deterministic chunk partitions over generated
IEEE-754 sample bits, including signed zero, subnormal and largest finite
values, infinities, and NaN payloads. It compares decoded finite samples
bit-for-bit, checks that non-finite samples become zero, carries incomplete
one-to-three-byte tails through completion, enforces the 1,024-sample block
bound, and verifies invalid carry/null-input calls fail without mutating state
or invoking the consumer.

`make -s test-runtime-ini test-standalone-pcm-ingestion
test-standalone-cli-parser` passed. These tests guard parser error handling and
chunk/rate boundaries; they do not imply improved detection accuracy or alter
the analyzer's supported sample-rate range.

## Analyzer source split (evaluated, deferred 2026-12-15)

The analyzer source is 47,062 lines. Before changing it, the focused baseline
passed: `make -s test-analyzer-internal test-analyzer-frontend-parity
test-visualizer-renderer`. A source audit found 154 files under `scripts/` and
`tests/` that mention `analyzer.cpp`, including 71 matching lines for direct
reads, line-range inspection, hashing, trial rewrites, and compilation.
Examples include the BPM source contracts, `inspect_analyzer_section.py`, and
trial builders that copy and compile `analyzer.cpp` on its own.

Moving the implementation into include fragments would preserve a single
translation unit and therefore would not reduce analyzer compile cost, while
breaking these source inspection and replay workflows unless they are migrated
first. The split was not applied. The source-inspection/hash/trial migration
was a prerequisite and is now in place as described below; it does not itself
reduce compile time or justify splitting the translation unit.

The shared source layer was added on 2026-12-15. The canonical
`src/analyzer_source_manifest.json` names the translation unit and ordered
`src/analyzer_*.inc` modules. `scripts/analyzer_source.py` validates the list,
rejects missing, unlisted, unsafe, duplicate, reordered, and nested fragments,
expands them with compiler `#line` locations, and reports separate manifest,
source-input, and expanded-source SHA256 values. With the current empty module
list, expansion is byte-identical to `src/analyzer.cpp`; normal production
compilation still uses that translation unit. The Make build graph tracks the
manifest and any allowed module files.

Shared range inspectors, source-contract tests, and analyzer-specific
inspection scripts now read through the expander. Trial builders for routing,
keyboard, piano voice, attack replay, and duration tracing materialize the
validated expanded source into isolated build trees and fingerprint either the
expanded source manifest or the full `src` tree. Scripts that stage a specific Git
patch still target the real `src/analyzer.cpp` path explicitly; they do not
silently write expanded text back over manifest modules.

`make -s test-analyzer-source-manifest inspect-analyzer-source-manifest
test-bpm-moving-window-contract test-live-bpm-selection
test-high-soprano-vocal-mirror test-list-make-targets test-analyzer-internal`
passed, along with representative source-inspection targets and
`make -s windows-standalone verify-windows-standalone` (both Windows binaries
passed Wine self-tests, including Basic Pitch). The expanded-source hash is
byte-identical to the current monolithic translation unit. No analyzer split or
behavior change was made. The earlier compile-time assessment remains: include
expansion alone does not reduce compilation cost. A future separate-translation-unit
split still needs its own dependency, performance, and regression evaluation.

The repository checks were repaired on 2026-12-16. The real-goal audit now
reads the ordered Makefile sections and tests bounded candidate storage without
rejecting unrelated offline `std::vector` helpers. The Basic Pitch configuration
test now reflects the linked runtime objects and assets copied by
`install-user`. Makefile module names were corrected, and the AG-PT preparation
and evaluation targets were split into their own guitar module. The three audit
targets, Makefile source-reader tests, and ordered Makefile database check all
pass; their fixes do not change analyzer behavior.

## Analyzer per-window allocations (2026-12-15)

`make measure-analyzer-allocations` profiles synthetic 48 kHz five-tone
full-mix PCM in 4,800-sample windows at 50 ms hops. It warms each path for 70
windows so the optional three-second history is full, then counts global C++
`new` allocations over 100 windows and measures another 100 windows. This
counts C++ allocations, not direct C `malloc` calls. With the feature disabled,
the measured steady path had zero C++ allocations/window. With experimental
PCM tempo correction enabled, the baseline measured 369 allocations and
1,809,568 allocated bytes/window.

A reusable thread-local scratch and in-place magnitude-buffer candidate cut
that to six allocations and 4,080 bytes/window, but failed the p95 gate. Three
baseline passes measured p95 values of 22.626, 21.956 and 22.564 ms (median
22.564 ms); three candidate passes measured 24.363, 24.098 and 24.663 ms
(median 24.363 ms). Candidate p50 did not regress, but its p95 median was
1.799 ms slower. The runtime optimization was reverted. Do not retry this same
scratch-buffer strategy; a different approach must show p95 parity on a focused
paired stage benchmark before promotion. The normal analyzer remains at zero
measured C++ allocations/window.

`make test-pcm-spectral-cache` passed 258 exact cached-versus-reference checks,
`make test-pcm-tempo-engine-context` passed 13 lifecycle checks, and frontend
parity passed 13,234 comparisons. These checks were repeated after reverting
the candidate.

## Randomized callback chunk parity (2026-12-15)

The standalone self-test compares the full snapshot from sample-at-a-time PCM
with fixed-seed randomized `process_samples` callback partitions at each
matching 25 ms analysis boundary. The same continuous 500 ms tone mix is
checked at 22.05, 32, 44.1, 48 and 96 kHz; 100 boundary snapshots match across
RMS/peaks, notes and rows, chords, roots, BPM fields, drums and sequence/frame
counters. The existing little-endian decoder block path is also compared at the
final boundary. `make -s test-standalone-self-test-complete` passed.

## Analyzer sample-rate and Nyquist sweep (2026-12-15)

`make -s test-analyzer-sample-rates` exercises the full engine at 8, 11.025,
16, 22.05, 32, 44.1, 48, 96 and 192 kHz. A 440 Hz A4 plus its second harmonic
appears in the Keyboard grid at all nine rates. Separate 0.48-times-sample-rate
tones produce finite snapshots, including debug and note-grid floats. A
six-second 120 BPM kick timeline estimates 120.00 BPM (120.01 at 22.05 kHz)
at each rate. The synthetic 22.05 kHz case has 0.347 confidence; the others
range from 0.594 to 0.596, just below the 0.60 display floor. No display-floor
change was made from this synthetic probe. The focused target passed 27 checks.

## Direct analyzer input safety (2026-12-15)

The direct `AnalysisEngine::analyze` path was exercised with quiet NaN, both
infinities, denormals, a hard-clipped waveform, DC offset, over-range audio and
alternating `FLT_MAX`.
Before the fix, NaN made snapshot RMS non-finite and `FLT_MAX` made downstream
analysis non-finite. The analyzer now takes a bounded copy only when the active
window contains a non-finite or out-of-range value, replaces non-finite samples
with zero, and clamps finite outliers to its existing ±4 working range. Clean
windows remain allocation-free. `make -s test-analyzer-input-safety` passed all
nine cases; the sample-rate sweep (27 checks) and frontend parity also passed.

For equivalent 48 kHz, 4,800-sample full-mix windows, the clean path retained
zero measured allocations. Three baseline p95 runs had a 23.371 ms median; six
sanitized-build runs had a 21.919 ms median (individual values varied with host
load). This scan did not show a latency regression. The repair is limited to
malformed and out-of-range input; denormals, ordinary clipped audio and DC
offset remain finite without separate runtime behavior changes.

## Temporal state reset across audio gaps (2026-12-15)

The existing analyzer cases seed notes/chords and verify empty-input, source,
sample-rate and input-mode resets; the BPM dynamics case covers silence decay
and relock. A new same-source gap regression first failed after a 120 BPM lock:
`invalidate_audio_history()` left a 119.99 BPM / 0.60-confidence display on the
next silent hop. The reset path now shares a tempo-only state reset with full
engine resets. Idle-gap invalidation clears native and permissive beat histories
and BPM display state, while preserving native note/chord tracking and clearing
PCM/model input history.

`make -s test-analyzer-state-resets` passed 54 checks, including the same-source
gap case and sample-rate/input-mode state clears. `make -s
test-analyzer-bpm-dynamics` passed 17 checks (silence cleared in 1.95 s and
relock at 90 BPM took 2.25 s). `make -s test-pcm-tempo-engine-context
test-analyzer-input-safety` passed (13 PCM lifecycle checks and all nine input
cases). The Basic Pitch result-timing, fusion and worker targets passed, as did
the standalone idle contract and six pipeline diagnostic tests. These cover
retained PCM, worker context, result age, idle invalidation and skip accounting.

## Layout-aware WASAPI downmix (2026-12-16)

For multichannel WASAPI formats with a recognized `WAVEFORMATEXTENSIBLE`
speaker mask, mono coefficients follow speaker positions: front left/right use
1.0, center uses √2, LFE uses 0, and surround/top positions use √0.5 before
normalization. This keeps center content prominent, excludes the effects-only
LFE channel, and keeps the absolute coefficient sum at one for full-scale
peak safety. Unknown, unsupported, or channel-count-mismatched masks retain
equal-channel averaging. Coefficients are prepared at device open and stored in
a channel-sized vector, so packet processing has no allocations or per-frame
division.

The portable 5.1 regression checks normalized weights, center retention, LFE
exclusion, and equal-average fallback. `make -s measure-stereo-downmix` compares
the legacy float-division loop with equal-weight and 5.1 weighted loops using
4,000 synthetic 480-frame packets per run and seven alternating runs. The
final measured medians were 2.457 µs/packet for legacy averaging, 2.061 µs for
equal weights (-16.11%), and 2.042 µs for 5.1 weights (-16.90%). This isolated
loop benchmark does not model device decoding or a physical endpoint.

`make -s test-stereo-downmix test-standalone-pcm-ingestion
test-sdl-capture-backlog test-sdl-capture-recovery` passed; the Linux standalone
build, Windows x64 cross-build, PE/import verification, Wine self-tests, and
Basic Pitch self-tests also passed. Wine does not verify a physical WASAPI
driver or endpoint.

## Capture loss and reconnect diagnostics (2026-12-16)

The `--debug-audio` capture heartbeat now reports process-cumulative dropped
mono frames, their total duration in milliseconds, and successful reconnects.
SDL capture removal/stopped/backlog clears and WASAPI native queue overruns
contribute dropped audio. Native queue overrun logs include cumulative frames
and duration, while successful internal WASAPI reopen logs include the
reconnect count. The counters retain their totals across capture reopen.

The SDL slow-consumer fixture queued 300 ms against the 250 ms threshold and
verified 14,400 dropped frames / 300 ms. The Wine native capture test paused
draining for 500 ms; the bounded 250 ms worker queue reported 11,520 dropped
frames / 240 ms, retained those totals across a close/reopen, and counted zero
reconnects. The standalone dummy-capture test also verified a real debug
heartbeat prints zeroed counters before any loss or reconnect. Recovery-order
and capture-source contract checks passed. These are synthetic/dummy and Wine
checks; physical device removal was not exercised.

## Analyzer window-planning translation unit (2026-12-16)

The source manifest now supports ordered independent analyzer translation
units. Window-size resolution and Hann-window construction moved into
`src/analyzer_window.cpp`; the larger detection core remains in
`src/analyzer.cpp`. The source reader keeps legacy trial builders usable by
providing an ordered virtual source export, while Make, CMake, Android, and the
Windows portable build compile and link the module independently.

On this host, a fresh `analyzer_window.o` compile took 0.62 s. The fresh main
analyzer object in the primary plugin build took about 40 s, so edits isolated
to window planning avoid rebuilding that large object. This measures a
module-local incremental build improvement; it does not claim a faster clean
whole-project build. Make and CMake plugin links, the 1,040-check analyzer
internal suite, seven window-setting cases, the source-manifest tests, Android
project checks, and Windows x64/Wine self-tests passed. See
`docs/analyzer_source_modules.md` for the manifest contract and limits.

## Analyzer source-name mapping translation unit (2026-12-17)

Moved case-insensitive name matching, Auto input-mode inference, single-family
source hints, and monophonic Other-track qualification unchanged from
`src/analyzer.cpp` into `src/analyzer_input_mode.cpp`. The ordered source
manifest and Make, CMake, Android, and Windows build lists now compile and link
the module independently. Added characterization for case-insensitive bass
clarinet/Bassoon priority, ambiguous multi-family names, string stems, and
generic/missing names.

The focused baseline and post-split `make -s test-analyzer-internal` runs passed
1,040 and 1,045 checks respectively. The post-split source-manifest test passed
24 checks and confirmed 123 migrated consumers; Make target listing, Android
project checks, the Linux Make plugin link, both direct drum/root harnesses,
the CMake OBS plugin build/window test, and both Android debug APK variants
(all four configured ABIs) passed. The Windows x64 portable build and Wine
self-tests passed for both apps, including Basic Pitch inference at A4
confidence 0.604. CMake emitted only the existing warnings from vendored beat
tracker and renderer code.

The related Make rules were grouped by workflow into
`make/sections/analyzer-021.mk` (analyzer source objects) and
`make/sections/analyzer-022.mk` (corpus harnesses and their test targets),
bringing all three affected modules below 10 KiB. The new grouped build targets
are `build-analyzer-source-modules` and `build-analyzer-corpus-harnesses`.

The broad `make -s test-analyzer-cases` build and link completed, but its test
process was interrupted after 5:37 at full CPU use to avoid extending a
redundant long run; it produced no pass/fail result. The focused analyzer
internal coverage and all build-path checks completed. No CI or manual testing
was used, and no whole-project clean-build speedup is claimed.

## Shared corpus WAV reader (2026-12-17)

The twelve analyzer corpus harnesses now share `tests/wav_reader.cpp` and
`tests/wav_reader.hpp` for RIFF chunk parsing, PCM/float decoding, mono reads,
and fixed-window reads. This includes the Basic Pitch MedleyDB replay. The
shared parser checks RIFF/chunk bounds, odd-byte
padding, supported sample layouts, and complete frames; it retains
WAVE_FORMAT_EXTENSIBLE PCM support. PCM8, PCM16, PCM24, PCM32, and float32
decoding now use the same implementation. URMP's time-based windows use the
same clamped reader path as the sample-based corpus windows.

`make -s test-analyzer-wav-reader` passes 81 generated-fixture checks covering
chunk padding, channel averaging, both window edges, late time windows, sample
formats, extensible PCM, short audio, and malformed/truncated RIFF structures.
`make -s build-analyzer-corpus-harnesses` rebuilt and linked the initial corpus
harness batch in 37.8 seconds; the final incremental rebuild of the twelve
shared-reader harnesses completed in 5.6 seconds. No mounted corpus data was
needed or changed. The optional `make -s prepare-native-voice-primary` check stops at its
existing guard because `experimental_keyboard_voice_suppression` is already
present in the verified primary source; it fails before making a trial copy.
That separate research builder needs an update before reuse. No CI or manual
testing was used.

## OBS audio callback host shim (2026-12-16)

`make -s test-obs-audio-callback` compiles the production `src/plugin.cpp`
callbacks into a headless shim using OBS's real packet structs and the plugin's
production dependencies. It invokes both the filter callback and OBS mixer
callback directly, without starting an OBS process or requiring an audio
device. The regression checks packet passthrough, filter/mixer ring and pending
window parity, anti-phase stereo recovery, null-plane handling, and zero-frame
input. It also profiles 128, 480, 1,024, and 2,048-frame packets at 1, 2, and 6
channels. Global C++ `new`/`new[]` calls are counted only during callbacks;
direct C allocation calls are outside this counter.

All 12 packet/channel shapes measured zero C++ allocations. Their p95 callback
latencies ranged from 1.53 to 27.89 µs, and p99 stayed below the per-shape
budget of 10% of packet duration (266.67 to 4,266.67 µs). In the latest run,
the stereo 480-frame case measured 2.53 µs p50, 4.77 µs p95, 5.13 µs p99, and
35.52 µs max over 2,083 calls; six-channel 480-frame packets measured 4.46 µs
p50, 5.78 µs p95, 7.38 µs p99, and 57.66 µs max over the same count. A prior
repeat had a single 2.84 ms wall-clock maximum on 128-frame six-channel input,
while its p99 remained under 8 µs; max is reported but not gated because the
shim includes host scheduling pauses. The isolated shim has no concurrent
analyzer worker, so these numbers cover callback-local processing and hop
handoff without measuring worker-lock contention or end-to-end OBS scheduling.

## Basic Pitch worker lifecycle ThreadSanitizer stress (2026-12-16)

`make -s test-basic-pitch-onnx-worker-tsan` builds separate TSan-instrumented
runtime-wrapper, decoder, worker, and test objects, then runs the model-backed
worker fixture. The test now invalidates a known in-flight result during a
context reset, seeds another known in-flight request before lifecycle stress,
and runs two concurrent submit/observe/reset producers against three worker
stop/start cycles before requiring a fresh result. The prebuilt ONNX Runtime
shared library is dynamically loaded and is not itself instrumented, so this
checks project-owned worker synchronization rather than the internals of that
third-party binary.

This host's GCC TSan runtime aborted under normal address randomization with
`unexpected memory mapping`; the Make target runs through `setarch x86_64 -R`
to reserve TSan's shadow layout. Both `make -s test-basic-pitch-onnx-worker`
and the TSan target passed without race reports. In the latest stress run, 27
submissions were accepted normally and 193 under TSan while stop/start was
active. The Make target is local only; no CI workflow or configuration was
added.

## Optional key/mode estimate (2026-12-16)

The analyzer keeps a four-second exponentially weighted pitch-class history
and compares it with 24 transposed major/minor profiles. It withholds estimates
without at least 1.5 seconds of pitch evidence, four covered pitch classes, and
a minimum profile fit. The confidence value combines profile fit, separation
from the runner-up, and separation between the tonic and its relative major or
minor tonic; it is a heuristic, not a calibrated probability. When relative
tonics remain too close, the snapshot and renderer carry both candidates with
an ambiguity marker instead of presenting one as settled.

The tracker resets on source or input-mode changes, silence, explicit analysis
reset, sample-rate/window reconfiguration, and audio-history invalidation. Its
pitch evidence comes from the analyzer's accepted note grids and does not
change chord ranking. `make -s test-analyzer-key-mode` passed 30 profile and
reset checks plus six integrated analyzer checks: all 24 synthetic profile
transpositions ranked correctly, C and G major fixture progressions were
reported confidently, and the integrated A minor fixture was shown as
ambiguous with C major. `make -s test-analyzer-frontend-parity` passed 13,299
comparisons including key candidates/confidence, and
`make -s test-visualizer-renderer` passed 52 checks including visible distinct
confident and ambiguous key labels. No human-labeled real-song key corpus was
available for this checkpoint, so real-audio accuracy remains unverified.

A 2026-12-17 local inventory still found no GiantSteps or FMA Keys audio and
annotations. The official [GiantSteps Key repository](https://github.com/GiantSteps/giantsteps-key-dataset)
describes 604 Beatport low-fidelity previews (about 850 MB) and downloads them
from Beatport, but does not state an audio reuse license in its README; do not
fetch these files until those terms are verified. [FMA Keys](https://mirdata.readthedocs.io/en/stable/source/mirdata.html#fma-keys)
provides expert song-level key/mode labels, while its documentation says the
underlying FMA audio retains each artist's chosen license and the annotations
are for non-commercial audio-analysis research. No audio was acquired and no
confidence calibration was inferred from synthetic fixtures. Revisit only when
an appropriate labeled audio subset is already local or its audio terms are
verified.

## Opt-in analyzer and worker stability soak (2026-12-16)

`make -s test-analyzer-long-run-soak` keeps one `AnalysisEngine` alive through
48 fixed synthetic context cycles (1,200 calls) at 44.1 and 48 kHz. Each cycle
changes input mode and source, exercises silence and audio-history invalidation,
and checks chord recovery and clearing. The target then runs the focused
54-check gap/silence/rate/mode reset suite and the Basic Pitch worker suite with
two paced concurrent producers, 24 stop/start cycles, and 1,024 attempted
submissions per producer. It requires fresh results after restarts and resets,
and reports analyzer and worker completion latency and warmed high-water RSS.

The latest full run completed in 19.3 s. Analyzer latency was p50 6.94 ms,
p95 8.74 ms, p99 8.93 ms, and max 9.37 ms across 1,200 calls; high-water RSS
grew 76 KiB after warmup. The reset suite passed 54/54 checks. The worker
accepted 1,650 concurrent submissions, published all 25 measured fresh
results, and completed them at p50 28.85 ms, p95 29.04 ms, p99/max 48.16 ms;
high-water RSS grew 11,136 KiB after warmup. Its 96 MiB growth limit passed.
These synthetic/zero-waveform measurements cover engine and worker stability,
not physical OBS capture, hardware queues, or vocal-detection accuracy. The
soak is a local opt-in Make target and remains outside any CI configuration.

## Basic Pitch ONNX output contract hardening (2026-12-17)

`BasicPitchOnnxRuntime::infer` now clears caller-owned output vectors before
every attempt and validates all three returned tensors before copying any
values. The runtime requires float tensors with rank three and exact shapes
`[1, 172, 88]` for notes/onsets and `[1, 172, 264]` for contours; invalid
rank, batch, frame, pitch-bin, type, or empty-data results fail closed. It
decodes into temporary vectors and publishes them only after every output
passes validation, so a partially valid inference cannot leak mixed state.
The causal note decoder also rejects malformed note-vector lengths and maps
NaN or infinite probabilities to zero before clamping finite values.

The regression covers short/oversized note vectors, NaN and both infinities,
first/last-frame windows, notes outside the causal frame, valid and malformed
shape descriptors, and stale-output clearing after rejected inference.
`make -s test-basic-pitch-onnx-runtime test-basic-pitch-onnx-decoder
test-basic-pitch-onnx-signal` passed. The installed runtime/model returned the
expected tensor sizes (15,136 notes, 15,136 onsets, 45,408 contours), and the
real A4 signal replay reported confidence 0.604. This hardening does not claim
vocal accuracy or handle arbitrary dynamic model shapes; the runtime is
intentionally pinned to the shipped Basic Pitch model contract. No CI or
manual testing was used.
