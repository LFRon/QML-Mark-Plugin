# RenderMark regression tests

These are QML TestCase files for the native renderer. They cover the cases
that matter for a chat surface rather than the HTML output of a browser:

- `tst_render_mark.qml` — inline layout, tables, task lists, code blocks,
  source loading, raw HTML escaping, dangerous JavaScript links, and
  dynamic/full render mode switching;
- `tst_render_cjk.qml` — CJK strong/emphasis and non-regression cases for the
  CJK-friendly cmark-gfm fork;
- `tst_render_math.qml` — `$$...$$` and `\[...\]` block formulas, LaTeX
  escape preservation, and code/link protection. With JKQTMathText disabled
  the same suite verifies the text fallback;
- `tst_render_model.qml` — render-block projection from the data model,
  transparent container expansion, source-tree preservation, and model
  switching / tree destruction;
- `tst_render_block_view.qml` — dynamic block view lazy delegate creation,
  scrolling, content-width tracking, model reset, and CJK horizontal panning.

## Run

Build the project first, then point the QML engine at the build tree and the
RenderMark plugin:

```bash
qmltestrunner \
  -input tests/tst_render_mark.qml \
  -import "$PWD/build" \
  -import "$PWD/build/RenderMark"
```

The build deploys `cmark-gfm.dll` / `cmark-gfm-extensions.dll` (from vcpkg) next
to the build output, so point the loader path at the build tree:

```bash
QML2_IMPORT_PATH="$PWD/build" \
PATH="$PWD/build:$PATH" \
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
