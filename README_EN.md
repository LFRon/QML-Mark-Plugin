# MarkQml

[简体中文](./README.md)

A native **Qt 6 + QML** Markdown renderer: `cmark-gfm` parses the text into a layered node model, and QML components render rows by role — no WebEngine involved. The repository ships a reusable `RenderMark` library (`find_package(RenderMark)`) plus a demo application.

![Screenshot](./readme_res/run.png)

## Features

- **Pure QML rendering** — no embedded browser, low memory and startup cost
- **Layered data model** — every node level is a `QAbstractListModel`, rows expose roles, and components render them by role while staying replaceable
- **GFM extensions** — tables, strikethrough, task lists, autolinks
- **Block math (optional)** — `$$...$$` and `\[...\]` typeset natively by JKQTMathText, with a plain-text fallback; inline `$...$` stays literal text
- **CJK-friendly parsing (default)** — a cmark-gfm fork with corrected emphasis/strikethrough flanking rules
- **Six themes** — Daylight / Midnight / Glacier / Caramel / Forest / Neon, switched at runtime
- **Outline and callbacks** — outline component, 26 per-node render callbacks, node component overrides
- **Streaming-friendly** — `parseDelay` coalesces frequent updates, `fitContent` hands scrolling to the outer list
- **Desktop + Android** — one code base, native file picking and static linking on Android

## Quick Start

### Dependencies

| Dependency | Source | Notes |
|---|---|---|
| Qt 6.8+ | local install | Quick module required |
| CMake 3.16+ | local install | |
| vcpkg | local instance | auto-detected, see below |
| cmark-gfm | vcpkg manifest feature | in-repo CJK fork by default, upstream selectable |
| JKQTMathText | vcpkg manifest feature | in-repo overlay port, built against local / Android Qt |

### Build

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build build
```

In Qt Creator, just open the project and configure a kit. `CMakeLists.txt` includes the vcpkg toolchain itself, so neither the command line nor the IDE needs `CMAKE_TOOLCHAIN_FILE`. Qt Creator's own vcpkg auto-setup is disabled via `QT_CREATOR_SKIP_VCPKG_SETUP`: it copies `ANDROID_NDK_HOME` verbatim into the generated toolchain, and a backslash path makes CMake fail on an invalid escape.

vcpkg instances are probed in order: `C:/Qt/Tools/vcpkg` → `$ENV{VCPKG_ROOT}` → `C:/vcpkg` → in-tree `vcpkg/` and `3rdparty/vcpkg/`. If none is found, system packages are used.

### Dependency switches

| CMake option | Default | When off |
|---|---|---|
| `MARKQML_USE_CMARK_CJK` | ON | use upstream `cmark-gfm` from the registry |
| `MARKQML_ENABLE_MATH` | ON | formulas fall back to plain text, JKQTMathText not needed |

```bash
cmake -S . -B build -DMARKQML_USE_CMARK_CJK=OFF -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake -S . -B build -DMARKQML_ENABLE_MATH=OFF -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
```

Both options map to vcpkg manifest features (`cmark-cjk` / `cmark` / `math`); reconfigure after changing them, no cache cleanup needed.

### Android

Configure a build with an Android kit in Qt Creator; everything else is the same:

- vcpkg triplet is derived from `ANDROID_ABI`: `arm64-v8a → arm64-android`, `armeabi-v7a → arm-neon-android`, and so on
- `cmark-gfm` and JKQTMathText are static on Android and linked into `libappMarkQml_<abi>.so`, so no extra DLLs to deploy
- "Open file" uses native `ACTION_OPEN_DOCUMENT`, so `content://` documents work

## How the Dependencies Are Wired

Both third-party libraries are pinned as in-repo overlay ports, mounted by `vcpkg-configuration.json`:

```
  vcpkg.json (manifest)
     ├─ feature cmark-cjk ─▶ vcpkg-ports/cmark-gfm-cjk ─▶ CJK fork
     ├─ feature cmark     ─▶ upstream cmark-gfm (registry)
     └─ feature math      ─▶ vcpkg-ports/jkqtplotter
                              └─ built against local / Android Qt
```

