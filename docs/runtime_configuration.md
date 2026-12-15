# Optional MusicAnalyzer.ini

Standalone MusicAnalyzer and HalfMusicAnalyzer read `MusicAnalyzer.ini` beside
the executable at startup (not from the working directory). Missing files and
missing keys leave the current defaults unchanged, including quiet logging.
Copy `MusicAnalyzer.ini.example` to start; its settings are all commented out.

`[standalone]` supports the runtime options listed in that example. Names use
underscores or hyphens. Boolean values accept true/false, yes/no, on/off, or 1/0.
Command-line arguments take precedence. Boolean CLI overrides also accept
`--debug-audio=false`, `--enable-vocal-detection=false`, and the other boolean
keys with `=true` or `=false`. Help/version/self-test/list/probe actions remain
command-line-only; the INI cannot silently trigger them. Paths are literal,
optionally double-quoted. Relative input/model paths retain existing application
path semantics. Comments occupy their own line starting with `;` or `#`.
Invalid/unknown entries produce warnings and retain the prior/default value.

On Linux, standalone stderr is appended to
`$XDG_DATA_HOME/kokizzu/music_analyzer_obs_plugin/standalone.log`, or
`~/.local/share/kokizzu/music_analyzer_obs_plugin/standalone.log` when
`XDG_DATA_HOME` is unset. Other non-Windows builds use SDL's platform
preference directory. The launcher prints the resolved log path before
redirecting diagnostics. Each run records its start and exit code; the next
launch warns when the previous run has no exit record, which can indicate a
crash or forced termination. If the log directory is unavailable, the
application continues with diagnostics on stderr. Windows keeps its existing
`.log` beside the executable. Before each launch, a log at or above 2 MiB is
rotated to `.1`; an existing `.1` moves to `.2`, retiring the older `.2`. This
keeps up to two recent segments beside the active log. A single long run can
exceed 2 MiB until the next launch performs rotation.

Help, self-test, Basic Pitch self-test, device-list, and raw-F32LE command
invocations keep stderr attached to the caller. This preserves usage and error
messages and lets paced-audio tools collect their timing probes. Interactive
standalone sessions continue to write persistent diagnostics as described
above. With `--debug-audio`, the standalone also reports per-second and
shutdown percentile summaries for analysis, rendering, and presentation. Each
summary retains at most 64 samples; normal runs skip those timing reads and
sample updates. `make test-standalone-latency` verifies the bounded percentile
window.

OBS uses its module configuration directory instead: typically
`~/.config/obs-studio/plugin_config/music-analyzer-obs/MusicAnalyzer.ini` on Linux.
Use `[obs_filter]` for filter properties and `[obs_overlay]` for overlay properties.
Explicit INI entries override the corresponding properties at create/update,
without writing those overrides back into the saved scene. Remove the file to
return to saved source settings. Restart OBS after edits for consistent reload.
OBS debug audio diagnostics use the OBS debug log level; normal logging stays
unchanged. No build is required to change configuration.
