# Basic Pitch Vocal fusion

The OBS filter has an optional Basic Pitch-assisted Vocal display path. It is
disabled by default and never changes native instrument ownership.

When enabled, the analyzer worker appends only the new audio hop to a causal
two-second 22.05 kHz history. A separate Basic Pitch worker loads the model and
performs inference. OBS's audio callback only supplies normal PCM to the
existing analyzer queue; it never loads ONNX, resamples a model window, or runs
inference.

The result may add a Vocal display note only if all of these are true in the
current analyzer frame:

| Gate | Required value |
| --- | --- |
| Basic Pitch confidence | at least 0.80 |
| Native same MIDI candidate | present now |
| Native vocal timbre | current candidate supports the vocal tone profile |
| Native owner evidence | Guitar with keyboard score at least 0.1817, Keyboard with guitar score at least 0.2059, or residual Other with confidence at least 0.87 and Other score at least 0.75 |

Guitar- and Keyboard-owned candidates with vocal score below 0.30 also need a
strong native vocal-body profile. The Other branch uses its higher confidence
and owner-score thresholds instead.

This keeps the native ownership and only mirrors the exact supported note into
the Vocal grid. A stale ONNX result cannot create a note by itself.

The worker keeps one inference in flight and at most one pending waveform. A
newer submission replaces older queued work, and a completed inference is
discarded if a newer sequence or audio context superseded it. `stats()` exposes
the pending/in-flight/result sequences and cumulative superseded/discarded
counts for diagnostics. The analyzer also expires a result after 500 ms based
on both source-audio progress and wall time.

## Configure in OBS

1. Run `make install-user`. It installs the validated local runtime and model
   under the OBS plugin's own `data/basic_pitch/` directory.
2. Open the Music Analyzer Filter properties.
3. Enable **Experimental Basic Pitch Vocal fusion**.

The two file properties are optional overrides for another local runtime or
model. Leave them blank to use the guarded installer’s data files. Invalid or
missing paths fail closed: normal native analysis continues, with no model
inference.

The offline owner-evidence replay found 8 correct recoveries and zero
protected false displays across CSD and ESMUC. A separate 2026-12-17
production-path replay used ten stable-note windows from one MedleyDB vocal mix
and its vocal stem. Basic Pitch returned confidence at or above 0.80 for some
expected notes, but the native vocal-timbre/owner gates produced 0/10 Vocal-row
hits on both the mix and stem. The integration target's seven-of-ten stem
recovery gate therefore failed. The worker reset/stale-result, result-timing,
and fusion-predicate tests passed independently. No detector change was made:
the replay did not provide evidence that relaxing the vocal-timbre gate would
preserve instrument rows, and earlier real piano/guitar cases required that
gate. Do not lower or bypass it without a new voice-versus-instrument feature
and protected-corpus evidence. Live OBS capture remains outside this
software-only validation.
