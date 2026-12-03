# Windows Basic Pitch evaluation — 2026-10-09

The Windows standalone now includes Spotify Basic Pitch through ONNX Runtime
1.29.0. It is available with `--basic-pitch` and remains disabled by default.
The current conservative Vocal gate accepted no additional notes in the
fresh corpus audit, so this build does not establish a Vocal accuracy gain.

## Fresh real-audio pitch replay

`make measure-basic-pitch-onnx-cross-domain-worker-safe` evaluated 820 labeled
windows through the existing worker replay with ONNX confidence at least 0.85.

| Corpus | Windows | Expected pitches | Native hits | Native + ONNX hits | Added correct | Added false |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| DCS | 80 | 344 | 222 | 222 | 0 | 0 |
| CSD | 48 | 192 | 160 | 160 | 0 | 0 |
| ESMUC | 76 | 302 | 240 | 241 | 1 | 0 |
| MusicNet | 616 | 4182 | 2269 | 2272 | 3 | 0 |

This replay unions detected pitches without assigning instruments. Its four
additional correct pitches show potential, but are not four live Vocal
recoveries. Added-false counts exclude false notes already emitted by native
analysis. This is a sampled score-aligned replay, not an exhaustive corpus
or streaming latency assessment.

`make summarize-basic-pitch-onnx-owner-evidence` audited the actual shared
Vocal gate at confidence 0.80: 65 supported candidate rows, 27 Vocal truth
rows and 38 protected non-Vocal rows; the current gate accepted **0 correct
and 0 protected false mirrors**. Broadening that gate without validating
instrumental regressions would not be justified by this result.

The replay initially crashed because its test translation unit lacked
`MAO_ENABLE_BASIC_PITCH` while its linked analyzer used it, giving the two
translation units different `AnalysisEngine` layouts. Its Makefile rule now
uses the same definition and the harness has a compile-time guard. Both
replays then completed without the heap corruption.

## Windows execution and cost

`make test-windows-basic-pitch` cross-compiled and ran the actual Windows DLL
loader and model under Wine. Missing runtime/model paths and invalid waveform
sizes fail closed. A Unicode model path, silence, A4 detection, and successive
worker result sequences passed.

The timing probe used one inference thread, eight warm A4 windows, and the
existing 43,844-sample input. Median inference was **32.87 ms**, maximum
**35.26 ms**, and model load was **510.17 ms**. At four inferences per second,
the median implies about **13.15% of one core** devoted to inference. This is
an estimate from wall time, not measured application CPU or laptop performance.
The model requires about two seconds of history; decoding a frame near the
end of that history adds delayed evidence while native analysis continues.

Both MusicAnalyzer.exe and HalfMusicAnalyzer.exe passed their native
analyzer/renderer self-tests, hardware enumeration, bundled-model worker
self-tests, and windowed raw-audio smoke tests under Wine. No physical
Windows capture, microphone latency, or end-to-end music playback comparison
was performed. The bundle requires the Microsoft Visual C++ v14 x64
Redistributable for optional ONNX inference; native detection does not.

## Reproduce

    make prepare-windows-basic-pitch
    make windows-standalone
    make test-windows-basic-pitch
    make test-windows-basic-pitch-app
    make verify-windows-standalone
    make smoke-windows-standalone
    make package-windows-standalone
    make verify-windows-runtime-bundle
    make measure-basic-pitch-onnx-cross-domain-worker-safe
    make summarize-basic-pitch-onnx-owner-evidence

The Windows archive is `build/windows-x64/MusicAnalyzer-Windows11-x64.zip`.
The model SHA256 is
`2c3c1d144bfa61ad236e92e169c13535c880469a12a047d4e73451f2c059a0ec`;
runtime archive SHA256 is
`c9b4b7086b529ad814f428c1bad028e20a25d7dc0699836775faace4ab5b78b2`.
The runtime archive was checked against its official GitHub release digest.
The existing local model was reused and its hash recorded; the source is
Spotify's `icassp_2022/nmp.onnx`. License and runtime notices ship in the bundle.
