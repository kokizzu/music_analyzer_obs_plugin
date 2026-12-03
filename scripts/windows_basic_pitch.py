#!/usr/bin/env python3
"""Prepare and test the optional Windows Basic Pitch runtime reproducibly."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.error
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / 'build/windows-x64'
VERSION = '1.29.0'
RUNTIME = BUILD / f'onnxruntime-win-x64-{VERSION}'
ARCHIVE_SHA256 = 'c9b4b7086b529ad814f428c1bad028e20a25d7dc0699836775faace4ab5b78b2'


def fetch(url):
    request = urllib.request.Request(url, headers={'User-Agent': 'music-analyzer-build'})
    with urllib.request.urlopen(request, timeout=60) as response:
        return response.read()


def prepare():
    BUILD.mkdir(parents=True, exist_ok=True)
    name = f'onnxruntime-win-x64-{VERSION}.zip'
    model = ROOT / 'build/basic_pitch/nmp.onnx'
    out = BUILD / 'portable'
    archive = BUILD / name
    provenance = BUILD / 'basic-pitch-provenance.json'
    cached = None
    if provenance.is_file() and archive.is_file() and model.is_file():
        try:
            cached = json.loads(provenance.read_text())
        except (OSError, json.JSONDecodeError):
            cached = None
    if cached and cached.get('runtime_version') == VERSION:
        archive_hash = hashlib.sha256(archive.read_bytes()).hexdigest()
        model_hash = hashlib.sha256(model.read_bytes()).hexdigest()
        required = [RUNTIME/'include/onnxruntime_c_api.h', RUNTIME/'lib/onnxruntime.dll',
                    RUNTIME/'LICENSE', RUNTIME/'ThirdPartyNotices.txt',
                    out/'onnxruntime.dll', out/'basic-pitch.onnx',
                    out/'ONNXRUNTIME-LICENSE.txt', out/'ONNXRUNTIME-NOTICES.txt',
                    out/'BASIC-PITCH-LICENSE.txt']
        if (archive_hash == ARCHIVE_SHA256 == cached.get('runtime_archive_sha256') and
                model_hash == cached.get('model_sha256') and all(path.is_file() for path in required)):
            print('Using previously verified Windows ONNX Runtime and Basic Pitch assets')
            return

    asset_url = f'https://github.com/microsoft/onnxruntime/releases/download/v{VERSION}/{name}'
    asset_digest = None
    try:
        release = json.loads(fetch(f'https://api.github.com/repos/microsoft/onnxruntime/releases/tags/v{VERSION}'))
    except (urllib.error.URLError, TimeoutError, json.JSONDecodeError):
        release = None
    if release is not None:
        asset = next((item for item in release['assets'] if item['name'] == name), None)
        if asset is None:
            raise RuntimeError(f'ONNX Runtime {VERSION} release has no {name} asset')
        asset_url = asset['browser_download_url']
        asset_digest = asset.get('digest')
        if asset_digest and asset_digest != 'sha256:' + ARCHIVE_SHA256:
            raise RuntimeError('ONNX Runtime release digest differs from the pinned SHA256')
    if not archive.exists():
        temporary = archive.with_suffix('.download')
        temporary.write_bytes(fetch(asset_url))
        temporary.replace(archive)
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    if digest != ARCHIVE_SHA256 or (asset_digest and asset_digest != 'sha256:' + digest):
        raise RuntimeError('ONNX Runtime archive does not match the pinned and published SHA256')
    with zipfile.ZipFile(archive) as bundle:
        for entry in bundle.infolist():
            if not (BUILD / entry.filename).resolve().is_relative_to(BUILD.resolve()):
                raise RuntimeError('Unsafe ONNX Runtime archive path')
        bundle.extractall(BUILD)
    if not model.is_file():
        raise RuntimeError('Missing Basic Pitch model; run make test-basic-pitch-onnx-runtime first')
    out.mkdir(exist_ok=True)
    for dll in (RUNTIME / 'lib').glob('*.dll'):
        shutil.copy2(dll, out / dll.name)
    shutil.copy2(model, out / 'basic-pitch.onnx')
    shutil.copy2(RUNTIME / 'LICENSE', out / 'ONNXRUNTIME-LICENSE.txt')
    shutil.copy2(RUNTIME / 'ThirdPartyNotices.txt', out / 'ONNXRUNTIME-NOTICES.txt')
    basic_pitch_license = out / 'BASIC-PITCH-LICENSE.txt'
    if not basic_pitch_license.exists():
        basic_pitch_license.write_bytes(fetch('https://raw.githubusercontent.com/spotify/basic-pitch/main/LICENSE'))
    (BUILD / 'basic-pitch-provenance.json').write_text(json.dumps({
        'runtime_version': VERSION, 'runtime_url': asset_url,
        'runtime_archive_sha256': digest,
        'model_sha256': hashlib.sha256(model.read_bytes()).hexdigest(),
        'model_source': 'https://github.com/spotify/basic-pitch/blob/main/basic_pitch/saved_models/icassp_2022/nmp.onnx',
    }, indent=2))
    print('Prepared verified Windows ONNX Runtime', VERSION)


def verify():
    """Exercise the actual Windows loader and model, including worker inference."""
    compiler = shutil.which('x86_64-w64-mingw32-g++-posix') or 'x86_64-w64-mingw32-g++'
    env = dict(os.environ, WINEPREFIX=str(BUILD / 'wine-test-prefix'), WINEDEBUG='-all')
    for name, sources in {
        'runtime': ['basic_pitch_onnx_runtime'],
        'signal': ['basic_pitch_onnx_runtime', 'basic_pitch_onnx_decoder'],
        'worker': ['basic_pitch_onnx_runtime', 'basic_pitch_onnx_decoder', 'basic_pitch_onnx_worker'],
        'benchmark': ['basic_pitch_onnx_runtime', 'basic_pitch_onnx_decoder'],
    }.items():
        executable = BUILD / f'basic-pitch-{name}-test.exe'
        test = ROOT / ('tests/basic_pitch_benchmark.cpp' if name == 'benchmark' else f'tests/basic_pitch_onnx_{name}.cpp')
        command = [compiler, '-std=c++17', '-O2', '-DNOMINMAX', '-Isrc', '-isystem', str(RUNTIME / 'include'),
                   *[str(ROOT / f'src/{source}.cpp') for source in sources], str(test),
                   *(['-municode'] if name == 'runtime' else []), '-static', '-o', str(executable)]
        subprocess.run(command, cwd=ROOT, check=True)
        args = ['wine', str(executable), str(BUILD / 'portable/onnxruntime.dll'), str(BUILD / 'portable/basic-pitch.onnx')]
        result = subprocess.run(args, cwd=ROOT, env=env, text=True, capture_output=True, timeout=120)
        (BUILD / f'basic-pitch-{name}-test.log').write_text(result.stdout + result.stderr)
        print(result.stdout, end='')
        if result.returncode:
            raise RuntimeError(f'Windows Basic Pitch {name} failed: {result.stderr}')
        if name == 'runtime':
            unicode_dir = BUILD / 'basic-pitch-音楽-test'
            unicode_dir.mkdir(exist_ok=True)
            unicode_model = unicode_dir / '音楽.onnx'
            shutil.copy2(BUILD / 'portable/basic-pitch.onnx', unicode_model)
            unicode_result = subprocess.run(args[:-1] + [str(unicode_model)], cwd=ROOT, env=env,
                                            text=True, capture_output=True, timeout=90)
            if unicode_result.returncode:
                raise RuntimeError('Windows UTF-8 model path test failed: ' + unicode_result.stderr)
            print('Windows UTF-8 model path: passed')
    print('Windows Basic Pitch load, signal, worker, and timing checks passed')


def app_test():
    env = dict(os.environ, WINEPREFIX=str(BUILD / 'wine-test-prefix'), WINEDEBUG='-all',
               SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    for name in ('MusicAnalyzer', 'HalfMusicAnalyzer'):
        executable = BUILD / 'portable' / (name + '.exe')
        log = executable.with_suffix('.log')
        offset = log.stat().st_size if log.exists() else 0
        result = subprocess.run(['wine', str(executable), '--basic-pitch-self-test'],
                                cwd=ROOT, env=env, text=True, capture_output=True, timeout=90)
        diagnostic = log.read_bytes()[offset:].decode('utf-8', errors='replace') if log.exists() else ''
        output = result.stdout + result.stderr + diagnostic
        (BUILD / (name + '-basic-pitch-test.log')).write_text(output)
        if result.returncode or 'Basic Pitch self-test: ok' not in output:
            raise RuntimeError(name + ' did not execute Basic Pitch inference:\n' + output)
        print(output, end='')


if __name__ == '__main__':
    {'prepare': prepare, 'verify': verify, 'app-test': app_test}[sys.argv[1]]()
