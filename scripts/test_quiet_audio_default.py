"""Prevent Windows builds from silently enabling high-volume audio traces."""
from pathlib import Path
import re
import os
import subprocess
import sys
import math
import struct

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
            subprocess.run(args, env=env, check=True, timeout=120, capture_output=True)
            latest = (build / 'portable' / (name + '.log')).read_text(errors='replace').split('=== Windows diagnostic run ')[-1]
            assert 'standalone startup:' in latest, name
            assert ('analysis gate:' in latest) == debug, (name, debug)
            assert ('analysis result:' in latest) == debug, (name, debug)
            assert ('debug_audio=true' if debug else 'debug_audio=false') in latest
            print(f'{name}: debug={debug} runtime logging passed')