### cmark-gfm-cjk: corrected CJK emphasis rules

Upstream cmark-gfm decides emphasis/strikethrough flanking from Western whitespace rules, so `例子例子**"加粗"**例子例子` or `a~~a()~~あ` would not become bold or struck through when CJK text touches punctuation. The fork <https://github.com/LFRon/cmark-gfm-cjk> (0.29.0.gfm.14) fixes those rules.

- The port pins commit + SHA512 and installs under the names `cmark-gfm` / `cmark-gfm-extensions`, so the project does not care which implementation it gets
- `cmark` and `cmark-cjk` are mutually exclusive (same package name); vcpkg swaps them automatically
- The portfile bakes in two compile fixes: the sources are UTF-8 and need `/utf-8` (otherwise C4819 becomes an error under `/WX`); the extensions library needs `libcmark_gfm_EXPORTS` (otherwise it compiles as dllimport and trips C4273)
- Its exported config predates the `find_package` convention, so the portfile adds a config wrapper, include directories and a tools install

### jkqtplotter: built against the local Qt, no qtbase

JKQTPlotter is not in the vcpkg registry, and the port deliberately does not depend on vcpkg's `qtbase` / `qtsvg` — a process can only load one Qt, and this project links the Qt installed on the machine (or the Android Qt):

```
  vcpkg feature:math
          │
          ▼
  vcpkg-ports/jkqtplotter ──find_package(Qt6)──▶ target Qt 6.8.3
          │                                              │
          ▼                                              │ artifacts
  vcpkg_installed/…/JKQTMathText6  ◀─────────────────────┘
          │ POST_BUILD (Windows only)
          ▼
  build dir (JKQT*.dll in place)      Android: static .a linked into .so
```

- The Qt prefix is not hardcoded: `CMakeLists.txt` generates an overlay triplet under the build directory from the kit's `CMAKE_PREFIX_PATH` (named after platform/arch, e.g. `x64-windows`, `arm64-android`), and the port reads `${LOCAL_QT_PREFIX}`. Changing machines or Qt versions only touches the kit; the portfile default is a last resort
- The first Windows build produces both release and debug, roughly doubling time and install size; after a Qt upgrade, delete `vcpkg_installed` in the build directory and reconfigure
- Android triplets link statically and produce a single `.a`, nothing to deploy
- Without a local Qt the project cannot be built; use `-DMARKQML_ENABLE_MATH=OFF` only to skip this dependency

## Installing RenderMark for Other Projects

```bash
# Run this in the build subdirectory that contains cmake_install.cmake (not build/ itself)
cd build/<build-subdir>
cmake --install . --prefix D:/temp
```

```
D:/temp/
├─ bin/     RenderMark.dll, cmark-gfm*.dll, JKQT*.dll
├─ lib/     cmake/RenderMark/, qml/RenderMark/, import library
└─ include/RenderMark/   C++ headers
```

The cmark-gfm and JKQT runtime libraries are installed alongside, so **consumers do not need their own vcpkg manifest**.

**CMake**:

```cmake
list(APPEND CMAKE_PREFIX_PATH "D:/temp")
find_package(Qt6 REQUIRED COMPONENTS Quick)
find_package(RenderMark CONFIG REQUIRED)

# Let Qt Creator's QML Language Server find the module
set(QML_IMPORT_PATH "${RenderMark_QML_IMPORT_PATH}" CACHE STRING "")

qt_add_executable(MyApp main.cpp)
qt_add_qml_module(MyApp URI MyApp QML_FILES Main.qml)

target_link_libraries(MyApp PRIVATE Qt6::Quick RenderMark::RenderMark)
```

**C++** (the import path is only needed when QML is loaded from the filesystem; on Android `androiddeployqt` packages everything into the APK):

