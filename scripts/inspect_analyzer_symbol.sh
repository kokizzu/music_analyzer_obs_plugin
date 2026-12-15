#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 || -z $1 ]]; then
	echo "usage: $0 SYMBOL|lines:START:END" >&2
	exit 2
fi

if [[ $1 =~ ^lines:([0-9]+):([0-9]+)$ ]]; then
	python3 scripts/analyzer_source.py expand | sed -n "${BASH_REMATCH[1]},${BASH_REMATCH[2]}p"
	exit 0
fi

python3 scripts/analyzer_source.py expand | rg -n -C 80 --fixed-strings "$1"
