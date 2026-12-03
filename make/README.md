# Makefile layout

`Makefile` is a short command index. It loads workflow modules under
`make/sections/` in explicit order. Module names identify the main workflow
(such as `drums`, `tempo`, `guitar`, `vocals`, `android`, or `windows`), and
each module contains several related targets. Existing `GNUmakefile`,
`windows.mk` and `accuracy_next.mk` retain their entry points. Use the same
`make target` commands from the repository root.

Modules are split at complete top-level blocks and kept near 10 KiB. Their
include order preserves immediate variable expansion, conditional definitions,
rule overrides and the original default goal. Do not alphabetize the include
list. Keep each module focused on one subsystem or workflow; when a workflow
needs multiple files, use a numbered suffix and preserve their include order.
Search within `make/sections/` when maintaining targets.

Source-inspection scripts use `scripts/makefile_source.py` to read the ordered
sections as one source. It does not evaluate Make syntax or expand unrelated
includes. GNU Make remains the authority for execution.

`make verify-makefile-split` checks that the ordered modules reproduce the
current Makefile source and that GNU Make's rules, recipes and variable values
match the flattened source.

The migration publishes the primary branch's original contents split the same
way. Pre-existing worktree changes remain local in their corresponding sections
and source-inspection scripts.
