"""Compile and execute INI parser regression tests without external dependencies."""
from pathlib import Path
import subprocess
import tempfile

with tempfile.TemporaryDirectory(prefix='music-ini-test-') as directory:
    binary = Path(directory) / 'runtime_ini_test'
    subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-Isrc',
                    'tests/runtime_ini.cpp', '-o', str(binary)], check=True)
    subprocess.run([str(binary), str(Path(directory) / 'fixture.ini')], check=True)
