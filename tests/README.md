# RenderMark regression tests

These are QML TestCase files for the native renderer. They cover the cases
that matter for a chat surface rather than the HTML output of a browser:

- `tst_render_mark.qml` — inline layout, tables, task lists, code blocks,
  source loading, raw HTML escaping, dangerous JavaScript links, and
  dynamic/full render mode switching;
- `tst_render_inline.qml` — inline image resources (file/data), inline
  `$...$` / `\(...\)` math, footnote references, inline hooks/callbacks,
  relative/unsafe links and HTML policy escape/safe-subset behavior;
- `tst_render_blocks.qml` — HTML blocks (safe subset by default), ordered-list
  delimiters and zero start, nested bullet glyphs, ordered task lists, table
  cell callbacks/wrapping, native Mermaid flowchart rendering/fallback,
  numbered footnote definitions and style margins;
- `tst_render_cjk.qml` — CJK strong/emphasis and non-regression cases for the
  CJK-friendly cmark-gfm fork;
- `tst_render_math.qml` — `$$...$$` and `\[...\]` block formulas, MathML
  `<math>` blocks, MathJax compatibility (logical operators, extensible
  arrows, scoped colors, macros), LaTeX escape preservation, and code/link
  protection. With JKQTMathText disabled the same suite verifies the text
  fallback;
- `tst_render_model.qml` — parser options, footnotes, inline math rows,
  render-block projection from the data model, transparent container
  expansion, source-tree preservation, and model switching / tree destruction;
- `tst_render_block_view.qml` — dynamic block view lazy delegate creation,
  scrolling, content-width tracking, model reset, and CJK horizontal panning.

## Run

Build the project first. With CTest enabled (the default) the whole suite is
registered as one test:

```bash
ctest --test-dir build --output-on-failure
```

You can also invoke `qmltestrunner` directly:

```bash
qmltestrunner \
  -input tests/tst_render_mark.qml \
  -import "$PWD/build" \
  -import "$PWD/build/RenderMark"
```

The build deploys `cmark-gfm.dll` / `cmark-gfm-extensions.dll` (from vcpkg) next
to the build output on Windows, so point the loader path at the build tree:

```bash
QML2_IMPORT_PATH="$PWD/build" \
PATH="$PWD/build:$PATH" \
qmltestrunner -input tests/tst_render_mark.qml
```

On GNU/Linux, configure against the system cmark-gfm development package or a
local prefix (the `CMARK_GFM_ROOT` fallback avoids requiring vcpkg):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMARK_GFM_ROOT=/path/to/cmark-gfm-cjk/prefix
cmake --build build
ctest --test-dir build --output-on-failure
```

When running `qmltestrunner` manually, keep the RenderMark plugin and cmark
libraries on the loader path (`LD_LIBRARY_PATH` on Linux, `DYLD_LIBRARY_PATH` on
macOS, `PATH` on Windows):

```bash
QML2_IMPORT_PATH="$PWD/build" \
LD_LIBRARY_PATH="$PWD/build/RenderMark:/path/to/cmark-gfm/lib" \
qmltestrunner -input tests/tst_render_mark.qml
```

The tests use only the public `RenderMark` QML module and do not require a
display (`QT_QPA_PLATFORM=offscreen` works).

`tests/tst_render_math.qml` needs the JKQTMathText runtime. The build now deploys
`JKQTCommon6.dll` / `JKQTMathText6.dll` (provided by the `jkqtplotter` vcpkg
port) next to the build output, so put the build directory on the loader path
(`PATH` on Windows, `LD_LIBRARY_PATH` on Linux/macOS) and run it like the other
suites:

```bash
QML2_IMPORT_PATH="$PWD/build" \
PATH="$PWD/build:$PATH" \
qmltestrunner -input tests/tst_render_math.qml
```

If the math dependency was disabled (`-DMARKQML_ENABLE_MATH=OFF`), skip this
suite — formulas fall back to plain text and the assertions will not match.
