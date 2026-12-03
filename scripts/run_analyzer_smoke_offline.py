#!/usr/bin/env python3
"""Run the model-free native analyzer smoke binary."""

import argparse
import subprocess
import sys
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("binary")
    args = parser.parse_args()
    result = subprocess.run([args.binary], check=False)
    if result.returncode == 0:
        print(f"offline native analyzer check passed: {Path(args.binary).name}")
    return result.returncode


if __name__ == "__main__":
    sys.exit(main())