```cpp
QQmlApplicationEngine engine;
engine.addImportPath("D:/temp/lib/qml");
engine.loadFromModule("MyApp", "Main");
```

Notes:

- On Windows, add `D:/temp/bin` to `PATH` at runtime
- RenderMark and its dependencies must share one MSVC runtime: do not mix `Release` / `RelWithDebInfo` (`/MD`) with `Debug` (`/MDd`), or the DLL boundary will hit CRT heap errors

## QML API

### Minimal example

```qml
import QtQuick
import RenderMark

RenderMark {
    anchors.fill: parent
    markdown: "# Hello\n\nThis is **bold** and *italic*."
}
```

### Main properties and methods

| Name | Description |
|---|---|
| `markdown` | Markdown string, re-parsed on change |
| `source` | file path or `file://` URL, loaded on change |
| `baseUrl` | base directory for relative images, derived from `source` |
| `tree` | top-level `MarkTree` model (from `parser.parse()`); each row carries roles and `childModel` |
| `parser` | built-in parser: `parse()` / `parseFile()` / `toHtml()`; `parse()` returns the model tree |
| `style` | style object (`QtObject`), theme changes apply live |
| `baseFontSize` / `bgColor` | base font size / background color |
| `fitContent` | size to content and let an outer ListView scroll |
| `codeWrap` | wrap lines inside fenced code blocks |
| `animate` | per-block fade-in, turn off for token streaming |
| `parseDelay` | minimum interval between re-parses while streaming (ms) |
| `scrollToHeading(item)` | scroll to a given heading item |

### Themes

```qml
renderMark.setDaylightTheme()   // default
renderMark.setMidnightTheme()
renderMark.setGlacierTheme()
renderMark.setCaramelTheme()
renderMark.setForestTheme()
renderMark.setNeonTheme()
```

### Outline

`RenderMark` has no built-in outline binding; assemble it with `onTreeReady` + `headingNodeCallback`:

```qml
RenderMark {
    id: renderMark
    markdown: "# Heading 1\n\n## Heading 2\n\nBody"

    onTreeReady: outline.rebuild()
    headingNodeCallback: (item) => outline.registerHeading(item.node, item)
}

MarkOutline {
    id: outline
    onHeadingClicked: (node, item) => renderMark.scrollToHeading(item)
}
```

### Per-node render callbacks

Each node type passes its rendered QML item to a `<type>NodeCallback` (skipped while `null`). The call runs after `Component.onCompleted`, and the item exposes `node` (role snapshot), `astStyle` and `renderMark`.

| Node | Callback | Node | Callback |
|---|---|---|---|
| document | documentNodeCallback | strong | strongNodeCallback |
| paragraph | paragraphNodeCallback | emphasis | emphasisNodeCallback |
| heading | headingNodeCallback | strikethrough | strikethroughNodeCallback |
| text | textNodeCallback | code | codeNodeCallback |
| link | linkNodeCallback | code_block | codeBlockNodeCallback |
| image | imageNodeCallback | block_quote | blockQuoteNodeCallback |
| list | listNodeCallback | item | itemNodeCallback |
| table | tableNodeCallback | table_header | tableHeaderNodeCallback |
| table_row | tableRowNodeCallback | table_cell | tableCellNodeCallback |
| thematic_break | thematicBreakNodeCallback | html_block | htmlBlockNodeCallback |
| html_inline | htmlInlineNodeCallback | footnote_definition | footnoteDefinitionNodeCallback |
| footnote_reference | footnoteReferenceNodeCallback | softbreak | softbreakNodeCallback |
| linebreak | linebreakNodeCallback | unknown | unknownNodeCallback |

### Replacing node components

`compCache` exposes the component of every node type; assign to replace:

```qml
Component {
    id: myCodeBlock
    Item {
        property var node: null
        property var renderMark: null
        readonly property var astStyle: renderMark ? renderMark.style : null
        function init(nodeData, rm) { node = nodeData; renderMark = rm }
    }
}

Component.onCompleted: compCache.codeBlock = myCodeBlock
```

