"""Verify real Windows option loading in an isolated executable directory."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

build = Path('build/windows-x64').resolve()
env = dict(os.environ, WINEPREFIX=str(build / 'wine-test-prefix'), WINEDEBUG='-all')
with tempfile.TemporaryDirectory(prefix='music-ini-runtime-') as directory:
    folder = Path(directory)
    for name in ('MusicAnalyzer.exe', 'HalfMusicAnalyzer.exe', 'SDL2.dll'):
        shutil.copy2(build / 'portable' / name, folder / name)
    config = folder / 'MusicAnalyzer.ini'
    for name in ('MusicAnalyzer', 'HalfMusicAnalyzer'):
        def run(args, expected):
            subprocess.run(['wine', str(folder / (name + '.exe')), '--version', *args],
                           env=env, check=True, capture_output=True, timeout=45)
            log = (folder / (name + '.log')).read_text(errors='replace').split('=== Windows diagnostic run ')[-1]
            for text in expected:
                assert text in log, (name, text, log)
        if config.exists():
            config.unlink()
        run([], ['debug_audio=false', 'sample_rate=48000', 'update_ms=50'])
        config.write_text('[standalone]\ndebug_audio=true\nsample_rate=44100\nupdate_ms=75\n')
        run([], ['debug_audio=true', 'sample_rate=44100', 'update_ms=75'])
        run(['--debug-audio=false', '--sample-rate', '48000'], ['debug_audio=false', 'sample_rate=48000', 'update_ms=75'])
        config.write_text('[standalone]\ndebug_audio=maybe\nsample_rate=oops\nunknown=42\n')
        run([], ['debug_audio=false', 'sample_rate=48000', 'ignored invalid/unknown key debug_audio',
                 'ignored invalid/unknown key sample_rate', 'ignored invalid/unknown key unknown'])
        print(name + ': missing file, INI values, CLI precedence and invalid values passed')
