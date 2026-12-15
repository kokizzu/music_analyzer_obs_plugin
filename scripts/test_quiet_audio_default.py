"""Prevent Windows builds from silently enabling high-volume audio traces."""
from pathlib import Path
import re
import os
import subprocess
import sys
import math
import struct
import shutil
import tempfile

source = Path('src/standalone.cpp').read_text()
defaults = re.findall(r'bool debug_audio = (true|false);', source)
assert defaults and all(value == 'false' for value in defaults), defaults
assert 'options->debug_audio = true;' in source, 'Keep explicit debug opt-in'
assert 'if (options.debug_audio && (event.type' not in source, 'Device changes are important'
print('Quiet defaults, opt-in debug, and device-change logging verified')

if '--runtime' in sys.argv:
    build = Path('build/windows-x64').resolve()
    env = dict(os.environ, WINEPREFIX=str(build / 'wine-test-prefix'),
               WINEDEBUG='-all', SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    fixture = build / 'quiet-log-test.f32'
    fixture.write_bytes(b''.join(struct.pack('<f', 0.2 * math.sin(2 * math.pi * 220 * i / 48000))
                                for i in range(48000)) + bytes(48000 * 4 * 4))
    for name in ('MusicAnalyzer', 'HalfMusicAnalyzer'):
        for debug in (False, True):
            args = ['wine', str(build / 'portable' / (name + '.exe')), '--raw-f32le', str(fixture)]
            if debug:
                args.append('--debug-audio')
            result = subprocess.run(args, env=env, check=True, timeout=120, capture_output=True, text=True)
            latest = result.stderr
            assert 'standalone startup:' in latest, name
            assert ('analysis gate:' in latest) == debug, (name, debug)
            assert ('analysis result:' in latest) == debug, (name, debug)
            assert ('debug_audio=true' if debug else 'debug_audio=false') in latest
            assert ('latency summary:' in latest) == debug, (name, debug)
            if debug:
                for stage in ('analysis', 'render', 'present'):
                    lines = [line for line in latest.splitlines()
                             if f'latency summary: stage={stage} ' in line]
                    assert any(re.search(r'\bsamples=[1-9]\d*\b', line) and
                               re.search(r'\bretained=[1-9]\d*\b', line) and
                               all(key in line for key in ('p50_ms=', 'p95_ms=', 'p99_ms=', 'max_ms='))
                               for line in lines), (name, stage)
            print(f'{name}: debug={debug} runtime logging passed')
        with tempfile.TemporaryDirectory(prefix='standalone-log-rotation-', dir=build) as temporary:
            fixture_dir = Path(temporary)
            executable = build / 'portable' / (name + '.exe')
            shutil.copy2(executable, fixture_dir / executable.name)
            shutil.copy2(build / 'portable' / 'SDL2.dll', fixture_dir / 'SDL2.dll')
            log_path = fixture_dir / (name + '.log')
            fixture_line = b'rotation-test-filler\n'
            log_path.write_bytes(fixture_line * (2 * 1024 * 1024 // len(fixture_line) + 1) +
                                 b'\n=== Windows diagnostic run fixture (incomplete) ===\n')
            subprocess.run(['wine', str(fixture_dir / executable.name), '--version'], env=env,
                           check=True, timeout=120, capture_output=True)
            rotated = Path(str(log_path) + '.1')
            assert rotated.is_file(), f'{name}: oversized Windows log was not rotated'
            old_log = rotated.read_text(errors='replace')
            assert 'Windows diagnostic run fixture (incomplete)' in old_log, name
            assert 'Windows diagnostic log rotated' in log_path.read_text(errors='replace'), name
            current = log_path.read_bytes()
            log_path.write_bytes(fixture_line * (2 * 1024 * 1024 // len(fixture_line) + 1) + current)
            subprocess.run(['wine', str(fixture_dir / executable.name), '--version'], env=env,
                           check=True, timeout=120, capture_output=True)
            backup_two = Path(str(log_path) + '.2')
            assert backup_two.is_file(), f'{name}: second rotation did not preserve two backups'
            assert 'Windows diagnostic run fixture (incomplete)' in backup_two.read_text(errors='replace'), name
            print(f'{name}: Windows log rotation retained crash evidence')
