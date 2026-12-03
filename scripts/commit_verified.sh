#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 2 ]]; then
	echo "usage: $0 --stage-only PATH... | COMMIT_MESSAGE PATH..." >&2
	exit 2
fi

message=$1
shift
marker=/tmp/music_analyzer_obs_plugin_reviewed_index

if [[ $message == --recover-only ]]; then
	mapfile -d '' -t staged < <(git diff --cached --name-only -z)
	if [[ ${#staged[@]} -ne $# ]]; then
		echo "staged path count does not match the recovery selection" >&2
		exit 1
	fi
	for path in "${staged[@]}"; do
		found=false
		for requested in "$@"; do
			if [[ $path == "$requested" ]]; then found=true; break; fi
		done
		if [[ $found == false ]]; then
			echo "unexpected staged path: $path" >&2
			exit 1
		fi
	done
	git reset --quiet -- "${staged[@]}"
	exit 0
fi

if [[ $message == --unstage-only ]]; then
	if [[ ! -f $marker ]]; then
		echo "refusing to unstage changes without a matching reviewed-index marker" >&2
		exit 1
	fi
	mapfile -d '' -t staged < <(git diff --cached --name-only -z)
	mapfile -t reviewed < "$marker"
	current_tree=$(git write-tree)
	if [[ ${reviewed[0]} != "$current_tree" || ${reviewed[*]:1} != "$*" ]]; then
		echo "staged index or reviewed path list changed; refusing to unstage" >&2
		exit 1
	fi
	if [[ ${#staged[@]} -ne $# ]]; then
		echo "staged path count does not match the reviewed path list" >&2
		exit 1
	fi
	git reset --quiet -- "$@"
	rm -f -- "$marker"
	exit 0
fi

if [[ $message == --stage-only ]]; then
	if ! git diff --cached --quiet; then
		echo "refusing to mix with pre-existing staged changes" >&2
		exit 1
	fi
	git diff --check -- "$@"
	git add -- "$@"
	mapfile -d '' -t staged < <(git diff --cached --name-only -z)
	for path in "${staged[@]}"; do
		found=false
		for requested in "$@"; do
			if [[ $path == "$requested" ]]; then found=true; break; fi
		done
		if [[ $found == false ]]; then
			echo "unexpected staged path: $path" >&2
			exit 1
		fi
	done
	for requested in "$@"; do
		found=false
		for path in "${staged[@]}"; do
			if [[ $path == "$requested" ]]; then found=true; break; fi
		done
		if [[ $found == false ]]; then
			echo "requested path was not staged: $requested" >&2
			exit 1
		fi
	done
	git diff --cached --check -- "$@"
	git write-tree > "$marker"
	printf '%s\n' "$@" >> "$marker"
	git diff --cached --stat -- "$@"
	exit 0
fi

if ! git diff --cached --quiet; then
	if [[ ! -f $marker ]]; then
		echo "refusing to commit staged changes not produced by a reviewed --stage-only pass" >&2
		exit 1
	fi
	mapfile -d '' -t staged < <(git diff --cached --name-only -z)
	for path in "${staged[@]}"; do
		found=false
		for requested in "$@"; do
			if [[ $path == "$requested" ]]; then found=true; break; fi
		done
		if [[ $found == false ]]; then
			echo "unexpected staged path: $path" >&2
			exit 1
		fi
	done
	for requested in "$@"; do
		found=false
		for path in "${staged[@]}"; do
			if [[ $path == "$requested" ]]; then found=true; break; fi
		done
		if [[ $found == false ]]; then
			echo "requested path is not staged: $requested" >&2
			exit 1
		fi
	done
	git diff --cached --check -- "$@"
	mapfile -t reviewed < "$marker"
	current_tree=$(git write-tree)
	if [[ ${reviewed[0]} != "$current_tree" || ${reviewed[*]:1} != "$*" ]]; then
		echo "staged index or reviewed path list changed after review" >&2
		exit 1
	fi
	git commit -m "$message"
	rm -f -- "$marker"
	exit 0
fi

echo "nothing staged; use COMMIT_MESSAGE=--stage-only, review the index, then commit" >&2
exit 1
