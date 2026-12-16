# Analyzer source modules

`src/analyzer_source_manifest.json` records the primary analyzer translation
unit, its ordered include fragments, and any independently compiled source
units. Independent units use `src/analyzer_*.cpp` paths in
`additional_translation_units`.

Build targets compile each listed C++ source separately. The source reader also
offers an ordered virtual text export that concatenates the expanded primary
unit and additional sources. This keeps older analysis and trial builders
working while their temporary builds continue to use one source file. The
manifest hash and per-file hashes include every listed source. Materialized
trial exports contain the full virtual source and clear the separate-unit list
to avoid compiling a module twice.

The first independent module, `src/analyzer_window.cpp`, owns analysis-window
sample resolution and Hann-window construction. It is linked by the OBS plugin,
standalone tests, CMake targets, Android native library, and Windows portable
build. Its boundary is deliberately narrow: detector helpers remain in the
large primary unit until a wider split has a clear ownership boundary and
measured build benefit.

The second independent module, `src/analyzer_input_mode.cpp`, owns
case-insensitive source-name matching, automatic input-mode inference,
single-family source hints, and monophonic instrument-track qualification.
Its declarations are kept in the internal `src/analyzer_input_mode.hpp` header;
these helpers are not added to the public plugin interface. Make, CMake,
Android, Windows portable builds, and direct analyzer regression harnesses link
the module separately. The analyzer-internal suite characterizes mixed-family
names, Bassoon ordering, string stems, and generic or missing names.

The focused local build measurements on 2026-12-16 were 0.62 seconds for a
fresh analyzer-window object and about 40 seconds for the analyzer object in
the primary plugin build. This shows the incremental benefit when the window
module changes. It is not evidence of a faster full clean build.

On 2026-12-17, the main analyzer test object took 38.2 seconds to rebuild from
the current primary source, while a fresh `analyzer_input_mode_test.o` took
0.83 seconds. A source-name-only edit can now rebuild that smaller module
without recompiling the detection core. These measurements compare isolated
object builds; no whole-project clean-build improvement is claimed.

The Make recipes for the analyzer core objects are grouped in
`make/sections/analyzer-021.mk`; corpus-specific harness rules and their test
targets are in `make/sections/analyzer-022.mk`. This keeps those workflows out
of the mixed analyzer regression module while preserving the root Makefile's
include order and evaluated rule/variable database. The resulting modules are
all below 10 KiB. `build-analyzer-source-modules` and
`build-analyzer-corpus-harnesses` provide the normal Make entry points for the
two groups.
