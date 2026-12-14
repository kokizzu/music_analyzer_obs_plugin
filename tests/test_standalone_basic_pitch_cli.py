#!/usr/bin/env python3
"""Verify model-enabled host options and fail-closed path overrides."""
import atexit
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

binary, library, model = map(Path, sys.argv[1:])
diagnostic_root = tempfile.TemporaryDirectory(prefix='standalone-cli-diagnostics-')
atexit.register(diagnostic_root.cleanup)
diagnostic_home = Path(diagnostic_root.name) / 'xdg-data'
diagnostic_log = diagnostic_home / 'kokizzu' / 'music_analyzer_obs_plugin' / 'standalone.log'
environment = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy',
                   XDG_DATA_HOME=str(diagnostic_home))


def run_with(executable, arguments, expected):
    result = subprocess.run([str(executable.resolve()), *map(str, arguments)], env=environment,
                            capture_output=True, text=True, timeout=20)
    assert result.returncode == expected, (arguments, result.returncode, result.stdout, result.stderr)
    return result.stdout + result.stderr


def run(arguments, expected):
    return run_with(binary, arguments, expected)


help_text = run(['--help'], 0)
assert '--basic-pitch-runtime' in help_text, repr(help_text)
assert '--basic-pitch-model' in help_text, repr(help_text)
run(['--basic-pitch-runtime'], 2)
run(['--basic-pitch-model'], 2)
missing_library = Path('build/__missing_basic_pitch_cli_runtime__.so')
missing_model = Path('build/__missing_basic_pitch_cli_model__.onnx')
assert not missing_library.exists() and not missing_model.exists()
for runtime_path, model_path in ((missing_library, model), (library, missing_model)):
    output = run(['--basic-pitch-self-test', '--basic-pitch-runtime', runtime_path,
                  '--basic-pitch-model', model_path], 1)
    assert ('Basic Pitch load failed:' in output or 'Basic Pitch inference failed:' in output), output

with tempfile.TemporaryDirectory(prefix='standalone-ini-test-') as directory:
    folder = Path(directory)
    executable = folder / binary.name
    shutil.copy2(binary, executable)
    (folder / 'MusicAnalyzer.ini').write_text(
        '[standalone]\ndebug_audio=true\nsample_rate=44100\nupdate_ms=75\n', encoding='utf-8')
    configured = run_with(executable, ['--version'], 0)
    configured_log = diagnostic_log.read_text(encoding='utf-8')
    assert 'sample_rate=44100 update_ms=75' in configured_log and 'debug_audio=true' in configured_log, configured
    overridden = run_with(executable, ['--sample-rate', '48000', '--debug-audio=false', '--version'], 0)
    overridden_log = diagnostic_log.read_text(encoding='utf-8')
    assert 'sample_rate=48000 update_ms=75' in overridden_log and 'debug_audio=false' in overridden_log, overridden

print('standalone Basic Pitch CLI: help, required values, invalid runtime/model overrides passed')
print('standalone runtime INI: executable-relative settings and CLI precedence passed')
