#!/usr/bin/env python3
"""Exercise ordinary model-enabled host playback without live audio or hardware."""
import math
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import time
import uuid
import wave

binary, library, model = (Path(value).resolve() for value in sys.argv[1:])
directory = Path('build/standalone_model_playback') / uuid.uuid4().hex
directory.mkdir(parents=True)
# SDL locates MusicAnalyzer.ini beside the executable. An isolated copy avoids
# loading or modifying the user's existing standalone settings.
host = directory / binary.name
shutil.copy2(binary, host)
audio = directory / 'a4.wav'
rate = 48000
payload = b''.join(struct.pack('<h', round(11000 * math.sin(2 * math.pi * 440 * i / rate)))
                   for i in range(rate * 4))
with wave.open(str(audio), 'wb') as output:
    output.setparams((1, 2, rate, 0, 'NONE', 'not compressed'))
    output.writeframes(payload)
environment = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
arguments = [str(host.resolve()), '--input', str(audio.resolve()), '--source', 'Speaker Monitor',
             '--basic-pitch', '--basic-pitch-runtime', str(library), '--basic-pitch-model', str(model),
             '--no-hardware', '--debug-audio', '--fps', '30']
log_path = directory / 'playback.log'
runtime_loaded = False
start = time.monotonic()
with log_path.open('w') as log:
    process = subprocess.Popen(arguments, env=environment, stdout=log, stderr=subprocess.STDOUT)
    try:
        while process.poll() is None and time.monotonic() - start < 15:
            try:
                runtime_loaded |= str(library) in Path(f'/proc/{process.pid}/maps').read_text()
            except FileNotFoundError:
                pass
            time.sleep(.05)
        if process.poll() is None:
            raise AssertionError('Test-only playback did not exit at EOF within 15 seconds')
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(timeout=5)
elapsed = time.monotonic() - start
text = log_path.read_text()
assert process.returncode == 0, text
assert runtime_loaded, ('Host did not map the requested ONNX runtime', text)
analyses = len(re.findall(r'analysis result:', text))
assert analyses >= 40, ('Insufficient ordinary host analysis windows', analyses, text)
assert 'height=480 vocal_row=true' in text, text
assert 'sample_rate=48000' in text, text
assert 3.5 <= elapsed < 15, ('Playback did not follow recorded duration', elapsed)
# Enabling the row must not overwrite an explicitly requested window height.
explicit = subprocess.run([str(host.resolve()), '--self-test', '--basic-pitch', '--height', '540',
                           '--debug-audio', '--no-hardware', '--basic-pitch-runtime', str(library),
                           '--basic-pitch-model', str(model)], env=environment,
                          capture_output=True, text=True, timeout=15)
assert explicit.returncode == 0 and 'height=540 vocal_row=true' in explicit.stderr, explicit.stderr
print(f'standalone model playback: analyses={analyses} runtime_loaded={runtime_loaded} elapsed={elapsed:.2f}s')
print('Playback log:', log_path)