Replaceable keys: `text`, `link`, `paragraph`, `heading`, `list`, `item`, `codeBlock`, `code`, `blockQuote`, `thematicBreak`, `table`, `tableHeader`, `tableRow`, `tableCell`, `image`, `document`, `strong`, `emphasis`, `strikethrough`, `htmlBlock`, `htmlInline`, `footnoteDefinition`, `footnoteReference`, `softbreak`, `linebreak`, `unknown`; unassigned keys keep the built-in implementation.

A custom component must declare `node` / `renderMark` and implement `init(nodeData, rm)`; `node` is the role snapshot of a model row. Guard bindings on it with `Binding { when: ... }` so the initialization window never reads `null`.

## Rendering Architecture

```
  Markdown ──▶ Mark::parse / parseFile ──▶ MarkTree (top-level model)
                                              │ row roles + childModel
                                              ▼
  RenderMark (Flickable)
    └─ Repeater ─▶ MarkNodeComponent (Loader)
         ├─ inline ─▶ MarkInlineText
         ├─ block  ─▶ MarkColumnNodeComponent
         └─ table  ─▶ MarkNodeTable
```

- **Model**: each level is a `MarkNodeModel`; rows expose roles (`type`/`content`/inherited style/`childModel`), and `MarkTree` is the top-level model
- **Dispatch**: `MarkNodeComponent` is a `Loader`; it looks up `node.type` in `compCache`, and `onLoaded` calls `item.init(node, renderMark)`
- **Recursion**: block nodes iterate `childModel` through `MarkColumnNodeComponent`; inline nodes are merged into one rich-text run by `MarkInlineText`; tables are flattened into a `GridLayout` so columns stay aligned
- **Initialization**: `node` is a role snapshot, so there is no parent chain; inherited state (bold, heading level, list index) is computed when the model is built
- **Styling**: `style` is a `QtObject`, so property changes notify every binding and theme switches avoid rebuilding components

## Project Structure

```
MarkQml/
├─ CMakeLists.txt            root config (vcpkg, switches, triplet)
├─ vcpkg.json                manifest features
├─ vcpkg-configuration.json  overlay port mount
├─ vcpkg-ports/
│  ├─ cmark-gfm-cjk/         CJK fork (same package name)
│  └─ jkqtplotter/           JKQTMathText via local / Android Qt
├─ main.cpp / Main.qml       demo app (open file, themes, outline)
├─ AndroidFilePicker.*       Android content:// file picking
├─ RenderMark/               QML module + parser + model + export
│  ├─ Mark.cpp               parser, produces the model tree
│  ├─ MarkNodeModel.*        layered node model (roles + childModel)
│  └─ MarkTree.*             top-level model and queries
├─ tests/                    QML regression tests and fixtures
└─ docs/                     design and review documents
```

## Tests

```bash
qmltestrunner -input tests/tst_render_mark.qml \
  -import build -import build/RenderMark
```

Three suites: `tst_render_mark` (layout, tables, task lists, code blocks, HTML escaping), `tst_render_cjk` (CJK emphasis rules), `tst_render_math` (block formulas and fallback). See `tests/README.md` for details.

## 2.0 API Changes

- `MarkNode` is gone: row data comes from `MarkNodeModel` roles, and `MarkTree` itself is the top-level model
- `MarkTree.root` and `MarkNode.children` are removed: child nodes use `childModel` (`count` + `at(row)`)
- `item.astNode` → `item.node`: callbacks, the outline and custom components all receive role snapshots
- `plainText()` → the `plainText` role; `isXxx()` methods become `node.type` comparisons
- `MarkTree.depthOf/contains/removeNode/replaceNode` are removed; `flatten/findAll/findFirst` return role snapshots
- New inherited-state roles: `bold`, `italic`, `strikeout`, `underline`, `headingLevel`, `colorKind`, `indexInParent`, `listOrdered`, `listStart`, `blockQuoteDepth`

## License

MIT
