"""Exercise standalone CLI and INI parsing through the normal executable entry point."""

from pathlib import Path
import os
import random
import shutil
import subprocess
import sys
import tempfile


SEED = 0x5A17C0DE
RANGES = {
    "--width": (320, 3840),
    "--height": (240, 2160),
    "--update-ms": (20, 250),
    "--window-ms": (20, 170),
    "--fps": (1, 60),
    "--sample-rate": (8000, 192000),
    "--sensitivity": (25, 400),
}


def fail(message: str, result: subprocess.CompletedProcess[str] | None = None) -> None:
    if result is not None:
        message += (
            f"\nexit={result.returncode}\nstdout:\n{result.stdout}"
            f"\nstderr:\n{result.stderr}"
        )
    raise AssertionError(message)


def main() -> int:
    if len(sys.argv) != 2:
        raise SystemExit("usage: test_standalone_cli_parser.py STANDALONE")

    source = Path(sys.argv[1]).resolve()
    randomizer = random.Random(SEED)
    env = {
        **os.environ,
        "SDL_VIDEODRIVER": "dummy",
        "SDL_AUDIODRIVER": "dummy",
    }
    for loader_path in ("PATH", "LD_LIBRARY_PATH", "DYLD_LIBRARY_PATH"):
        env[loader_path] = os.pathsep.join(
            value for value in (str(source.parent), env.get(loader_path, "")) if value
        )

    with tempfile.TemporaryDirectory(prefix="music-cli-parser-") as directory:
        isolated = Path(directory) / source.name
        shutil.copy2(source, isolated)
        config_path = Path(directory) / "MusicAnalyzer.ini"

        def run(arguments: list[str]) -> subprocess.CompletedProcess[str]:
            return subprocess.run(
                [str(isolated), *arguments, "--version", "--self-test"],
                cwd=directory,
                env=env,
                text=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                timeout=15,
                check=False,
            )

        config_path.write_text(
            "[standalone]\n"
            "sample_rate=96000\n"
            "update_ms=251\n"
            "width=not-a-number\n"
            "sensitivity=0\n"
            "debug_audio=maybe\n"
            "unknown_option=value\n",
            encoding="utf-8",
        )
        configured = run(["--debug-audio"])
        if configured.returncode != 0:
            fail("valid CLI options with malformed INI values should still start safely", configured)
        if "sample_rate=96000 update_ms=50" not in configured.stderr:
            fail("valid config should apply while invalid numeric config keeps defaults", configured)
        if "debug_audio=true" not in configured.stderr or "width=840 height=440" not in configured.stderr:
            fail("invalid INI boolean and width should preserve CLI/default values", configured)
        for key in ("update_ms", "width", "sensitivity", "debug_audio", "unknown_option"):
            if f"ignored invalid/unknown key {key}" not in configured.stderr:
                fail(f"malformed INI key {key} should be reported", configured)

        config_path.unlink()
        defaults = run([])
        if defaults.returncode != 0 or "sample_rate=48000 update_ms=50" not in defaults.stderr:
            fail("standalone CLI defaults changed or failed", defaults)
        if "debug_audio=false" not in defaults.stderr:
            fail("debug audio should be disabled by default", defaults)

        valid_arguments: list[str] = []
        for option, (minimum, maximum) in RANGES.items():
            values = [minimum, maximum, (minimum + maximum) // 2]
            values.extend(randomizer.randint(minimum, maximum) for _ in range(8))
            for value in values:
                valid_arguments.extend((option, str(value)))
        valid = run(valid_arguments)
        if valid.returncode != 0:
            fail(f"generated valid numeric options failed (seed=0x{SEED:08x})", valid)

        for option, (minimum, maximum) in RANGES.items():
            for value in (minimum - 1, maximum + 1):
                invalid = run([option, str(value)])
                if invalid.returncode != 2:
                    fail(f"{option}={value} should be rejected with usage status 2", invalid)

        for value in ("", "-1", "0x10", "1e3", "1tail", "9" * 256):
            invalid = run(["--sample-rate", value])
            if invalid.returncode != 2:
                fail(f"malformed sample rate {value!r} should be rejected", invalid)

        true_values = run([f"--debug-audio={value}" for value in ("true", "1", "yes", "on")])
        if true_values.returncode != 0 or "debug_audio=true" not in true_values.stderr:
            fail("generated true boolean spellings should be accepted", true_values)
        false_values = run([f"--debug-audio={value}" for value in ("false", "0", "no", "off")])
        if false_values.returncode != 0 or "debug_audio=false" not in false_values.stderr:
            fail("generated false boolean spellings should be accepted", false_values)
        invalid_boolean = run(["--debug-audio=maybe"])
        if invalid_boolean.returncode != 2:
            fail("invalid boolean values should be rejected", invalid_boolean)

        aliases = run([
            "--layout", "bass-guitar", "--layout", "full", "--bass-guitar",
            "--debug-audio=false", "--debug-audio=true", "--no-debug-audio", "--debug-audio",
            "--default-input",
        ])
        if aliases.returncode != 0:
            fail("valid aliases and repeated options should be accepted", aliases)
        if "layout=bass-guitar" not in aliases.stderr or "output_monitor=false" not in aliases.stderr:
            fail("last valid layout and input preference should win", aliases)
        if "debug_audio=true" not in aliases.stderr:
            fail("last valid debug-audio option should win", aliases)

        for arguments in (
            ["--unknown-generated-option"],
            ["--sample-rate"],
            ["--input", "input.wav", "--raw-f32le", "input.pcm"],
            ["--device", "capture", "--raw-f32le", "input.pcm"],
        ):
            invalid = run(arguments)
            if invalid.returncode != 2:
                fail(f"invalid option combination should be rejected: {arguments!r}", invalid)

    print(
        "standalone CLI parser: generated numeric boundaries, malformed values, "
        f"INI defaults, and boolean aliases passed (seed=0x{SEED:08x})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
