"""Exercise native WASAPI worker lifecycle and real packet delivery under Wine."""
import subprocess
import os
from pathlib import Path

output = Path("build/windows-native-capture-test.exe")
output.parent.mkdir(exist_ok=True)
subprocess.run(["x86_64-w64-mingw32-g++-posix", "-std=c++17", "-O2", "-Isrc",
                "tests/windows_native_capture.cpp", "-lole32", "-luuid", "-lksuser",
                "-static", "-o", str(output)], check=True)
env = dict(os.environ, WINEDEBUG="-all")
result = subprocess.run(["wine", str(output)], env=env, text=True,
                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=40)
Path("build/windows-native-capture-test.log").write_text(result.stdout)
print(result.stdout)
if result.returncode:
    raise SystemExit(result.returncode)
print("Native WASAPI input: invalid-device, packet delivery, close/reopen checks passed")
