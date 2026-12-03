"""Exercise bounded realtime capture queue with the host compiler."""
import subprocess
import tempfile
from pathlib import Path

with tempfile.TemporaryDirectory() as directory:
    binary = Path(directory) / "capture_queue_test"
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Isrc",
                    "tests/capture_queue.cpp", "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("Capture queue ordering, overflow and empty-input tests: passed")
