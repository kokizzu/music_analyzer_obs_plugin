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

The focused local build measurements on 2026-12-16 were 0.62 seconds for a
fresh analyzer-window object and about 40 seconds for the analyzer object in
the primary plugin build. This shows the incremental benefit when the window
module changes. It is not evidence of a faster full clean build.
