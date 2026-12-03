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
and peak measurements are recorded with `--debug-audio` before averaging the channels; compare these
with the main-thread heartbeat RMS to identify possible phase cancellation.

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
- `make test-windows-native-capture`: Wine native input packet delivery,
  failed-name selection, preserved fallback rate, and close/reopen lifecycle.
- `make package-windows-standalone`: both Windows executable self-tests.
- `make test-quiet-audio-default`: quiet defaults and retained device-event logging.
- `make test-quiet-audio-runtime`: both Windows binaries process fixture audio
  under Wine, verifying quiet defaults and explicit verbose opt-in.
