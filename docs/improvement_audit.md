# Analyzer Improvement Audit

Updated 2026-12-17. This note preserves the measured outcomes of experiments
that should not be repeated unchanged. The PCM correction is disabled by
default in the analyzer.

## Keep rejected candidates disabled

- **PCM tempo correction:** the startup replay showed localized gains, but the
  later rolling replay was mixed. At 6/9 seconds, the 96 paired windows had the
  same correct and half/double totals before and after, with one gain and one
  loss. The latest 3/6/9-second replay again found a correct FiloBass 200 BPM
  estimate replaced by about 101 BPM while a Ballroom window improved. Keep
  `experimental_pcm_tempo_correction` off by default. Do not retry the same
  energy-band/native-veto rule or its spectral confirmation without a new
  independent feature and broader recording holdouts.
- **Three-second BPM selector:** the 2026-12-17 current-source replay selected
  five recordings each from Ballroom, GTZAN-Rhythm, Candombe, and FiloBass at
  3/6/10 seconds in offline and live cadence (120 evaluations); every
  five-recording group was 0/5 within 8 BPM. The sustained 100→140 BPM display
  regression is already fixed by candidate-margin support and passes its
  focused 17-check replay. Do not retry the old confidence-floor, source-grid,
  phase/backbeat, or PCM energy/spectral variants. A future BPM change needs a
  materially different feature and held-out accuracy evidence.
- **Broad Vocal display release:** added 322 false cells in the paired
  VocalSet validation. Do not relax the existing display gates with the same
  broad release rule.
- **Native Voice suppression classifier:** lost 49 correct VocalSet cells in
  broader validation. Do not enable or retune that classifier without a new
  label-independent candidate and preservation cohort.
- **Demucs timbre probe:** exceeded the 150 ms cutoff, returned no timbre hint,
  and left native fallback active. Keep Demucs out of live analysis unless a
  materially faster path passes both latency and accuracy checks.
- **Learned vocal separation:** the measured candidate failed the accuracy or
  processing-cost bar. Keep it offline; do not add it to live routing based on
  the earlier small positive cohort.
- **Basic Pitch Vocal stem-recovery gate:** the 2026-12-17 production-path
  replay scored 0/10 Vocal-row hits on both ten-window MedleyDB mix and vocal
  stem contexts, despite some direct model confidences above 0.80. The existing
  seven-of-ten stem gate failed because the native same-note candidate did not
  satisfy its vocal-timbre/owner evidence. Worker context-reset and stale-result
  checks, result timing, and the fusion predicate passed separately. Do not
  lower or bypass the vocal-timbre gate; earlier piano/guitar examples showed
  that it prevents false Vocal mirrors. Revisit only with a new
  voice-versus-instrument discriminator and protected-corpus replay.

## Retain localized, guarded results accurately

The integrated Basic Pitch Guitar/Voice replay added 16 correct Guitar frames
and two Voice frames on the selected regression recordings, with no measured
false additions or existing-cell losses in the paired full replay. Independent
recordings established preservation, not further positive gains. Treat these
as localized improvements rather than a broad accuracy claim.

The analyzer helper modules and their focused tests are tracked in the
repository. `make verify-software-improvements` passed on the current source,
including the clean analyzer compile, focused ownership/chord/dense-mix cases,
BPM stability checks, renderer checks, standalone self-tests, and the runtime
benchmark.

## Re-evaluation rule

An experiment should be reconsidered only when its candidate or evidence
changes materially. Compare against frozen positive and preservation cases,
use recording-disjoint holdouts where possible, and keep measured latency
within the live budget. A higher raw detection count alone is not sufficient
when correct detections are lost or false cells increase.
