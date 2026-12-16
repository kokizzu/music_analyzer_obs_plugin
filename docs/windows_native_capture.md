# Native Windows input diagnostics

Windows microphone/input sources now try native WASAPI first. The existing
source selector and `--device` option select the input by its friendly name.
SDL remains responsible for the window, device-name list, and a capture fallback
if native initialization fails. The fallback and its preceding errors are logged.

The capture worker owns its COM objects, waits for WASAPI buffer events, releases
each OS buffer before passing samples to the analyzer, and requests RAW media
capture using IAudioClient2. A rejected RAW request is logged before retrying the
client properties without RAW. Driver support and behavior must be tested on the
actual Windows device; Wine verification does not establish TEYUN compatibility.

The worker retains at most 250 ms of mono audio. If analysis falls behind, it
discards the oldest samples and logs the exact number dropped. Per-channel RMS
and peak measurements are recorded with `--debug-audio` before mixing the
channels; compare these with the main-thread heartbeat RMS to identify possible
phase cancellation. When WASAPI provides a recognized `WAVEFORMATEXTENSIBLE`
speaker mask, the worker uses normalized layout weights: center gets extra
weight, surrounds get reduced weight, and LFE is omitted. Unknown or mismatched
layouts retain equal-channel averaging. Coefficients are prepared when opening
the device, so packet processing does not allocate or recalculate them.

With `--debug-audio`, each capture heartbeat reports cumulative dropped mono
frames, their total duration in milliseconds, and successful reconnects. SDL
stale-queue clears and native WASAPI queue overruns contribute to the totals.
WASAPI overrun messages report cumulative dropped frames and duration, while
recovery messages report cumulative reconnects. Reopening the same capture
object does not reset these counters.

Verbose diagnostic logging is off by default; use `--debug-audio` to opt in.
Startup, device changes, recovery, warnings, errors, and shutdown remain logged.
Each executable appends to its own
`.log` beside the executable. Deployment excludes these runtime logs and does not
erase existing failure evidence. Logs include RAW negotiation results, HRESULT
errors, event timeouts, queue overruns, and shutdown. Debug mode additionally logs
packet measurements, heartbeats, analysis gate decisions, timings, and verbose
SDL messages. No audio recordings are created.

Verification targets:

- `make test-capture-queue`: ordering and bounded-overflow behavior.
- `make test-sdl-capture-backlog`: 250 ms SDL queue budget and slow-consumer reset policy.
- `make test-stereo-downmix`: mono/stereo edge cases, 5.1 center and LFE handling,
  normalized speaker weights, and unknown-layout fallback.
- `make measure-stereo-downmix`: compare the old equal-average loop with the
  precomputed equal-weight and 5.1 mixing loops on synthetic 48 kHz packets.
- `make test-windows-native-capture`: Wine native input packet delivery,
  failed-name selection, preserved fallback rate, close/reopen lifecycle, and
  dropped-frame duration after a simulated 500 ms consumer stall.
- `make package-windows-standalone`: both Windows executable self-tests.
- `make test-quiet-audio-default`: quiet defaults and retained device-event logging.
- `make test-quiet-audio-runtime`: both Windows binaries process fixture audio
  under Wine, verifying quiet defaults and explicit verbose opt-in.

## SDL device-change recovery

When an SDL capture device is removed, the standalone clears queued audio and
resets analyzer history. It refreshes the device list, retries the previous
source if it is still available, then tries the preferred fallback and remaining
sources. A stopped SDL capture is also retried. If no source opens, the app
stays visible and retries with backoff; a later audio-device-added event causes
an immediate retry. On Linux, the FFmpeg Pulse/PipeWire speaker monitor is
reopened when its output device is removed or its stream ends. Windows native
WASAPI input and loopback retain their existing endpoint recovery paths.

SDL capture requests two channels and converts them to mono before analysis.
Normal in-phase input is averaged; a nearly silent side or severe anti-phase
cancellation selects the stronger channel. `--debug-audio` reports the chosen
downmix mode.

The SDL queued-audio path has a 250 ms budget based on the opened format. If a
slow consumer lets it exceed that age, the standalone logs the queued size,
clears stale audio, and resets analyzer history before resuming from fresh
capture. This avoids replaying delayed audio against the current display state.

`make test-audio-capture-recovery` includes a focused selector/order regression
for removed-device filtering and fallback ordering.
